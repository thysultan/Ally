// Matching Node benchmark for regex.ally.
const long = 'the quick brown fox jumps over the lazy dog. '.repeat(100) + 'needle 2026-12-28 echo-echo';
const email = 'alice'.repeat(1) + '@example.com';
const records = 'alice@example.com 123, bob@example.com 456, '.repeat(20);
const backtrack = 'a'.repeat(12);
const behind = 'x'.repeat(100) + '2026-12-28 echo';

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

measure('literal', () => {
	let sum = 0;
	for (let i = 0; i < 1000000; i++) {
		const r = /([a-z]+)@([a-z]+)\.com/i;
		sum += r.source.length;
	}
	return sum;
});

const p_anchored = /^[a-z]+@[a-z]+\.[a-z]+$/;
measure('anchored', () => {
	let sum = 0;
	for (let i = 0; i < 200000; i++) {
		if (p_anchored.test(email)) sum += 1;
	}
	return sum;
});

const p_search = /needle/;
measure('search', () => {
	let sum = 0;
	for (let i = 0; i < 3000; i++) {
		sum += long.search(p_search);
	}
	return sum;
});

const p_miss = /absent/;
measure('miss', () => {
	let sum = 0;
	for (let i = 0; i < 3000; i++) {
		if (p_miss.test(long)) sum += 1;
	}
	return sum;
});

const p_ignorecase = /NEEDLE/i;
measure('ignorecase', () => {
	let sum = 0;
	for (let i = 0; i < 1500; i++) {
		sum += long.search(p_ignorecase);
	}
	return sum;
});

const p_alternation = /cat|wolf|bird|fish|needle/;
measure('alternation', () => {
	let sum = 0;
	for (let i = 0; i < 200; i++) {
		sum += long.search(p_alternation);
	}
	return sum;
});

const p_digits = /\d{4}-\d{2}-\d{2}/;
measure('digits', () => {
	let sum = 0;
	for (let i = 0; i < 3000; i++) {
		sum += long.search(p_digits);
	}
	return sum;
});

const p_backref = /\b([a-z]+)-\1\b/;
measure('backref', () => {
	let sum = 0;
	for (let i = 0; i < 400; i++) {
		sum += long.search(p_backref);
	}
	return sum;
});

const p_replace = /(\d+)/g;
measure('replace', () => {
	let sum = 0;
	for (let i = 0; i < 5000; i++) {
		sum += records.replace(p_replace, '[$1]').length;
	}
	return sum;
});

const p_split = /,\s*/;
measure('split', () => {
	let sum = 0;
	for (let i = 0; i < 5000; i++) {
		sum += records.split(p_split).length;
	}
	return sum;
});

const p_backtrack = /^a*a*a*b$/;
measure('backtrack', () => {
	let sum = 0;
	for (let i = 0; i < 3000; i++) {
		if (p_backtrack.test(backtrack)) sum += 1;
	}
	return sum;
});

const p_lookbehind = /(?<=2026-12-28 )echo/;
measure('lookbehind', () => {
	let sum = 0;
	for (let i = 0; i < 2000; i++) {
		sum += behind.search(p_lookbehind);
	}
	return sum;
});
