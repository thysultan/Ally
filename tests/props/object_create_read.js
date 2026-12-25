const N = 5000000

function make (x, y, z) {
	return {x, y, z}
}

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) {
		const o = make(r & 7, (r + 1) & 7, (r + 2) & 7)
		sum += o.x + o.y + o.z
	}
	return sum
}

console.log(run())
