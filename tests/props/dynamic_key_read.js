const propsStart = performance.now()

const N = 10000000
const keys = ['a', 'b', 'c', 'd']
const obj = {a: 1, b: 2, c: 3, d: 4}

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) {
		sum += obj[keys[r & 3]]
	}
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
