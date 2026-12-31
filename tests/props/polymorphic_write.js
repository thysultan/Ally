const propsStart = performance.now()

const N = 20000000
const arr = [
	{x: 1, y: 2},
	{y: 3, x: 4},
	{a: 0, x: 5, y: 6},
	{x: 7, b: 0, y: 8}
]

function run () {
	for (let r = 0; r < N; r++) {
		const o = arr[r & 3]
		o.x = o.x + 1
		o.y = o.y + 2
	}
	return arr[0].x + arr[1].y
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
