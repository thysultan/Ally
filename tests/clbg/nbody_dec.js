// Decimal counterpart of nbody_dec.ally. Arithmetic uses bigdecimal.js at 16
// significant digits, rounded half away from zero. The float port is nbody_flt.js.
import {Big, MC, RoundingMode} from 'bigdecimal.js'

const mc = MC(16, RoundingMode.HALF_UP)
const D = value => Big(value)
const add = (a, b) => a.add(b).round(mc)
const sub = (a, b) => a.subtract(b).round(mc)
const mul = (a, b) => a.multiply(b).round(mc)
const div = (a, b) => a.divideWithMathContext(b, mc)
const sqrt = a => a.sqrt(mc)

const benchStart = performance.now()

const PI = D('3.141592653589793')
const SOLAR_MASS = mul(D(4), mul(PI, PI))
const DAYS_PER_YEAR = D('365.24')
const N = 1000000

function body (x, y, z, vx, vy, vz, mass) {
	return {x: D(x), y: D(y), z: D(z), vx: mul(D(vx), DAYS_PER_YEAR), vy: mul(D(vy), DAYS_PER_YEAR), vz: mul(D(vz), DAYS_PER_YEAR), mass: mul(D(mass), SOLAR_MASS)}
}

const bodies = [
	body(0, 0, 0, 0, 0, 0, 1),
	body('4.84143144246472090', '-1.16032004402742839', '-0.103622044471123109', '0.00166007664274403694', '0.00769901118419740425', '-0.0000690460016972063023', '0.000954791938424326609'),
	body('8.34336671824457987', '4.12479856412430479', '-0.403523417114321381', '-0.00276742510726862411', '0.00499852801234917238', '0.0000230417297573763929', '0.000285885980666130812'),
	body('12.8943695621391310', '-15.1111514016986312', '-0.223307578892655734', '0.00296460137564761618', '0.00237847173959480950', '-0.0000296589568540237556', '0.0000436624404335156298'),
	body('15.3796971148509165', '-25.9193146099879641', '0.179258772950371181', '0.00268067772490389322', '0.00162824170038242295', '-0.0000951592254519715870', '0.0000515138902046611451')
]

function offsetMomentum () {
	let px = D(0), py = D(0), pz = D(0)
	for (let i = 0; i < 5; i++) {
		const b = bodies[i]
		px = add(px, mul(b.vx, b.mass))
		py = add(py, mul(b.vy, b.mass))
		pz = add(pz, mul(b.vz, b.mass))
	}
	bodies[0].vx = sub(D(0), div(px, SOLAR_MASS))
	bodies[0].vy = sub(D(0), div(py, SOLAR_MASS))
	bodies[0].vz = sub(D(0), div(pz, SOLAR_MASS))
}

function advance (dt) {
	for (let i = 0; i < 5; i++) {
		const bi = bodies[i]
		for (let j = i + 1; j < 5; j++) {
			const bj = bodies[j]
			const dx = sub(bi.x, bj.x), dy = sub(bi.y, bj.y), dz = sub(bi.z, bj.z)
			const d2 = add(add(mul(dx, dx), mul(dy, dy)), mul(dz, dz))
			const mag = div(dt, mul(d2, sqrt(d2)))
			const bim = mul(bi.mass, mag), bjm = mul(bj.mass, mag)
			bi.vx = sub(bi.vx, mul(dx, bjm)); bi.vy = sub(bi.vy, mul(dy, bjm)); bi.vz = sub(bi.vz, mul(dz, bjm))
			bj.vx = add(bj.vx, mul(dx, bim)); bj.vy = add(bj.vy, mul(dy, bim)); bj.vz = add(bj.vz, mul(dz, bim))
		}
	}
	for (let i = 0; i < 5; i++) {
		const b = bodies[i]
		b.x = add(b.x, mul(dt, b.vx)); b.y = add(b.y, mul(dt, b.vy)); b.z = add(b.z, mul(dt, b.vz))
	}
}

function energy () {
	let e = D(0)
	for (let i = 0; i < 5; i++) {
		const bi = bodies[i]
		e = add(e, mul(mul(D('0.5'), bi.mass), add(add(mul(bi.vx, bi.vx), mul(bi.vy, bi.vy)), mul(bi.vz, bi.vz))))
		for (let j = i + 1; j < 5; j++) {
			const bj = bodies[j]
			const dx = sub(bi.x, bj.x), dy = sub(bi.y, bj.y), dz = sub(bi.z, bj.z)
			e = sub(e, div(mul(bi.mass, bj.mass), sqrt(add(add(mul(dx, dx), mul(dy, dy)), mul(dz, dz)))))
		}
	}
	return e
}

offsetMomentum()
console.log(energy().setScale(9, RoundingMode.HALF_UP).toFixed(9))
for (let n = 0; n < N; n++) advance(D('0.01'))
console.log(energy().setScale(9, RoundingMode.HALF_UP).toFixed(9))

console.log('clbg-elapsed-ms', performance.now() - benchStart)
