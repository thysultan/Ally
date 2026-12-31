const propsStart = performance.now()

const N = 20000000
const arr = []
for (let i = 0; i < 16; i++) {
	arr.push({x: i + 1, y: i + 2, z: i + 3})
}

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) {
		const o = arr[r & 15]
		sum += o.x + o.y + o.z
	}
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
