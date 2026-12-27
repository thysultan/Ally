// Times the decimal CLBG nbody and mandelbrot ports in Ally and Node against raw C at 128, 256 and 512
// significand bits. Native C has no 256-bit or 512-bit float, and this machine's compiler has no 128-bit
// float either, so the C ports use _Float128 when the compiler provides it and MPFR otherwise.
import {existsSync, mkdirSync, readFileSync} from 'node:fs'
import {join, dirname} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

const root = join(dirname(fileURLToPath(import.meta.url)), '..')
const ally = process.env.ALLY || join(root, 'builds', 'ally')
const outDir = join(root, 'builds', 'wide')
const RUNS = 3
const WIDTHS = [128, 256, 512]

function findPrefix () {
	for (const prefix of ['/opt/homebrew', '/usr/local', '/usr']) {
		if (existsSync(join(prefix, 'include', 'mpfr.h')) && existsSync(join(prefix, 'lib', 'libmpfr.dylib'))) return prefix
		if (existsSync(join(prefix, 'include', 'mpfr.h')) && existsSync(join(prefix, 'lib', 'libmpfr.so'))) return prefix
	}
	return null
}

function measure (command, commandArgs) {
	const started = performance.now()
	const run = spawnSync('/usr/bin/time', ['-l', command, ...commandArgs], {encoding: 'utf8', timeout: 600000, maxBuffer: 1 << 28})
	const wall = performance.now() - started
	const rss = /(\d+)\s+maximum resident set size/.exec(run.stderr || '')
	return {wall, rss: rss ? Number(rss[1]) / (1 << 20) : NaN, status: run.status, signal: run.signal, stdout: run.stdout, stderr: run.stderr}
}

function best (command, commandArgs) {
	spawnSync(command, commandArgs, {timeout: 600000, maxBuffer: 1 << 28})
	let result = null
	for (let i = 0; i < RUNS; i++) {
		const run = measure(command, commandArgs)
		if (run.status !== 0) return run
		if (!result || run.wall < result.wall) result = run
	}
	return result
}

function compileC (source, binary, prefix) {
	const args = ['-O3', '-flto', '-w', '-Wno-everything', '-I', join(prefix, 'include'), source, '-o', binary, '-L', join(prefix, 'lib'), '-lmpfr', '-lgmp', '-lm']
	if (process.platform === 'darwin') args.push('-Wl,-rpath,' + join(prefix, 'lib'))
	const build = spawnSync('cc', args, {encoding: 'utf8'})
	if (build.status !== 0) {
		console.error(build.stderr || build.stdout)
		process.exit(1)
	}
}

const prefix = findPrefix()
if (!prefix) {
	console.error('MPFR is required for the 128/256/512-bit C ports (mpfr.h and libmpfr).')
	process.exit(1)
}

mkdirSync(outDir, {recursive: true})
const nbodyC = join(outDir, 'nbody')
const mandelC = join(outDir, 'mandelbrot')
compileC(join(root, 'tests', 'wide', 'nbody.c'), nbodyC, prefix)
compileC(join(root, 'tests', 'wide', 'mandelbrot.c'), mandelC, prefix)

const native128 = spawnSync('cc', ['-dM', '-E', '-x', 'c', '/dev/null'], {encoding: 'utf8'}).stdout.includes('__FLT128_MANT_DIG__')
console.log(native128
	? 'C 128-bit uses _Float128. C 256-bit and C 512-bit use MPFR; C has no native type for those widths.'
	: 'This C compiler has no 128-bit, 256-bit or 512-bit float type. The C columns use MPFR at those significand widths.')

const benches = [
	{name: 'nbody', ally: join(root, 'tests', 'clbg', 'nbody.ally'), node: join(root, 'tests', 'clbg', 'nbody.js'), c: nbodyC, ref: join(root, 'tests', 'clbg', 'nbody.out')},
	{name: 'mandelbrot', ally: join(root, 'tests', 'clbg', 'mandelbrot.ally'), node: join(root, 'tests', 'clbg', 'mandelbrot.js'), c: mandelC, ref: join(root, 'tests', 'clbg', 'mandelbrot.out')}
]

const pad = (value, width) => String(value).padStart(width)
let failed = false

for (const bench of benches) {
	const build = spawnSync(ally, ['-O3', '--lto', '--name', `wide__${bench.name}`, bench.ally], {encoding: 'utf8'})
	if (build.status !== 0) {
		console.log(`FAIL ${bench.name} (ally did not compile)\n${build.stderr}`)
		failed = true
		continue
	}
	const binary = build.stdout.trim()
	const columns = [
		{label: 'Ally', run: best(binary, [])},
		{label: 'Node', run: best(process.execPath, [bench.node])},
		...WIDTHS.map(bits => ({label: `C${bits}`, run: best(bench.c, [String(bits)])}))
	]
	for (const column of columns) {
		if (column.run.status !== 0) {
			console.log(`FAIL ${bench.name} ${column.label} (exit ${column.run.status ?? column.run.signal})\n${column.run.stderr}`)
			failed = true
		}
	}
	const expected = readFileSync(bench.ref, 'utf8')
	if (columns[0].run.stdout !== expected) {
		console.log(`FAIL ${bench.name} Ally output differs from ${bench.ref}`)
		failed = true
	}
	console.log(`\n${bench.name}`)
	console.log(`${'impl'.padEnd(8)}${pad('ms', 10)}${pad('MB', 8)}  output`)
	for (const column of columns) {
		const text = (column.run.stdout || '').trim().replace(/\n/g, ' | ')
		console.log(`${column.label.padEnd(8)}${pad(column.run.wall.toFixed(1), 10)}${pad(column.run.rss.toFixed(1), 8)}  ${text}`)
	}
}

process.exit(failed ? 1 : 0)
