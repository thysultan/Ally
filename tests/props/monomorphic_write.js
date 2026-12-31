const propsStart = performance.now()

const N = 20000000
const arr = []
for (let i = 0; i < 16; i++) {
	arr.push({x: i + 1, y: i + 2, z: i + 3})
}

function run () {
	for (let r = 0; r < N; r++) {
		const o = arr[r & 15]
		o.x = o.x + 1
		o.y = o.y + 2
		o.z = o.z + 3
	}
	let sum = 0
	for (let i = 0; i < 16; i++) {
		sum += arr[i].x + arr[i].y + arr[i].z
	}
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
