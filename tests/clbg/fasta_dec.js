// Decimal counterpart of fasta_dec.ally. Arithmetic uses bigdecimal.js at 16
// significant digits, rounded half away from zero. The float port is fasta_flt.js.
import {Big, MC, RoundingMode} from 'bigdecimal.js'

const mc = MC(16, RoundingMode.HALF_UP)
const D = value => Big(value)
const add = (a, b) => a.add(b).round(mc)
const mul = (a, b) => a.multiply(b).round(mc)
const div = (a, b) => a.divideWithMathContext(b, mc)
const gte = (a, b) => a.gte(b)

const benchStart = performance.now()

const N = 250000
const WIDTH = 60
const IM = D(139968), IA = D(3877), IC = D(29573)
let last = D(42)

const ALU = 'GGCCGGGCGCGGTGGCTCACGCCTGTAATCCCAGCACTTTGGGAGGCCGAGGCGGGCGGATCACCTGAGGTCAGGAGTTCGAGACCAGCCTGGCCAACATGGTGAAACCCCGTCTCTACTAAAAATACAAAAATTAGCCGGGCGTGGTGGCGCGCGCCTGTAATCCCAGCTACTCGGGAGGCTGAGGCAGGAGAATCGCTTGAACCCGGGAGGCGGAGGTTGCAGTGAGCCGAGATCGCGCCACTGCACTCCAGCCTGGGCGACAGAGCGAGACTCCGTCTCAAAAA'

const out = []
const print = line => out.push(line)

function random (max) {
	last = last.multiply(IA).add(IC).remainder(IM)
	return div(mul(D(max), last), IM)
}

function repeatFasta (src, n) {
	const len = src.length
	let pos = 0
	while (n > 0) {
		const lineLen = n < WIDTH ? n : WIDTH
		let line = ''
		for (let i = 0; i < lineLen; i++) {
			line += src[pos]
			pos++
			if (pos === len) pos = 0
		}
		print(line)
		n -= lineLen
	}
}

function randomFasta (chars, probs, n) {
	const count = chars.length
	const cumulative = []
	let acc = D(0)
	for (let i = 0; i < count; i++) {
		acc = add(acc, probs[i])
		cumulative[i] = acc
	}
	while (n > 0) {
		const lineLen = n < WIDTH ? n : WIDTH
		let line = ''
		for (let i = 0; i < lineLen; i++) {
			const r = random(1)
			let k = 0
			while (k < count - 1 && gte(r, cumulative[k])) k++
			line += chars[k]
		}
		print(line)
		n -= lineLen
	}
}

const iubChars = ['a', 'c', 'g', 't', 'B', 'D', 'H', 'K', 'M', 'N', 'R', 'S', 'V', 'W', 'Y']
const iubProbs = ['0.27', '0.12', '0.12', '0.27', '0.02', '0.02', '0.02', '0.02', '0.02', '0.02', '0.02', '0.02', '0.02', '0.02', '0.02'].map(D)
const sapChars = ['a', 'c', 'g', 't']
const sapProbs = ['0.3029549426680', '0.1979883004921', '0.1975473066391', '0.3015094502008'].map(D)

print('>ONE Homo sapiens alu')
repeatFasta(ALU, 2 * N)
print('>TWO IUB ambiguity codes')
randomFasta(iubChars, iubProbs, 3 * N)
print('>THREE Homo sapiens frequency')
randomFasta(sapChars, sapProbs, 5 * N)
process.stdout.write(out.join('\n') + '\n')

console.log('clbg-elapsed-ms', performance.now() - benchStart)
