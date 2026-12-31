const propsStart = performance.now()

const N = 20000000
const arr = [
	{x: 1, y: 2},
	{y: 3, x: 4},
	{a: 0, x: 5, y: 6},
	{x: 7, b: 0, y: 8}
]

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) {
		const o = arr[r & 3]
		sum += o.x + o.y
	}
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
