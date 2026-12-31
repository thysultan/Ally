const propsStart = performance.now()

const N = 20000000
const arr = []
for (let i = 0; i < 8; i++) {
	arr.push({a: {b: {x: i + 1, y: i + 2}}})
}

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) {
		const o = arr[r & 7]
		sum += o.a.b.x + o.a.b.y
	}
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
