function time (name, body) {
	const start = performance.now();
	const result = body();
	console.log(name, performance.now() - start, 'ms', result);
}

function fib (n) {
	if (n < 2) return n;
	return fib(n - 1) + fib(n - 2);
}

time('loop', () => {
	let sum = 0;
	for (let i = 0; i < 60000000; i++) sum += i;
	return sum;
});

time('decimal', () => {
	let sum = 0;
	for (let i = 0; i < 25000000; i++) sum += 0.1;
	return sum;
});

time('decimal03', () => {
	let x = 10000000.3;
	for (let i = 0; i < 10000000; i++) x -= 1;
	return x;
});

time('fib', () => {
	return fib(35);
});

time('fibint', () => {
	return fib(35);
});

time('closure', () => {
	let n = 0;
	const add = (k) => { n += k; };
	for (let i = 0; i < 30000000; i++) add(1);
	return n;
});

time('array', () => {
	let sum = 0;
	for (let r = 0; r < 24; r++) {
		const items = [];
		for (let i = 0; i < 800000; i++) items[i] = i * 2;
		for (let i = 0; i < 800000; i++) sum += items[i];
	}
	return sum;
});

time('object', () => {
	const point = {x: 0, y: 0};
	for (let i = 0; i < 4000000; i++) {
		point.x += 1;
		point.y += point.x;
	}
	return point.y;
});

time('string', () => {
	let n = 0;
	for (let r = 0; r < 5; r++) {
		let text = '';
		for (let i = 0; i < 2000000; i++) text += 'x';
		n += text.length;
	}
	return n;
});

time('math', () => {
	let sum = 0;
	for (let i = 1; i < 1500000; i++) sum += Math.sqrt(i);
	return sum;
});

time('dictionary', () => {
	let sum = 0;
	for (let r = 0; r < 9; r++) {
		const table = {};
		for (let i = 0; i < 80000; i++) table['k' + i] = i;
		for (let i = 0; i < 80000; i++) sum += table['k' + i];
	}
	return sum;
});
