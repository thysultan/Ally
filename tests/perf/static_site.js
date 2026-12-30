// Matching Node benchmark for static_site.ally.
const sample = 'alpha,beta,gamma,delta,epsilon';
const hay = 'the quick brown fox jumps over the lazy dog';

function measure(name, body) {
	let result = null;
	for (let w = 0; w < 3; w++) result = body();
	let best = 0;
	for (let r = 0; r < 3; r++) {
		const start = performance.now();
		result = body();
		const elapsed = performance.now() - start;
		if (r === 0 || elapsed < best) best = elapsed;
	}
	console.log(name, best, 'ms', result);
}

measure('rex_source', () => {
	let sum = 0;
	for (let i = 0; i < 2000000; i++) {
		const r = /([a-z]+),([a-z]+)/;
		sum += r.source.length;
	}
	return sum;
});

measure('rex_test', () => {
	let sum = 0;
	for (let i = 0; i < 2000000; i++) {
		if (/fox/.test(hay)) sum += 1;
	}
	return sum;
});

measure('rex_split', () => {
	let sum = 0;
	for (let i = 0; i < 400000; i++) {
		sum += sample.split(/,/).length;
	}
	return sum;
});

measure('rex_search', () => {
	let sum = 0;
	for (let i = 0; i < 400000; i++) {
		sum += hay.search(/fox/);
	}
	return sum;
});

measure('obj_const', () => {
	let sum = 0;
	for (let i = 0; i < 2000000; i++) {
		const o = {a: 1, b: 2, c: 3};
		sum += o.a + o.b + o.c;
	}
	return sum;
});

measure('obj_runtime', () => {
	let sum = 0;
	for (let i = 0; i < 2000000; i++) {
		const o = {x: i, y: i + 1};
		sum += o.x + o.y;
	}
	return sum;
});

measure('rex_write', () => {
	let sum = 0;
	for (let i = 0; i < 400000; i++) {
		const r = /abc/;
		r.mark = i;
		sum += r.mark;
	}
	return sum;
});

measure('obj_write', () => {
	let sum = 0;
	for (let i = 0; i < 2000000; i++) {
		const o = {a: 1, b: 2};
		o.a = i;
		sum += o.a + o.b;
	}
	return sum;
});

function rex_make() {
	return /ret/;
}
measure('rex_return', () => {
	let sum = 0;
	for (let i = 0; i < 400000; i++) {
		sum += rex_make().source.length;
	}
	return sum;
});

function obj_make(n) {
	return {x: n, y: n + 1};
}
measure('obj_return', () => {
	let sum = 0;
	for (let i = 0; i < 400000; i++) {
		const o = obj_make(i);
		sum += o.x + o.y;
	}
	return sum;
});
