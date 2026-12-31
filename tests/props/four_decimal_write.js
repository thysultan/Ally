const propsStart = performance.now()

const N = 20000000
const arr = [
	{x: 1, y: 2, z: 3, w: 4}, {x: 2, y: 3, z: 4, w: 5},
	{x: 3, y: 4, z: 5, w: 6}, {x: 4, y: 5, z: 6, w: 7}
]

function run () {
	for (let r = 0; r < N; r++) {
		const o = arr[r & 3]
			o.x = o.x + 1
			o.y = o.y + 2
			o.z = o.z + 3
			o.w = o.w + 4
	}
	return arr[0].x + arr[0].y + arr[0].z + arr[0].w
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
