const benchStart = performance.now()

const N = 1000

function A (i, j) {
	return 1 / ((i + j) * (i + j + 1) / 2 + i + 1)
}

function Au (u, v) {
	for (let i = 0; i < N; i++) {
		let t = 0
		for (let j = 0; j < N; j++) t += A(i, j) * u[j]
		v[i] = t
	}
}

function Atu (u, v) {
	for (let i = 0; i < N; i++) {
		let t = 0
		for (let j = 0; j < N; j++) t += A(j, i) * u[j]
		v[i] = t
	}
}

function AtAu (u, v, w) {
	Au(u, w)
	Atu(w, v)
}

const u = [], v = [], w = []
for (let i = 0; i < N; i++) { u[i] = 1; v[i] = 0; w[i] = 0 }
for (let i = 0; i < 10; i++) {
	AtAu(u, v, w)
	AtAu(v, u, w)
}
let vBv = 0, vv = 0
for (let i = 0; i < N; i++) {
	vBv += u[i] * v[i]
	vv += v[i] * v[i]
}
console.log(Math.sqrt(vBv / vv).toFixed(9))

console.log('clbg-elapsed-ms', performance.now() - benchStart)
