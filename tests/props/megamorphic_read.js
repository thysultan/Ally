const propsStart = performance.now()

const N = 10000000
const arr = [
	{x: 1, y: 2},
	{y: 3, x: 4},
	{a: 0, x: 5, y: 6},
	{x: 7, b: 0, y: 8},
	{c: 0, d: 0, x: 9, y: 10},
	{e: 0, y: 11, f: 0, x: 12},
	{g: 0, h: 0, i: 0, x: 13, y: 14},
	{j: 0, k: 0, y: 15, x: 16}
]

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) {
		const o = arr[r & 7]
		sum += o.x + o.y
	}
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
