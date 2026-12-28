const benchStart = performance.now()

const N = 1000

let sum = 0, bytes = 0
for (let y = 0; y < N; y++) {
	const ci = 2 * y / N - 1
	let bits = 0, bit = 128
	for (let x = 0; x < N; x++) {
		const cr = 2 * x / N - 1.5
		let zr = 0, zi = 0, tr = 0, ti = 0, i = 0
		while (i < 50 && tr + ti <= 4) {
			zi = 2 * zr * zi + ci
			zr = tr - ti + cr
			tr = zr * zr
			ti = zi * zi
			i++
		}
		if (tr + ti <= 4) bits |= bit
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
