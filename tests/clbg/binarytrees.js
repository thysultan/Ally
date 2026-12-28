const benchStart = performance.now()

const N = 14

function bottomUp (depth) {
	if (depth === 0) return [null, null]
	return [bottomUp(depth - 1), bottomUp(depth - 1)]
}

function check (node) {
	if (node[0] === null) return 1
	return 1 + check(node[0]) + check(node[1])
}

const maxDepth = N
const stretch = maxDepth + 1
console.log('stretch tree of depth ' + stretch + '\t check: ' + check(bottomUp(stretch)))
const longLived = bottomUp(maxDepth)
for (let depth = 4; depth <= maxDepth; depth += 2) {
	const iterations = 1 << (maxDepth - depth + 4)
	let sum = 0
	for (let i = 0; i < iterations; i++) sum += check(bottomUp(depth))
	console.log(iterations + '\t trees of depth ' + depth + '\t check: ' + sum)
}
console.log('long lived tree of depth ' + maxDepth + '\t check: ' + check(longLived))

console.log('clbg-elapsed-ms', performance.now() - benchStart)
