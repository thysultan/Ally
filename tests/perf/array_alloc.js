function time (name, body) {
	const start = performance.now();
	const result = body();
	console.log(name, performance.now() - start, 'ms', result);
}

time('short', () => {
	let sum = 0;
	for (let r = 0; r < 6000000; r++) {
		const items = [];
		items[0] = r;
		items[1] = r + 1;
		items[2] = r + 2;
		sum += items[0] + items[2];
	}
	return sum;
});

time('fill8', () => {
	let sum = 0;
	for (let r = 0; r < 5000000; r++) {
		const items = [];
		for (let i = 0; i < 8; i++) items[i] = r + i;
		for (let i = 0; i < 8; i++) sum += items[i];
	}
	return sum;
});

time('idle', () => {
	let n = 0;
	for (let r = 0; r < 8000000; r++) {
		const items = [];
		n += items.length;
	}
	return n;
});

time('grow', () => {
	let sum = 0;
	for (let r = 0; r < 400000; r++) {
		const items = [];
		for (let i = 0; i < 64; i++) items[i] = r + i;
		for (let i = 0; i < 64; i++) sum += items[i];
	}
	return sum;
});
