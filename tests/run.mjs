// Runs every tests/**/*.ally program and compares its stdout with the sibling .out file.
// A program passes when it compiles, exits with status 0 and prints exactly the expected text.
// Programs build and run in parallel, one per CPU.
import {readFileSync, readdirSync, existsSync, statSync} from 'node:fs'
import {join, relative, dirname} from 'node:path'
import {spawn} from 'node:child_process'
import {fileURLToPath} from 'node:url'
import {availableParallelism} from 'node:os'
import {startUrlServers} from './url_harness.mjs'

const here = dirname(fileURLToPath(import.meta.url))
const ally = join(here, '..', 'ally')
const cache = join(here, '..', 'builds', 'cache')

function run (command, args, timeout, env) {
	return new Promise(resolve => {
		const child = spawn(command, args, {timeout, env})
		let stdout = '', stderr = ''
		child.stdout.on('data', chunk => stdout += chunk)
		child.stderr.on('data', chunk => stderr += chunk)
		child.on('error', error => resolve({error, stdout, stderr}))
		child.on('close', (status, signal) => resolve({status, signal, stdout, stderr}))
	})
}

function find (dir) {
	return readdirSync(dir).flatMap(entry => {
		// tests/parity holds golden files for the C port, tests/perf and tests/props benchmarks run with npm run perf, and
		// tests/clbg benchmarks against Node run with npm run clbg
		if (dir === here && (entry === 'parity' || entry === 'perf' || entry === 'clbg' || entry === 'props' || entry === 'url-fixtures')) return []
		const path = join(dir, entry)
		return statSync(path).isDirectory() ? find(path) : path.endsWith('.ally') ? [path] : []
	}).sort()
}

// the failure message for one program, or null when it passes
async function compile (program, env) {
	const name = relative(here, program).replace(/\.ally$/, '').replace(/[\\/]/g, '__')
	const expectedPath = program.replace(/\.ally$/, '.out')
	if (!existsSync(expectedPath)) return {short: 'missing .out', long: `missing ${relative(here, expectedPath)}`}
	const expected = readFileSync(expectedPath, 'utf8')

	// these programs check behavior, not speed: tcc builds them many times faster than cc, and
	// without a tcc (make tcc) cc -O0 does
	const build = await run(ally, ['--name', name, '--out', join(cache, name), '--tcc', '-O0', program], undefined, env)
	if (build.error) return {short: 'did not compile', long: `cannot run ${ally} (run make): ${build.error.message}`}
	if (build.status !== 0) return {short: 'did not compile', long: build.stderr.replace(/\n$/, '')}
	return {binary: build.stdout.replace(/\n$/, ''), expected}
}

async function execute (built, env) {
	if (built.short) return built
	// generous, since the OS checks each freshly built binary on first launch and parallel launches queue
	const result = await run(built.binary, [], 30000, env)
	if (result.error || result.signal) return {short: 'killed', long: `killed (${result.signal || result.error.code})`}
	if (result.status !== 0) return {short: `exit ${result.status}`, long: `exit status ${result.status}\n${result.stderr}`}
	if (result.stdout !== built.expected) return {short: 'output', long: `output differs\n--- expected\n${built.expected}--- actual\n${result.stdout}`}
	return null
}

function curl (args) {
	return run('/usr/bin/curl', ['-sS', '--max-time', '2', ...args], 5000)
}

async function executeServe (built) {
	if (built.short) return built
	const child = spawn(built.binary, [], {stdio: ['ignore', 'ignore', 'pipe']})
	let stderr = ''
	child.stderr.on('data', chunk => stderr += chunk)
	const stop = () => { if (child.exitCode === null) child.kill() }
	try {
		const started = Date.now()
		for (;;) {
			const probe = await curl(['-o', '/dev/null', '-w', '%{http_code}', 'http://127.0.0.1:18782/'])
			if (probe.status === 0) break
			if (child.exitCode !== null) return {short: 'killed', long: `server exited\n${stderr}`}
			if (Date.now() - started > 30000) return {short: 'killed', long: `server never listened\n${stderr}`}
			await new Promise(resolve => setTimeout(resolve, 50))
		}
		const checks = [
			['-w', '\n%{http_code} ', 'http://127.0.0.1:18782/'],
			['-w', '\n%{http_code} ', '-X', 'POST', '--data-binary', 'hi', 'http://127.0.0.1:18782/echo'],
			['-w', '\n%{http_code} ', 'http://127.0.0.1:18782/json'],
			['-w', '\n%{http_code} ', 'http://127.0.0.1:18782/missing'],
			['-w', '\n%{http_code} ', 'http://127.0.0.1:18782/throw'],
			['-w', '\n%{http_code} ', 'http://127.0.0.1:18782/await']
		]
		let stdout = ''
		for (const args of checks) {
			const result = await curl(args)
			if (result.status !== 0) return {short: 'killed', long: `curl failed\n${result.stderr}`}
			const split = result.stdout.lastIndexOf('\n')
			const body = split >= 0 ? result.stdout.slice(0, split) : result.stdout
			const code = split >= 0 ? result.stdout.slice(split + 1).trim() : ''
			stdout += `${code} ${body}\n`
		}
		if (stdout !== built.expected) return {short: 'output', long: `output differs\n--- expected\n${built.expected}--- actual\n${stdout}`}
		return null
	} finally {
		stop()
		await new Promise(resolve => child.once('exit', resolve))
	}
}

const servers = await startUrlServers()
const programs = find(here)
const builds = new Array(programs.length)
const outcomes = new Array(programs.length)
const runtimeFetch = program => relative(here, program).startsWith(`net${process.platform === 'win32' ? '\\' : '/'}fetch`)
const runtimeServe = program => relative(here, program).startsWith(`net${process.platform === 'win32' ? '\\' : '/'}serve`)
let next = 0
try {
	await Promise.all(Array.from({length: availableParallelism()}, async () => {
		while (next < programs.length) {
			const i = next++
			builds[i] = await compile(programs[i], servers.env)
		}
	}))
	next = 0
	await Promise.all(Array.from({length: availableParallelism()}, async () => {
		while (next < programs.length) {
			const i = next++
			if (runtimeFetch(programs[i])) outcomes[i] = await execute(builds[i], servers.env)
		}
	}))
} finally {
	await servers.stop()
}

next = 0
await Promise.all(Array.from({length: availableParallelism()}, async () => {
	while (next < programs.length) {
		const i = next++
		if (runtimeServe(programs[i])) outcomes[i] = await executeServe(builds[i])
		else if (!runtimeFetch(programs[i])) outcomes[i] = await execute(builds[i])
	}
}))

const failures = []
programs.forEach((program, i) => {
	const label = relative(here, program)
	if (outcomes[i]) {
		failures.push(`${label}: ${outcomes[i].long}`)
		console.log(`FAIL ${label} (${outcomes[i].short})`)
	} else {
		console.log(`ok   ${label}`)
	}
})

console.log(`\n${programs.length - failures.length}/${programs.length} passed`)
if (failures.length) {
	console.log('\n' + failures.join('\n\n'))
	process.exit(1)
}
