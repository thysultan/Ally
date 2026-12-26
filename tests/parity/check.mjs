// Golden checks for the C compiler: a no-regression gate on the C it generates and its error output.
//
//   node tests/parity/check.mjs --generate   rewrite the golden files from builds/ally
//   node tests/parity/check.mjs --golden     compare generated C with the goldens
//   node tests/parity/check.mjs --errors     compare error output with the goldens
//
// Without a flag every mode runs. Build builds/ally first (make -C src). Regenerate the goldens only
// after checking that every difference is an intended change.
import {readFileSync, writeFileSync, readdirSync, existsSync, mkdirSync, statSync} from 'node:fs'
import {join, relative, dirname, sep} from 'node:path'
import {spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'
import {startUrlServers} from '../url_harness.mjs'

const here = dirname(fileURLToPath(import.meta.url))
const root = join(here, '..', '..')
const ally = join(root, 'builds', 'ally')
const testsDir = join(root, 'tests')
const golden = join(here, 'golden')
const errorsDir = join(here, 'errors')
const literalsDir = join(here, 'literals')

// Every program the golden corpus covers. tests/ programs are read in place.
function corpus () {
	const programs = []
	const walk = (dir) => {
		for (const entry of readdirSync(dir)) {
			const path = join(dir, entry)
			if (statSync(path).isDirectory()) {
				if (path !== here && !path.endsWith(`${sep}url-fixtures`) && path !== join(testsDir, 'url-fixtures')) walk(path)
			} else if (path.endsWith('.ally')) {
				programs.push(path)
			}
		}
	}
	walk(testsDir)
	walk(literalsDir)
	return programs.sort()
}

let compileEnv = process.env

function generated (path) {
	const result = spawnSync(ally, ['--emit', path], {encoding: 'utf8', env: compileEnv})
	return result.status === 0 ? result.stdout : `exit ${result.status}\n${result.stderr}`
}

// Error fixtures are compiled through the CLI, so the golden is the message and exit status a user sees.
function errors (path) {
	const result = spawnSync(ally, [relative(root, path)], {cwd: root, encoding: 'utf8', env: compileEnv})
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
	errors: {extension: '.error', make: errors, programs: errorCorpus}
}

const flags = process.argv.slice(2)
const generate = flags.includes('--generate')
const selected = Object.keys(modes).filter(name => flags.includes(`--${name === 'generated' ? 'golden' : name}`))
const runModes = generate || !selected.length ? Object.keys(modes) : selected

const servers = await startUrlServers()
compileEnv = servers.env
let differences = 0
let checked = 0
try {
	const trusted = spawnSync(ally, ['--emit', join(testsDir, 'modules', 'url_import.ally')], {encoding: 'utf8', env: servers.env})
	if (trusted.status !== 0) {
		console.log('HTTPS compile with the test CA failed')
		differences++
	}
	const untrusted = spawnSync(ally, ['--emit', join(testsDir, 'modules', 'url_import.ally')], {
		encoding: 'utf8',
		env: {...servers.env, CURL_CA_BUNDLE: join(servers.ca, '..', 'missing-ca.crt')}
	})
	if (untrusted.status === 0) {
		console.log('untrusted HTTPS certificate compiled')
		differences++
	}

	for (const name of runModes) {
		const mode = modes[name]
		for (const path of mode.programs()) {
			const actual = mode.make(path)
			if (generate) {
				mkdirSync(dirname(goldenPath(path, mode.extension)), {recursive: true})
				writeFileSync(goldenPath(path, mode.extension), actual)
				continue
			}
			const expected = existsSync(goldenPath(path, mode.extension)) ? readFileSync(goldenPath(path, mode.extension), 'utf8') : null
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
} finally {
	await servers.stop()
}

if (generate) {
	console.log('golden files written')
} else {
	console.log(`${checked} checked, ${differences} differences`)
	process.exit(differences ? 1 : 0)
}
