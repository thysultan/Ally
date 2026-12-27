const N = 20000000;
let held = null;
let sum = 0;
let sink = 0;
const odd = 1;
const even = 2;

function one () { return 1; }

function object () {
	held = {n: 1};
	return held;
}

async function awaited (a, b, c) {
	if (a % 2 === 0) return await c;
	return await b;
}

sum = 0;
let start = performance.now();
for (let i = 0; i < N; i++) sum += one();
console.log('call', performance.now() - start, 'ms', sum);

sum = 0;
start = performance.now();
for (let i = 0; i < N; i++) sum += await one();
console.log('await', performance.now() - start, 'ms', sum);

sum = 0;
start = performance.now();
for (let i = 0; i < N; i++) sum += object().n;
console.log('object', performance.now() - start, 'ms', sum);

sum = 0;
start = performance.now();
for (let i = 0; i < N; i++) sum += (await object()).n;
console.log('await_object', performance.now() - start, 'ms', sum);

sum = 0;
start = performance.now();
for (let i = 0; i < 2000; i++) sum += await awaited(i, odd, even);
const elapsed = performance.now() - start;
sink += sum;
console.log('await_fn', elapsed, 'ms', sink);
