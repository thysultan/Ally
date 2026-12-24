// Parity tools for the C port. The JavaScript compiler is the reference.
//
//   node tests/parity/check.mjs --generate   write the golden files (run once, see docs/plans)
//   node tests/parity/check.mjs --tokens     compare lexer node streams with the goldens
//   node tests/parity/check.mjs --ast        compare parse trees with the goldens
//   node tests/parity/check.mjs --golden     compare generated C with the goldens
//   node tests/parity/check.mjs --errors     compare error output with the goldens
//
// Without a flag every mode runs. Build builds/allyc first (make -C src).
import {readFileSync, writeFileSync, readdirSync, existsSync, mkdirSync, statSync} from 'node:fs'
import {join, relative, dirname, basename, extname, sep} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'
import {Compiler} from '../../.archive/Compiler.js'

const here = dirname(fileURLToPath(import.meta.url))
const root = join(here, '..', '..')
const testsDir = join(root, 'tests')
const golden = join(here, 'golden')
const errorsDir = join(here, 'errors')
const literalsDir = join(here, 'literals')

// Every program the golden corpus covers, as {source, name, out}. tests/ programs are read in place.
function corpus () {
	const programs = []
	const walk = (dir) => {
		for (const entry of readdirSync(dir)) {
			const path = join(dir, entry)
			if (statSync(path).isDirectory()) {
				if (path !== here) walk(path)
			} else if (path.endsWith('.ally')) {
				programs.push(path)
			}
		}
	}
	walk(testsDir)
	walk(literalsDir)
	return programs.sort()
}

// The settings the golden corpus was generated with, so golden output matches what a user gets.
function compile (path) {
	const compiler = new Compiler(readFileSync(path, 'utf8').trim())
	compiler.state_count = 1024
	compiler.state_path = path
	compiler.state_loader = (spec, fromPath) => {
		const base = fromPath ? dirname(fromPath) : process.cwd()
		let target = join(base, spec)
		if (!existsSync(target) && !target.endsWith('.ally')) target += '.ally'
		if (!existsSync(target)) throw new SyntaxError(`ally: missing module ${spec}`)
		return {path: target, source: readFileSync(target, 'utf8').trim()}
	}
	const program = compiler.parse_program(0, null)
	return {program, code: compiler.compile_program(0, program, null, [], 0)}
}

// Records every lexer_node call in order: the token stream the parser sees.
class Recorder extends Compiler {
	constructor (value) {
		super(value)
		this.recorded = []
	}
	lexer_node (token, value, props, child) {
		const node = super.lexer_node(token, value, props, child)
		this.recorded.push([token, value, props, Array.isArray(child) ? 'array' : typeof child === 'object' && child ? 'node' : child === null ? 'null' : typeof child === 'string' ? JSON.stringify(child) : typeof child])
		return node
	}
}

function tokens (path) {
	const recorder = new Recorder(readFileSync(path, 'utf8').trim())
	recorder.state_count = 1024
	recorder.state_path = path
	recorder.state_loader = (spec, fromPath) => {
		const base = fromPath ? dirname(fromPath) : process.cwd()
		let target = join(base, spec)
		if (!existsSync(target) && !target.endsWith('.ally')) target += '.ally'
		if (!existsSync(target)) throw new SyntaxError(`ally: missing module ${spec}`)
		return {path: target, source: readFileSync(target, 'utf8').trim()}
	}
	recorder.parse_program(0, null)
	return recorder.recorded.map(entry => entry.map(value => typeof value === 'string' ? value : JSON.stringify(value)).join(' ')).join('\n') + '\n'
}

// Serializes a parse tree with a cycle guard. Field order is the insertion order the parser used.
function serialize (value, seen = new Map(), depth = 0) {
	if (value === null || value === undefined) return String(value)
	if (typeof value === 'string') return JSON.stringify(value)
	if (typeof value !== 'object') return String(value)
	if (seen.has(value)) return `<ref ${seen.get(value)}>`
	seen.set(value, seen.size)
	const id = seen.get(value)
	if (Array.isArray(value)) {
		return `#${id}[${value.map(item => serialize(item, seen, depth + 1)).join(', ')}]`
	}
	const fields = Object.keys(value).map(key => `${key}: ${serialize(value[key], seen, depth + 1)}`)
	return `#${id}{${fields.join(', ')}}`
}

function ast (path) {
	return serialize(compile(path).program) + '\n'
}

// --golden compares the C compiler's output (builds/allyc --emit). --generate still writes the goldens from the JavaScript reference.
function generated (path) {
	if (generate) return compile(path).code
	const result = spawnSync(join(root, 'builds', 'allyc'), ['--emit', path], {encoding: 'utf8'})
	return result.status === 0 ? result.stdout : `exit ${result.status}\n${result.stderr}`
}

// Error fixtures are compiled through the CLI, so the golden is the message and exit status a user sees.
function errors (path) {
	const result = spawnSync(join(root, 'builds', 'allyc'), [relative(root, path)], {cwd: root, encoding: 'utf8'})
	return `exit ${result.status}\n${result.stderr}${result.stdout}`
}

// tests/X/y.ally -> golden/X/y.<ext>; tests/parity/literals/z.ally -> golden/literals/z.<ext>
function goldenPath (path, extension) {
	const name = path.startsWith(literalsDir + sep) || path.startsWith(errorsDir + sep)
		? relative(here, path)
		: relative(testsDir, path)
	return join(golden, name.replace(/\.ally$/, extension))
}

function errorCorpus () {
	return readdirSync(errorsDir).filter(name => name.endsWith('.ally')).sort().map(name => join(errorsDir, name))
}

const modes = {
	generated: {extension: '.c', make: generated, programs: corpus},
	tokens: {extension: '.tokens', make: tokens, programs: corpus},
	ast: {extension: '.ast', make: ast, programs: corpus},
	errors: {extension: '.error', make: errors, programs: errorCorpus}
}

const flags = process.argv.slice(2)
const generate = flags.includes('--generate')
const selected = Object.keys(modes).filter(name => flags.includes(`--${name === 'generated' ? 'golden' : name}`))
const runModes = generate || !selected.length ? Object.keys(modes) : selected

let differences = 0
let checked = 0
for (const name of runModes) {
	const mode = modes[name]
	for (const path of mode.programs()) {
		const expected = generate ? null : (existsSync(goldenPath(path, mode.extension)) ? readFileSync(goldenPath(path, mode.extension), 'utf8') : null)
		const actual = mode.make(path)
		if (generate) {
			mkdirSync(dirname(goldenPath(path, mode.extension)), {recursive: true})
			writeFileSync(goldenPath(path, mode.extension), actual)
			continue
		}
		checked++
		if (expected === null) {
			differences++
			console.log(`MISSING ${name} ${relative(root, path)}`)
		} else if (expected !== actual) {
			differences++
			console.log(`DIFFERS ${name} ${relative(root, path)}`)
		}
	}
}

if (generate) {
	console.log('golden files written')
} else {
	console.log(`${checked} checked, ${differences} differences`)
	process.exit(differences ? 1 : 0)
}
