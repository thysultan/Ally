let s = 1.25
const t = 1.0000003
const u = 1.0000001
for (let i = 1; i <= 20000000; i++) {
	s = s * t / u
}
console.log(s)
