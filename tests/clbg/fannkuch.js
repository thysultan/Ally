const benchStart = performance.now()

const N = 10

const perm = [], perm1 = [], count = []
for (let i = 0; i < N; i++) { perm[i] = 0; perm1[i] = i; count[i] = 0 }
let maxFlips = 0, checksum = 0, permCount = 0, r = N
let running = true
while (running) {
	while (r !== 1) { count[r - 1] = r; r-- }
	for (let i = 0; i < N; i++) perm[i] = perm1[i]
	let flips = 0
	let k = perm[0]
	while (k !== 0) {
		let lo = 0, hi = k
		while (lo < hi) {
			const t = perm[lo]
			perm[lo] = perm[hi]
			perm[hi] = t
			lo++; hi--
		}
		flips++
		k = perm[0]
	}
	if (flips > maxFlips) maxFlips = flips
	if (permCount % 2 === 0) checksum += flips; else checksum -= flips
	let advancing = true
	while (advancing) {
		if (r === N) {
			advancing = false
			running = false
		} else {
			const p0 = perm1[0]
			for (let i = 0; i < r; i++) perm1[i] = perm1[i + 1]
			perm1[r] = p0
			count[r] = count[r] - 1
			if (count[r] > 0) advancing = false
			else r++
		}
	}
	permCount++
}
console.log(checksum)
console.log('Pfannkuchen(' + N + ') = ' + maxFlips)

console.log('clbg-elapsed-ms', performance.now() - benchStart)
