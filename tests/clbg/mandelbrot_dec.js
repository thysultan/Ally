// Decimal counterpart of mandelbrot_dec.ally. Arithmetic uses bigdecimal.js at 16
// significant digits, rounded half away from zero. The float port is mandelbrot_flt.js.
import {Big, MC, RoundingMode} from 'bigdecimal.js'

const mc = MC(16, RoundingMode.HALF_UP)
const D = value => Big(value)
const add = (a, b) => a.add(b).round(mc)
const sub = (a, b) => a.subtract(b).round(mc)
const mul = (a, b) => a.multiply(b).round(mc)
const div = (a, b) => a.divideWithMathContext(b, mc)
const lte = (a, b) => a.lte(b)

const benchStart = performance.now()

const N = 1000
const two = D(2), one = D(1), onePointFive = D('1.5'), four = D(4), DN = D(N)

// the reference program writes a PBM bitmap; this prints a checksum of its bytes instead
let sum = 0, bytes = 0
for (let y = 0; y < N; y++) {
	const ci = sub(div(mul(two, D(y)), DN), one)
	let bits = 0, bit = 128
	for (let x = 0; x < N; x++) {
		const cr = sub(div(mul(two, D(x)), DN), onePointFive)
		let zr = D(0), zi = D(0), tr = D(0), ti = D(0), i = 0
		while (i < 50 && lte(add(tr, ti), four)) {
			zi = add(mul(mul(two, zr), zi), ci)
			zr = add(sub(tr, ti), cr)
			tr = mul(zr, zr)
			ti = mul(zi, zi)
			i++
		}
		if (lte(add(tr, ti), four)) bits |= bit
		bit >>= 1
		if (bit === 0 || x === N - 1) {
			sum = (sum * 31 + bits) % 1000000007
			bytes++
			bits = 0
			bit = 128
		}
	}
}
console.log(bytes, sum)

console.log('clbg-elapsed-ms', performance.now() - benchStart)
