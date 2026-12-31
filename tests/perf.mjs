// Builds and runs every tests/perf/*.ally benchmark against the sibling Node program.
// Each program times its own cases with performance.now() and prints lines of
// `name <ms> ms result`. The runner reports those printed times. The total row is
// the sum of that program's case times. Ally names and results are checked against
// the sibling .out file, and Node results are compared with Ally.
// An unfiltered run also runs the CLBG suite in tests/clbg and the property-access suite in tests/props.
import {readFileSync, readdirSync, existsSync} from 'node:fs'
import {join, dirname, basename} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

const here = join(dirname(fileURLToPath(import.meta.url)), 'perf')
const ally = join(here, '..', '..', 'ally')
const cache = join(here, '..', '..', 'builds', 'cache')
const filter = process.argv[2]

function parse (stdout) {
	const rows = []
	for (const line of stdout.trim().split('\n')) {
		const [label, ms, , ...rest] = line.split(' ')
		rows.push({label, ms, result: rest.join(' ')})
	}
	return rows
}

function runProgram (command, args) {
	const run = spawnSync(command, args, {encoding: 'utf8', timeout: 120000})
	return {status: run.status, signal: run.signal, stdout: run.stdout, stderr: run.stderr}
}

let failed = false
if (!filter) {
	const clbg = spawnSync(process.execPath, [join(here, '..', 'clbg.mjs')], {stdio: 'inherit'})
	if (clbg.status !== 0) failed = true
}
for (const entry of readdirSync(here).filter(name => name.endsWith('.ally')).sort()) {
	const name = basename(entry, '.ally')
	if (filter && name !== filter) continue
	// a cc build defaults to -O2 --lto
	const build = spawnSync(ally, ['--name', `perf__${name}`, '--out', join(cache, `perf__${name}`), join(here, entry)], {encoding: 'utf8'})
	if (build.status !== 0) {
		console.log(`FAIL ${name} (did not compile)\n${build.stderr}`)
		failed = true
		continue
	}
	const allyRun = runProgram(build.stdout.trim(), [])
	if (allyRun.status !== 0) {
		console.log(`FAIL ${name} (exit ${allyRun.status ?? allyRun.signal})\n${allyRun.stderr}`)
		failed = true
		continue
	}
	const nodePath = join(here, `${name}.js`)
	if (!existsSync(nodePath)) {
		console.log(`FAIL ${name} (missing ${name}.js)`)
		failed = true
		continue
	}
	const nodeRun = runProgram(process.execPath, [nodePath])
	if (nodeRun.status !== 0) {
		console.log(`FAIL ${name} (node exit ${nodeRun.status ?? nodeRun.signal})\n${nodeRun.stderr}`)
		failed = true
		continue
	}
	const allyRows = parse(allyRun.stdout)
	const nodeRows = parse(nodeRun.stdout)
	const results = []
	console.log(name)
	console.log(`  ${'name'.padEnd(12)} ${'ally'.padStart(10)} ${'node'.padStart(10)} ${'ally/node'.padStart(9)}`)
	for (let i = 0; i < allyRows.length; i++) {
		const row = allyRows[i]
		const node = nodeRows[i]
		const allyMs = Number(row.ms)
		const nodeMs = node ? Number(node.ms) : NaN
		const ratio = nodeMs > 0 ? `${(allyMs / nodeMs).toFixed(2)}x` : 'n/a'
		console.log(`  ${row.label.padEnd(12)} ${String(row.ms).padStart(10)} ${String(node ? node.ms : '?').padStart(10)} ${ratio.padStart(9)}`)
		results.push(`${row.label} ${row.result}`)
		if (!node || node.label !== row.label) {
			console.log(`FAIL ${name} (node labels differ)`)
			failed = true
		} else if (node.result !== row.result) {
			if (name === 'regex') {
				console.log(`FAIL ${name} ${row.label} result ally=${row.result} node=${node.result}`)
				failed = true
			} else {
				console.log(`  note ${row.label} result ally=${row.result} node=${node.result}`)
			}
		}
	}
	const allyTotal = allyRows.reduce((sum, row) => sum + Number(row.ms), 0)
	const nodeTotal = nodeRows.reduce((sum, row) => sum + Number(row.ms), 0)
	console.log(`  ${'total'.padEnd(12)} ${allyTotal.toFixed(3).padStart(10)} ${nodeTotal.toFixed(3).padStart(10)} ${(allyTotal / nodeTotal).toFixed(2).padStart(8)}x`)
	const expectedPath = join(here, `${name}.out`)
	const expected = existsSync(expectedPath) ? readFileSync(expectedPath, 'utf8').trim() : null
	if (expected !== results.join('\n')) {
		console.log(`FAIL ${name} (results differ)\n--- expected\n${expected}\n--- actual\n${results.join('\n')}`)
		failed = true
	}
}
if (!filter) {
	const props = spawnSync(process.execPath, [join(here, '..', 'props.mjs')], {stdio: 'inherit'})
	if (props.status !== 0) failed = true
}
process.exit(failed ? 1 : 0)
