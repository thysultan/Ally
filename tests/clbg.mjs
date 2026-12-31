// Runs the Computer Language Benchmarks Game ports in tests/clbg against Node. Each benchmark is a
// pair, name.ally and name.js, at the same problem size. A name_dec.ally port uses a bigdecimal.js
// Node program. A name_flt.ally float port and a name_int.ally int port use the matching IEEE or
// Number Node program. Each program runs once; that internal time and its peak memory are reported.
// Each program prints `clbg-elapsed-ms <ms>` as its last line, measuring its own work with
// performance.now(); the runner removes that line before checking the output. Ally's output is
// checked against its own reference, name.out (written with --update), and compared with Node's,
// which may differ in the last digits.
import {readFileSync, writeFileSync, readdirSync, existsSync} from 'node:fs'
import {join, dirname, basename} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

const here = join(dirname(fileURLToPath(import.meta.url)), 'clbg')
const ally = process.env.ALLY || join(here, '..', '..', 'ally')
const cache = join(here, '..', '..', 'builds', 'cache')
const args = process.argv.slice(2)
const update = args.includes('--update')
const filter = args.find(arg => !arg.startsWith('--'))
const RUNS = 1

// internal time in ms and peak resident memory in MB; memory is measured by /usr/bin/time -l (macOS)
function measure (command, commandArgs) {
	const run = spawnSync('/usr/bin/time', ['-l', command, ...commandArgs], {encoding: 'utf8', timeout: 600000, maxBuffer: 1 << 28})
	let stdout = run.stdout ?? ''
	let stderr = run.stderr ?? ''
	let status = run.status
	const rss = /(\d+)\s+maximum resident set size/.exec(stderr)
	let wall = NaN
	if (status === 0) {
		const timing = /(^|\n)clbg-elapsed-ms (\d+(?:\.\d+)?(?:e[+-]?\d+)?)\n$/.exec(stdout)
		if (timing) {
			wall = Number(timing[2])
			stdout = stdout.slice(0, timing.index + timing[1].length)
		} else {
			status = 1
			stderr = 'missing or invalid internal timing'
		}
	}
	return {wall, rss: rss ? Number(rss[1]) / (1 << 20) : NaN, status, signal: run.signal, stdout, stderr}
}

function best (command, commandArgs) {
	let result = null
	for (let i = 0; i < RUNS; i++) {
		const run = measure(command, commandArgs)
		if (run.status !== 0) return run
		if (!result || run.wall < result.wall) result = run
	}
	return result
}

const rows = []
const compared = new Map()
let failed = false
for (const entry of readdirSync(here).filter(name => name.endsWith('.ally')).sort()) {
	const name = basename(entry, '.ally')
	if (filter && name !== filter) continue
	const build = spawnSync(ally, ['--name', `clbg__${name}`, '--out', join(cache, `clbg__${name}`), join(here, entry)], {encoding: 'utf8'})
	if (build.status !== 0) {
		console.log(`FAIL ${name} (did not compile)\n${build.stderr}`)
		failed = true
		continue
	}
	const binary = build.stdout.trim()
	const a = best(binary, [])
	const node = join(here, `${name}.js`)
	if (!existsSync(node)) {
		console.log(`FAIL ${name} (missing ${name}.js)`)
		failed = true
		continue
	}
	if (!compared.has(node)) compared.set(node, best(process.execPath, [node]))
	const n = compared.get(node)
	if (a.status !== 0) {
		console.log(`FAIL ${name} (ally exit ${a.status ?? a.signal})\n${a.stderr}`)
		failed = true
		continue
	}
	if (n.status !== 0) {
		console.log(`FAIL ${name} (node exit ${n.status ?? n.signal})\n${n.stderr}`)
		failed = true
		continue
	}
	const expectedPath = join(here, `${name}.out`)
	if (update) writeFileSync(expectedPath, a.stdout)
	const expected = existsSync(expectedPath) ? readFileSync(expectedPath, 'utf8') : null
	const reference = expected === null ? 'none' : expected === a.stdout ? 'ok' : 'DIFFERS'
	if (reference === 'DIFFERS') failed = true
	rows.push({name, ally: a, node: n, reference, matchesNode: a.stdout === n.stdout})
}

const pad = (value, width) => String(value).padStart(width)
console.log(`${'benchmark'.padEnd(18)}${pad('ally ms', 10)}${pad('node ms', 10)}${pad('ally/node', 10)}${pad('ally MB', 10)}${pad('node MB', 10)}  ref   node`)
let allyTotal = 0, nodeTotal = 0, allyMem = 0, nodeMem = 0
for (const {name, ally: a, node: n, reference, matchesNode} of rows) {
	allyTotal += a.wall
	nodeTotal += n.wall
	allyMem += a.rss
	nodeMem += n.rss
	console.log(`${name.padEnd(18)}${pad(a.wall.toFixed(0), 10)}${pad(n.wall.toFixed(0), 10)}${pad((a.wall / n.wall).toFixed(2) + 'x', 10)}${pad(a.rss.toFixed(0), 10)}${pad(n.rss.toFixed(0), 10)}  ${reference.padEnd(6)}${matchesNode ? 'yes' : 'no'}`)
}
if (rows.length) {
	console.log(`${'total'.padEnd(18)}${pad(allyTotal.toFixed(0), 10)}${pad(nodeTotal.toFixed(0), 10)}${pad((allyTotal / nodeTotal).toFixed(2) + 'x', 10)}${pad(allyMem.toFixed(0), 10)}${pad(nodeMem.toFixed(0), 10)}`)
}
process.exit(failed ? 1 : 0)
