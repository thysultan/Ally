const propsStart = performance.now()

const N = 20000000
let held = null

function foo () {
	held = {n: 1}
	return held
}

function run () {
	let sum = 0
	for (let r = 0; r < N; r++) sum += foo().n
	return sum
}

console.log(run())
console.log('props-elapsed-ms', performance.now() - propsStart)
