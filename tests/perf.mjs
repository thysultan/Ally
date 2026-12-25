// Builds and runs every tests/perf/*.ally benchmark. Each program prints lines of `name <ms> ms result`;
// the timings are reported, and the names and results are checked against the sibling .out file.
import {readFileSync, readdirSync, existsSync} from 'node:fs'
import {join, dirname, basename} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

const here = join(dirname(fileURLToPath(import.meta.url)), 'perf')
const ally = join(here, '..', '..', 'builds', 'ally')
const filter = process.argv[2]

let failed = false
for (const entry of readdirSync(here).filter(name => name.endsWith('.ally')).sort()) {
	const name = basename(entry, '.ally')
	if (filter && name !== filter) continue
	// --lto optimizes the program together with the runtime, the fastest-running build measured
	const build = spawnSync(ally, ['--name', `perf__${name}`, '--lto', join(here, entry)], {encoding: 'utf8'})
	if (build.status !== 0) {
		console.log(`FAIL ${name} (did not compile)\n${build.stderr}`)
		failed = true
		continue
	}
	// the first launch of a fresh binary pays the OS's executable checks, so it is not timed
	spawnSync(build.stdout.trim(), {timeout: 120000})
	const started = performance.now()
	const run = spawnSync(build.stdout.trim(), {encoding: 'utf8', timeout: 120000})
	const wall = performance.now() - started
	if (run.status !== 0) {
		console.log(`FAIL ${name} (exit ${run.status ?? run.signal})\n${run.stderr}`)
		failed = true
		continue
	}
	const results = []
	console.log(name)
	for (const line of run.stdout.trim().split('\n')) {
		const [label, ms, , ...rest] = line.split(' ')
		console.log(`  ${label.padEnd(10)} ${ms.padStart(6)} ms`)
		results.push(`${label} ${rest.join(' ')}`)
	}
	console.log(`  ${'total'.padEnd(10)} ${wall.toFixed(0).padStart(6)} ms (wall, process included)`)
	const expectedPath = join(here, `${name}.out`)
	const expected = existsSync(expectedPath) ? readFileSync(expectedPath, 'utf8').trim() : null
	if (expected !== results.join('\n')) {
		console.log(`FAIL ${name} (results differ)\n--- expected\n${expected}\n--- actual\n${results.join('\n')}`)
		failed = true
	}
}
process.exit(failed ? 1 : 0)
