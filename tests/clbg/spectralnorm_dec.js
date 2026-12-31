// Decimal counterpart of spectralnorm_dec.ally. Arithmetic uses bigdecimal.js at 16
// significant digits, rounded half away from zero. The float port is spectralnorm_flt.js.
import {Big, MC, RoundingMode} from 'bigdecimal.js'

const mc = MC(16, RoundingMode.HALF_UP)
const D = value => Big(value)
const add = (a, b) => a.add(b).round(mc)
const mul = (a, b) => a.multiply(b).round(mc)
const div = (a, b) => a.divideWithMathContext(b, mc)
const sqrt = a => a.sqrt(mc)

const benchStart = performance.now()

const N = 1000

function A (i, j) {
	return div(D(1), add(div(mul(add(i, j), add(add(i, j), D(1))), D(2)), add(i, D(1))))
}

function Au (u, v) {
	for (let i = 0; i < N; i++) {
		let t = D(0)
		const ii = D(i)
		for (let j = 0; j < N; j++) t = add(t, mul(A(ii, D(j)), u[j]))
		v[i] = t
	}
}

function Atu (u, v) {
	for (let i = 0; i < N; i++) {
		let t = D(0)
		const ii = D(i)
		for (let j = 0; j < N; j++) t = add(t, mul(A(D(j), ii), u[j]))
		v[i] = t
	}
}

function AtAu (u, v, w) {
	Au(u, w)
	Atu(w, v)
}

const u = [], v = [], w = []
for (let i = 0; i < N; i++) { u[i] = D(1); v[i] = D(0); w[i] = D(0) }
for (let i = 0; i < 10; i++) {
	AtAu(u, v, w)
	AtAu(v, u, w)
}
let vBv = D(0), vv = D(0)
for (let i = 0; i < N; i++) {
	vBv = add(vBv, mul(u[i], v[i]))
	vv = add(vv, mul(v[i], v[i]))
}
console.log(sqrt(div(vBv, vv)).setScale(9, RoundingMode.HALF_UP).toFixed(9))

console.log('clbg-elapsed-ms', performance.now() - benchStart)
