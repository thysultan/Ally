// Loopback HTTP/HTTPS servers for URL-import tests. Bound to 127.0.0.1:18780 and :18781.
import {mkdtempSync, writeFileSync} from 'node:fs'
import {join, dirname} from 'node:path'
import {tmpdir} from 'node:os'
import {spawn, spawnSync} from 'node:child_process'
import {fileURLToPath} from 'node:url'

const here = dirname(fileURLToPath(import.meta.url))
const serverPy = join(here, 'url_server.py')
export const HTTP_PORT = 18780
export const HTTPS_PORT = 18781

function openssl (args) {
	const result = spawnSync('openssl', args, {encoding: 'utf8'})
	if (result.status !== 0) throw new Error(`openssl ${args[0]} failed: ${result.stderr}`)
}

function makeCerts () {
	const dir = mkdtempSync(join(tmpdir(), 'ally-url-'))
	const caKey = join(dir, 'ca.key')
	const caCrt = join(dir, 'ca.crt')
	const key = join(dir, 'server.key')
	const csr = join(dir, 'server.csr')
	const crt = join(dir, 'server.crt')
	const ext = join(dir, 'san.cnf')
	writeFileSync(ext, 'subjectAltName=IP:127.0.0.1,DNS:localhost\n')
	openssl(['req', '-x509', '-newkey', 'rsa:2048', '-keyout', caKey, '-out', caCrt, '-days', '1', '-nodes', '-subj', '/CN=ally-test-ca'])
	openssl(['req', '-newkey', 'rsa:2048', '-keyout', key, '-out', csr, '-nodes', '-subj', '/CN=127.0.0.1'])
	openssl(['x509', '-req', '-in', csr, '-CA', caCrt, '-CAkey', caKey, '-CAcreateserial', '-out', crt, '-days', '1', '-extfile', ext])
	return {caCrt, key, crt}
}

function waitPort (port, ca) {
	const started = Date.now()
	const url = ca ? `https://127.0.0.1:${port}/add.ally` : `http://127.0.0.1:${port}/add.ally`
	return new Promise((resolve, reject) => {
		const tryOnce = () => {
			const args = ['-sS', '--max-time', '1', '--url', url]
			if (ca) args.unshift('--cacert', ca)
			const probe = spawnSync('/usr/bin/curl', args, {encoding: 'utf8'})
			if (probe.status === 0) resolve()
			else if (Date.now() - started > 5000) reject(new Error(`loopback URL port ${port} never listened`))
			else setTimeout(tryOnce, 50)
		}
		tryOnce()
	})
}

function launch (args) {
	const child = spawn('python3', args, {stdio: ['ignore', 'ignore', 'pipe']})
	let stderr = ''
	child.stderr.on('data', chunk => stderr += chunk)
	child.stderrText = () => stderr
	return child
}

export async function startUrlServers () {
	const certs = makeCerts()
	const http = launch([serverPy, String(HTTP_PORT)])
	const https = launch([serverPy, String(HTTPS_PORT), certs.crt, certs.key])
	try {
		await Promise.all([waitPort(HTTP_PORT), waitPort(HTTPS_PORT, certs.caCrt)])
	} catch (error) {
		http.kill()
		https.kill()
		throw new Error(`${error.message}${http.stderrText()}${https.stderrText()}`)
	}
	if (http.exitCode !== null || https.exitCode !== null) {
		http.kill()
		https.kill()
		throw new Error(`loopback URL ports ${HTTP_PORT}/${HTTPS_PORT} failed to listen`)
	}
	const env = {
		...process.env,
		NO_PROXY: '127.0.0.1,localhost',
		no_proxy: '127.0.0.1,localhost',
		CURL_CA_BUNDLE: certs.caCrt
	}
	return {
		env,
		ca: certs.caCrt,
		async stop () {
			http.kill()
			https.kill()
			await Promise.all([
				new Promise(resolve => http.once('exit', resolve)),
				new Promise(resolve => https.once('exit', resolve))
			])
		}
	}
}
