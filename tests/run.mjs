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
const ally = join(here, '..', 'builds', 'ally')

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
		// tests/parity holds golden files for the C port, tests/perf benchmarks run with npm run perf, and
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
	// without a tcc (make -C src tcc) cc -O0 does
	const build = await run(ally, ['--name', name, '--tcc', '-O0', program], undefined, env)
	if (build.error) return {short: 'did not compile', long: `cannot run ${ally} (run make -C src): ${build.error.message}`}
	if (build.status !== 0) return {short: 'did not compile', long: build.stderr.replace(/\n$/, '')}
	return {binary: build.stdout.replace(/\n$/, ''), expected}
}

async function execute (built) {
	if (built.short) return built
	// generous, since the OS checks each freshly built binary on first launch and parallel launches queue
	const result = await run(built.binary, [], 30000)
	if (result.error || result.signal) return {short: 'killed', long: `killed (${result.signal || result.error.code})`}
	if (result.status !== 0) return {short: `exit ${result.status}`, long: `exit status ${result.status}\n${result.stderr}`}
	if (result.stdout !== built.expected) return {short: 'output', long: `output differs\n--- expected\n${built.expected}--- actual\n${result.stdout}`}
	return null
}

const servers = await startUrlServers()
const programs = find(here)
const builds = new Array(programs.length)
const outcomes = new Array(programs.length)
let next = 0
try {
	await Promise.all(Array.from({length: availableParallelism()}, async () => {
		while (next < programs.length) {
			const i = next++
			builds[i] = await compile(programs[i], servers.env)
		}
	}))
} finally {
	await servers.stop()
}

next = 0
await Promise.all(Array.from({length: availableParallelism()}, async () => {
	while (next < programs.length) {
		const i = next++
		outcomes[i] = await execute(builds[i])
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
