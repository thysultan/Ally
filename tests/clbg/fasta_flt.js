// IEEE counterpart of fasta_flt.ally. The decimal port is fasta_dec.js.
const benchStart = performance.now()

const N = 250000
const WIDTH = 60
const IM = 139968, IA = 3877, IC = 29573
let last = 42

const ALU = 'GGCCGGGCGCGGTGGCTCACGCCTGTAATCCCAGCACTTTGGGAGGCCGAGGCGGGCGGATCACCTGAGGTCAGGAGTTCGAGACCAGCCTGGCCAACATGGTGAAACCCCGTCTCTACTAAAAATACAAAAATTAGCCGGGCGTGGTGGCGCGCGCCTGTAATCCCAGCTACTCGGGAGGCTGAGGCAGGAGAATCGCTTGAACCCGGGAGGCGGAGGTTGCAGTGAGCCGAGATCGCGCCACTGCACTCCAGCCTGGGCGACAGAGCGAGACTCCGTCTCAAAAA'

const out = []
const print = line => out.push(line)

function random (max) {
	last = (last * IA + IC) % IM
	return max * last / IM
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
	let acc = 0
	for (let i = 0; i < count; i++) {
		acc += probs[i]
		cumulative[i] = acc
	}
	while (n > 0) {
		const lineLen = n < WIDTH ? n : WIDTH
		let line = ''
		for (let i = 0; i < lineLen; i++) {
			const r = random(1)
			let k = 0
			while (k < count - 1 && r >= cumulative[k]) k++
			line += chars[k]
		}
		print(line)
		n -= lineLen
	}
}

const iubChars = ['a', 'c', 'g', 't', 'B', 'D', 'H', 'K', 'M', 'N', 'R', 'S', 'V', 'W', 'Y']
const iubProbs = [0.27, 0.12, 0.12, 0.27, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02, 0.02]
const sapChars = ['a', 'c', 'g', 't']
const sapProbs = [0.3029549426680, 0.1979883004921, 0.1975473066391, 0.3015094502008]

print('>ONE Homo sapiens alu')
repeatFasta(ALU, 2 * N)
print('>TWO IUB ambiguity codes')
randomFasta(iubChars, iubProbs, 3 * N)
print('>THREE Homo sapiens frequency')
randomFasta(sapChars, sapProbs, 5 * N)
process.stdout.write(out.join('\n') + '\n')

console.log('clbg-elapsed-ms', performance.now() - benchStart)
