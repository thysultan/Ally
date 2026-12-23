// ally <file.ally>: compiles an Ally program to a native executable in build/.
// Usage: node ally.mjs path/to/file.ally
import {readFileSync, writeFileSync, mkdirSync, existsSync} from 'node:fs'
import {basename, dirname, extname, join, resolve} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'
import {Compiler} from './src/Compiler.js'

const root = dirname(fileURLToPath(import.meta.url))
const runtime = join(root, 'etc')
const output = join(root, 'build')

// Ally source to C source
export function compile (source, filePath = null) {
	const compiler = new Compiler(source.trim())
	// imported modules get global slots starting at 1024 so they never overlap main's top-level slots
	compiler.state_count = 1024
	compiler.state_path = filePath
	compiler.state_loader = (spec, fromPath) => {
		const base = fromPath ? dirname(fromPath) : process.cwd()
		let target = resolve(base, spec)
		if (!existsSync(target) && !target.endsWith('.ally')) target += '.ally'
		if (!existsSync(target)) throw new SyntaxError(`ally: missing module ${spec}`)
		return {path: target, source: readFileSync(target, 'utf8').trim()}
	}
	const program = compiler.parse_program(0, null)
	return compiler.compile_program(0, program, null, [], 0)
}

// Builds file into build/<name> and returns the executable path.
// name defaults to the file's base name, with characters that are not letters,
// digits, _ or - replaced by _.
export function build (file, name = basename(file, extname(file))) {
	const path = resolve(file)
	if (!existsSync(path)) throw new Error(`ally: no such file: ${file}`)
	const stem = name.replace(/[^A-Za-z0-9_-]/g, '_')
	const source = join(output, stem + '.c')
	const executable = join(output, stem)
	mkdirSync(output, {recursive: true})
	let code
	try {
		code = compile(readFileSync(path, 'utf8'), path)
	} catch (error) {
		// the parser reports most errors as SyntaxError with a message; anything else means it could not read the program
		if (error instanceof SyntaxError) throw error
		throw new SyntaxError(`ally: syntax error in ${file}`)
	}
	writeFileSync(source, code)
	// compiler output is only shown when the build fails, so warnings in generated code do not reach the user
	const cc = spawnSync('cc', ['-I' + runtime, '-O2', source, '-lm', '-o', executable], {encoding: 'utf8'})
	if (cc.status !== 0) throw new Error(`ally: C compilation failed for ${file}\n${cc.stderr}`)
	return executable
}

if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) {
	const file = process.argv[2]
	if (!file) {
		console.error('usage: node ally.mjs <file.ally>')
		process.exit(2)
	}
	try {
		console.log(build(file))
	} catch (error) {
		console.error(error.message)
		process.exit(1)
	}
}
