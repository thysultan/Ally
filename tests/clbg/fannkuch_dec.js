// Decimal counterpart of fannkuch_dec.ally. Arithmetic uses bigdecimal.js at 16
// significant digits, rounded half away from zero. The int port is fannkuch_int.js.
import {Big, MC, RoundingMode} from 'bigdecimal.js'

const mc = MC(16, RoundingMode.HALF_UP)
const D = value => Big(value)
const add = (a, b) => a.add(b).round(mc)
const sub = (a, b) => a.subtract(b).round(mc)
const mod = (a, b) => a.remainder(b)
const eq = (a, b) => a.compareTo(b) === 0
const lt = (a, b) => a.lt(b)
const gt = (a, b) => a.gt(b)
const idx = a => a.intValueExact()

const benchStart = performance.now()

const N = 10
const DN = D(N), one = D(1), two = D(2), zero = D(0)

const perm = [], perm1 = [], count = []
for (let i = 0; i < N; i++) { perm[i] = D(0); perm1[i] = D(i); count[i] = D(0) }
let maxFlips = D(0), checksum = D(0), permCount = D(0), r = DN
let running = true
while (running) {
	while (!eq(r, one)) { count[idx(r) - 1] = r; r = sub(r, one) }
	for (let i = 0; i < N; i++) perm[i] = perm1[i]
	let flips = D(0)
	let k = perm[0]
	while (!eq(k, zero)) {
		let lo = D(0), hi = k
		while (lt(lo, hi)) {
			const t = perm[idx(lo)]
			perm[idx(lo)] = perm[idx(hi)]
			perm[idx(hi)] = t
			lo = add(lo, one); hi = sub(hi, one)
		}
		flips = add(flips, one)
		k = perm[0]
	}
	if (gt(flips, maxFlips)) maxFlips = flips
	if (eq(mod(permCount, two), zero)) checksum = add(checksum, flips); else checksum = sub(checksum, flips)
	let advancing = true
	while (advancing) {
		if (eq(r, DN)) {
			advancing = false
			running = false
		} else {
			const p0 = perm1[0]
			const ri = idx(r)
			for (let i = 0; i < ri; i++) perm1[i] = perm1[i + 1]
			perm1[ri] = p0
			count[ri] = sub(count[ri], one)
			if (gt(count[ri], zero)) advancing = false
			else r = add(r, one)
		}
	}
	permCount = add(permCount, one)
}
console.log(checksum.toFixed(0))
console.log('Pfannkuchen(' + N + ') = ' + maxFlips.toFixed(0))

console.log('clbg-elapsed-ms', performance.now() - benchStart)
