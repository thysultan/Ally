// Runs every tests/**/*.ally program and compares its stdout with the sibling .out file.
// A program passes when it compiles, exits with status 0 and prints exactly the expected text.
import {readFileSync, readdirSync, existsSync, statSync} from 'node:fs'
import {join, relative, dirname} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

const here = dirname(fileURLToPath(import.meta.url))
const ally = join(here, '..', 'builds', 'ally')

// Compiles file with builds/ally and returns the executable path. A failure throws the compiler's stderr.
function build (file, name) {
	const result = spawnSync(ally, ['--name', name, file], {encoding: 'utf8'})
	if (result.error) throw new Error(`ally: cannot run ${ally} (run make -C src): ${result.error.message}`)
	if (result.status !== 0) throw new Error(result.stderr.replace(/\n$/, ''))
	return result.stdout.replace(/\n$/, '')
}

function find (dir) {
	return readdirSync(dir).flatMap(entry => {
		// tests/parity holds golden files for the C port, and tests/perf benchmarks run with npm run perf
		if (dir === here && (entry === 'parity' || entry === 'perf')) return []
		const path = join(dir, entry)
		return statSync(path).isDirectory() ? find(path) : path.endsWith('.ally') ? [path] : []
	}).sort()
}

const failures = []
const programs = find(here)
for (const program of programs) {
	const name = relative(here, program).replace(/\.ally$/, '').replace(/[\\/]/g, '__')
	const expectedPath = program.replace(/\.ally$/, '.out')
	const label = relative(here, program)

	if (!existsSync(expectedPath)) {
		failures.push(`${label}: missing ${relative(here, expectedPath)}`)
		console.log(`FAIL ${label} (missing .out)`)
		continue
	}
	const expected = readFileSync(expectedPath, 'utf8')

	let executable
	try {
		executable = build(program, name)
	} catch (error) {
		failures.push(`${label}: ${error.message}`)
		console.log(`FAIL ${label} (did not compile)`)
		continue
	}

	const run = spawnSync(executable, {encoding: 'utf8', timeout: 5000})
	if (run.error || run.signal) {
		failures.push(`${label}: killed (${run.signal || run.error.code})`)
		console.log(`FAIL ${label} (killed)`)
		continue
	}
	if (run.status !== 0) {
		failures.push(`${label}: exit status ${run.status}\n${run.stderr}`)
		console.log(`FAIL ${label} (exit ${run.status})`)
		continue
	}
	if (run.stdout !== expected) {
		failures.push(`${label}: output differs\n--- expected\n${expected}--- actual\n${run.stdout}`)
		console.log(`FAIL ${label} (output)`)
		continue
	}
	console.log(`ok   ${label}`)
}

console.log(`\n${programs.length - failures.length}/${programs.length} passed`)
if (failures.length) {
	console.log('\n' + failures.join('\n\n'))
	process.exit(1)
}
