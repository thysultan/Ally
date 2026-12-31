const propsStart = performance.now()

const N = 5000000
let held = null

function make (x, y, z) {
	held = {x, y, z}
	return held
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
console.log('props-elapsed-ms', performance.now() - propsStart)
