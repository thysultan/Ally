# Ally

Pronounced L-I, Ally is a static programming language with semi-optional types. The language draws inspiration from C, JavaScript, Swift and PHP.

## Reserved

```
dec, int, flt, str, obj, def, fun, var, nil,
true, false, null,
import, export, as,
continue, break, return, throw, keyof, typeof, sizeof, instanceof,
try, catch, finally, if, else, for, in, of, while, do, switch, case,
super, extends, await, yield, async, asm
```

## Comments

Line comments start with `//` and end at the end of the line.

```
// This is a comment.
```

Block comments can nest and span multiple lines, starting with `/*` and ending with `*/`.

```
/* multi-line
   comment. */
```

Identifiers

Similar to other programming languages. Identifiers start with a letter or underscore and may contain letters, digits, and underscores. Case is sensitive.

```
nocase
camelCase
PascalCase
_under_score
abc123
ALL_CAPS
```

---

## Boolean

Booleans values are identified by either `true` or `false`, or `!0` or `0`. Boolean operations include:

1. && logical and
1. || logical or
1. ! logical not
1. <=, >=, <, >
1. <<=, >>=, <<, >>, <<<, >>>
1. ?. ?? ?= &&= ||= ??=
1. == equal
1. != unequal
1. === deep equal
1. !== deep unequal

## Number

Number literals are `dec` values. `dec` is a [DEC64](https://www.crockford.com/dec64.html) decimal floating point number: a 56-bit coefficient times ten to an exponent from -127 to 127. Whole numbers and fractions are the same type, and decimal fractions such as `0.1` are exact. Bindings, parameters, and fields may also use `int` or `flt`.

```
dec number = 64_000 // whole number
dec number = 64.125 // fraction
dec binary = 0b0101 // also included is octal, 0x and # hexadecimal notation (e.g. #0366d6)
```

Provides the usual operations: `+`, `-`, `*`, `/`, `++`, `--` etc.

```
dec a = ( 1 + 2.9 >> 2 / 1e6 + - 1 - 70e2 * 4 ) + 100
```

Both `.4` and `1.` are not valid, and must be pre/post-fixed with a zero.

```
1.0
0.4
```

Underscores and appended letters are ignored.

```
10_000_000km
```

## Integer

`int` is a 64-bit signed integer. Assigning to an `int` binding, parameter, or field truncates toward zero and saturates at the 64-bit range. `true` becomes `1`, `false` and `null` become `0`, and a string is parsed as a number first. Other values become `0`.

```
int count = 7
int half = 3.9   // 3
int n = '42'     // 42
int z = null     // 0
```

An expression built from `int` values, `int(...)` casts, and integer literals uses integer arithmetic: `+`, `-`, and `*` wrap on overflow, `/` and `%` truncate toward zero, bitwise operators work on the 64-bit bits, and shift counts are taken modulo 64. Integer literals on their own stay decimal, so `7 / 2` is `3.5` and an `int` divided by `2` is `3`. Division or remainder by zero throws.

```
int a = 7
a / 2            // 3
7 / 2            // 3.5
a << 65          // 14, the count is 65 modulo 64
```

Reading an `int` as an ordinary value boxes it as a `dec` number, so `typeof` of that value is `'number'`. `int(x)` converts with the same rules as assignment.

## Float

`flt` is a 64-bit IEEE-754 binary float. Arithmetic with a `flt` operand converts the other numeric operand to binary and returns a `flt`. `typeof` of a float is `'float'`.

```
flt a = 1.5
flt b = 2.25
a + b            // 3.75
typeof a         // 'float'
```

Binary floats are not decimal-exact: a sum of tenths can be `0.30000000000000004`. Floats can be `NaN`, `Infinity`, or `-Infinity`. Converting a float to `dec` keeps 17 significant digits; `NaN` and infinities become `null`.

`flt(x)` converts a number, boolean, or numeric string to float. Any other value becomes `null`.

## String

Strings are delimited with double quotes `"`, single quotes `'`, or backticks `` ` ``. String can span multiple lines. A string is stored as UTF-8. `sizeof`, indexing, `charCodeAt`, `slice`, and `indexOf` count bytes. `s[i]` and `charCodeAt` return that byte. Spread and `codePointAt` decode Unicode scalars. A lone surrogate becomes U+FFFD. Quote strings interpolate with `"@(name)"`. Backtick templates interpolate with `` `${expr}` ``.

```
str a = '
	Hello
	World
'
```

String concatenation uses `+`.

```
str a = 'Hello' + ' ' + 'World'
str b = `x${1 + 2}y`
```

A string or an identifier may use `\uXXXX` or `\u{H}`, with one to six hex digits and a maximum of `U+10FFFF`. The decoded text is the name or the string contents.

```
console.print("\u0041", "\u{41}")
var \u0061 = 11
```

## Regex

A regex literal is `#/pattern/flag`. `#` followed by hex digits stays a hex number, and `/` stays division. An unescaped `/` closes the pattern only outside a character class. `\/` is a slash in the pattern, and a `/` inside `[...]` stays in the pattern. `#//` is an empty pattern.

```
import sys as {console}

obj re = #/ell/i
console.print(typeof #/ell/)           // 'object'
console.print(#0366d6)                 // 222934
console.print(#/a\/b/)                 // {source:a\/b,flags:,test:function}
```

A regex is an object. Each evaluation of a regex literal creates an object with the properties `source`, `flags`, and a shared `test` method, and `typeof` returns `'object'`. A missing property returns `null`. `==` compares regex objects by identity, and `===` compares their properties deeply. Matching uses the pattern and flags compiled from the original literal.

```
import sys as {console}

console.print(#/ell/)                  // {source:ell,flags:,test:function}
console.print(#/ell/i)                 // {source:ell,flags:i,test:function}
console.print((#/ell/).source)         // ell
console.print((#/a/i).flags)           // i
console.print((#/ell/).missing)        // null
```

The pattern language follows ECMA-262 with Unicode mode off. Strings are UTF-8, and matching walks those bytes as Unicode scalars. The first-slice flags are `g`, `i`, `m`, and `s`. `i` folds case without Unicode mode. `m` changes `^` and `$`. `s` lets `.` match line terminators. `g` makes `str.replace` replace every match. `test`, `str.search`, and `str.split` ignore `g`.

```
import sys as {console}

console.print(#/ell/.test('hello'))                 // true
console.print(#/z/.test('hello'))                   // false
console.print(str.search('hello', #/l/))                 // 2
console.print(str.search('hello', #/z/))                 // -1
console.print(str.replace('a-b-c', #/-/g, '+'))          // a+b+c
console.print(str.replace('a-b-c', #/-/, '+'))           // a+b-c
console.print(str.split('a1b2', #/(\d)/))                // [a,1,b,2,]
console.print(str.replace('ab', #/(a)/, '$1$&'))         // aab
console.print(str.replace('a$b', '$', '-'))              // a-b
```

A regex replacement follows JavaScript `$`, `$&`, `` $` ``, `$'`, and `$n`. A string needle keeps `$` as a literal. `str.replaceAll` with a regex replaces every match whether or not the regex has `g`. Each call starts at the beginning of the subject. There is no `lastIndex`. A bad argument returns `null`. `str.split` with a missing separator still returns one piece.

An unterminated literal, a line break in the pattern, an invalid pattern, an unknown or duplicate flag, a named group, `$<...>` in a string-literal regex replacement, and Annex B legacy octal are compile errors. A nested-quantifier match that exceeds 100000 backtrack steps or a backtrack stack of 16384 throws `regex match step limit exceeded`, which `try` / `catch` can catch.

```
import sys as {console}

try {
	console.print(#/(a+)+b/.test('aaaaaaaaaaaaaaaaaaaaaaaaaaaaaa'))
} catch err {
	console.print(err)                   // regex match step limit exceeded
}
```

## Control

Control flow operators do not use parenthesis in contrast to function invocations. These share a common pattern of `keyword arguments {}`.

### Switch

```
switch condition {
	case a, b {
	}
	case c => 'return'
	else {
		print('default')
	}
}
```

### If..Else
```
if condition {
} else if condtion {
} else {
}
```

### Break and Continue

`break` leaves the nearest loop or switch. `continue` starts the next iteration of the nearest loop. Repeat the keyword after a dot to leave or continue further out: `break.break` leaves two breakable scopes, and `continue.continue` continues two loops. A switch counts for `break` and is skipped by `continue`. `if`, `try`, and a bare block do not count. A jump cannot cross a function boundary.

`break` and `continue` may take a value. `break outer` still yields a live `outer`. A nested `break` with no operand yields `null`. A jump that leaves `try` runs `finally` before the jump completes.

```
for dec i = 0, i < 3, i++ {
	for dec j = 0, j < 3, j++ {
		if j == 1 { continue.continue }
	}
}
while true {
	while true {
		break.break
	}
}
```

### Try..Catch

```
try {
} catch e {
} finally {
}
```

### For

```
for step < 100 {
}

for dec step = 0, step < 100, step++ {
}
```

### For..Of

```
for step of children {
}

for step of 0..10 {
}
```

A function whose body contains `yield` is a generator. Nested functions are checked on their own. Calling a generator does not run the body. The generator object has `next`, `return`, and `throw`. `next(value)` starts or resumes the body and returns `{value, done}`; the waiting `yield` evaluates to `value`, or to `null` when `next` is called with no argument. `return(value)` completes the generator with `value` and runs `finally` at a waiting `yield`. `throw(error)` raises `error` at a waiting `yield`. `for ... of` pulls each yielded value with `next` and resumes until the function returns. `yield` with no value yields `null`. `yield` may appear with `await` in the same function. `yield` outside a generator fails.

```
fun nums {
	yield 1
	yield 2
}

for step of nums() {
}

var g = nums()
g.next()
g.return()
```

## Function

Functions are first class values that have the type `function`. These share the form of `fun name arguments body`. The name of a function declaration is a constant binding and cannot be reassigned.

```
fun name {
}

fun name var a, var b {
}

fun name var ...args {
}

fun name var ...args, var a {
}

fun name var a, ...args {
}

fun name var a = 1 {
}

fun name var a = 1, var b = 2 {
}

fun name var {ref, age = 1}, var b {
}

fun name
	var {type, age = 1},
	dec b {
}
```

## Lambdas

Lambdas are identical to functions and share the same type of `function`. The expression immediatly after '=>' is the return value of a lambda function. A name bound with `=` , as in `fun name = () => {}`, can be reassigned.

```
(var a) => 'return'

(var a, var b) => 'return'

() => 'return'

(var ...args) => 'return'

(var ...args, var a) => 'return'

(var a, var ...args) => 'return'

(var {ref, age}) => 'return'

({ref, age = 1}) => 'return'

a = 1 => 'return'

(a = 1, var b = 2) => 'return'

({ref, age = 1}, dec b) => 'return'

(var a, var b?) => [a, b]
```

A trailing `?` on a typed parameter marks it optional; omitted arguments evaluate to `null` (unless given a default value).

## Invocations

```
print('Hello')

print('Hello', 'World')

print(print(print('Hello', 'World'))

print(
	print('Hello')
		print('World'))

print('Hello', fun name {
})

print(fun name => print(''))

print(fun name =>
	print(''))
```

## Types

Types are semi-optional(inferred where possible), you can attach them to function arguments, variable bindings and class bodies. The following primitive types exist.

```
number - DEC64 numbers, denoted as 'dec'
integer - 64-bit integers, denoted as 'int'
float - 64-bit IEEE-754 floats, denoted as 'flt'
nil - null, true and false, denoted as 'nil'
string - strings, denoted as 'str'
definition - types, denoted as 'def'

function - functions, denoted as 'fun'
object - objects, denoted as 'obj'
array - arrays, also denoted as 'obj'
```

In the form of examples this includes.

```
dec number = 64_000
dec number = 128.5
int count = 64
flt ratio = 1.5

nil nothing = null
nil flag = true

obj object = {dec len = 0, str text = ''}
str string = 'hello'
obj pattern = #/ell/i

obj array = ['hello']
obj array = ['hello', 'world']

obj array = [['hello'], ['world']]
obj array = [[vec()], [vec()]]
```

A type name called like a function converts a value: `dec('1.5')` is `1.5`, `int(2.5)` is `2`, `flt('1.5')` is `1.5`, `str(12)` is `'12'`, and `nil(x)` keeps `null`, `true` and `false` and turns any other value into its truthiness.

The use of types follow the pattern `type binding`.

```
dec age = 1

fun name dec age, obj subjects, obj person {
	return 'return'
}

fun name dec age, obj subjects, obj person => 'return'
```

## Class

Classes are created using the def keyword that follow the pattern `def Name ...args? {}`. The class name is a constant binding and cannot be reassigned.

```
def Person {
	obj object = {}
	obj dictionary = {['key', 'value']}
	var variable = var(1024)
	var number = dec(1024)
	var object = obj(1024)

	fun create (var name, var age) {}
	fun assign (var key, var value) {}
	fun destroy (var id) {}
	fun generic (def type, var value) {}
}
```

Class optional parameters resemble function parameters.

```
def Person ({var key}, var b = 1, obj c) {
	dec age = key
}
```

Fields are created statitically or through referenced named parameters.

```
def Person (var age, var year, {name}) {
	dec x = 0
	dec y = 0
	fun print => print('Hello' + 'World' + '!')
	fun write => x = value
}

obj person = Person('23', '1989', {name: 'Sultan'})

print('Name: ' + person.name 'Age: ' + person.age + ', Born In: ' + person.year)
```

Class instances are created when invoked. Parameters are passed to classes like functions.

```
obj person = Person(10, 1989, {name: 'Sultan'})
```

All named arguments in the class are assigned to a corrosponding field.

```
def Element (var type, {var ref, var key}, children) {
  fun handleEvent (obj event) {
    dispatchEvent(event, => print('dispatchEvent'))
  }
  fun dispatchEvent (obj event, fun callback) {
    try {
      callback(event)
    } catch e {
      throw e
    }
  }
}

fun createElement (var type, obj props, var ...children) {
  return Element(type, props, children)
}

obj person = Person('h1', {}, '')

print(person.type == 'h1')
```

Classes can extend other class.

```
def Person {
	fun getter (var key) {
		return super[key]
	}
}

def Student extends Person {
	fun get (var key) {
		super.getter(key)
	}
}

obj student = Student()
```

## Object

Plain objects are created using the `{}` (curly braces). Objects are immutable(size). Objects are created in two flavours, plain objects and dictionary objects.

```
obj plain = {
	dec age = 27
	dec year = 1989
	fun name var value => print(value)
	fun name var key, var value {
		return super[key] = value
	}
}

obj dictionary = {
	['age', 27],
	['year', 1989]
}
```

A plain object may use a computed key `{[expr]: value}` or a quoted key `{'age': 5}`. The key keeps Ally identity, so `o[1]` and `o['1']` stay distinct.

```
var k = 'age'
var o = {[k]: 27}
```

Destructuring may rename, nest, take an array rest, and use a computed key. `{a: b}` binds `b` from `a`. `{a: 1}` still supplies the default `1`. `{[k]: name}` binds `name` from the key in `k`.

```
var {a: {b}} = {a: {b: 3}}
var {a: c} = {a: 6}
var [head, ...tail] = [1, 2, 3]
var {[k]: name} = {age: 27}
```

While Dictionary objects can hold any key including objects plain objects can only hold string keys.

```
obj plain = {
	var age = 27,
	var year = 1989
}

obj dictionary = {
	[{}, 27],
	['year', 1989]
}
```

Object keys are matched by reference (identity), not by contents: looking up with a different `{}` will not match.

## In

The `in` operator returns whether a given key is present in an `object`.

```
'foo' in {var foo = 1} == true
```

## Sizeof

The `sizeof` operator returns the size of a given array/object/string and `nan` for invalid values.

```
print(sizeof [1, 2, 3])       // 3
print(sizeof {a: 1, b: 2})    // 2
print(sizeof 'Hello')         // 5
print(sizeof fun var a, var b {})     // 2
print(sizeof {[1, '1']})      // 1
```

## Typeof

The `typeof` operator returns the type of a given value in string form.

```
print(typeof [1, 2, 3])       // 'array'
print(typeof {a: 1, b: 2})    // 'object'
print(typeof "Hello")         // 'string'
print(typeof 2)               // 'number'
print(typeof flt(2))          // 'float'
print(typeof fun {})          // 'function'
print(typeof true)            // 'boolean'
print(typeof {[1, '1']})      // 'object'

print(switch typeof 100 {
	case 'object' => 'object'
	case 'number' => 'number'
})
```

## Instanceof

The `instanceof` operator returns the class that value is an instance of.

```
def Person {}
def Student extends Person {}

var persons = Person()
var student = Student()

persons instanceof Person == true
student instanceof Student === true
student instanceof Person === true
```

## Keyof

The `keyof` operator retrieves the corresponding keys from an `object`.

```
keyof {var foo, var bar} === ['foo', 'bar']
keyof [1...4] === [0, 1, 2, 3]
```


## Spread

The `...` operator is a generic operator that spreads it's contents onto the context of its binding. The different contexts include function arguments `fun (...arg)`, objects `{...a}` and arrays `[...a]`.

```
obj arr = [1, 2]
obj foo = {var foo = 1}

{...foo, var bar = 2} === {var foo = 1, var bar = 2}

[0, ...arr] === [0, 1, 2]

fun name var ...args {
	print(typeof args === 'array')
}
```

## Range

The `..` operator is a generic range that generates an array with the contents made of the range of values of its binding.

```
1..3 === [1, 2, 3]
```

## Array

Array literals are delimited with brackets `[`, `]` and share the form `[1, 2, 3]`.

```
// create
dec arr[] = [0, 2, 3, 4...6]

// assigment
arr[0] = 1

// deep compare
arr === [1, 2, 3, 4, 5, 6]

// length
sizeof arr == 6
```

`arr?.[i]` reads an index only when `arr` is not `null`. `f?.()` calls `f` only when `f` is not `null`. A later `.`, `[]`, or `()` in the same chain is skipped when the chain stops. Parentheses end the chain.

```
console.print(null?.[0], [4, 5]?.[1])
```

## Standard Library

Imports are constant. The name from `import sys as sys`, `import math as math`, `import sys as {console}`, or `import "./file.ally" as Foo` cannot be reassigned, and the imported object cannot be written: adding a key, removing a key, or reassigning a property is a compile error, including through an alias such as `var m = math`.

A function declaration `fun name ...` and a class `def Name ...` are constant bindings too. A lambda binding written with `=` can be reassigned: `fun name = () => {}`. When the compiler proves a name is never reassigned, it compiles that name as a constant: a call skips the identity check, an object keeps its literal shape, and a primitive is inlined. A name that is reassigned uses the general path from that write onward.

### Network

```
import net as {stringify, parse, fetch, serve}

stringify(obj target) str
parse(str text) obj
fetch(str url) obj
fetch(str url, obj init) obj
serve(fun handler)
serve(obj options, fun handler)
serve(fun handler, obj options)
```

`parse` reads one RFC 8259 JSON value and returns the matching Ally object, array, string, number, boolean, or `null`. Surrounding JSON whitespace is allowed. Invalid JSON, leftover text, a non-string argument, and `null` from a failed `sys.read` throw a value that `try`/`catch` can catch. A JSON number that DEC64 cannot represent becomes `null`. `stringify` is unchanged.

`fetch` is a runtime HTTP client for `http` and `https` URLs. It returns a promise and does not block the caller. After the program body finishes, the process stays alive until pending fetches and promise callbacks have run. `promise.then(onFulfilled)` and `promise.catch(onRejected)` each return a new promise. The fulfilled value is a plain object with `ok`, `status`, `url`, `body`, and `headers`. `ok` is true for status 200 through 299. An HTTP error status still fulfills with that object. A bad argument, a non-`http`/`https` URL, or a network failure rejects. The optional `init` object may set `method`, `headers`, and `body`. If a `then` callback returns a promise, the next callback waits for that promise. A rejection with no `catch` is thrown when the program would otherwise exit. Redirects are followed. TLS verification stays on. `fetch` uses `/usr/bin/curl`. Compile-time URL imports stay separate: a built program does not refetch imported modules.

`await` unwraps a promise. `await` of a thenable looks up `then`, calls it with resolve and reject, wraps those callbacks in a runtime promise, and waits for that promise. The promise mark stays on promises the runtime created. `await` of any other value returns that value. A function returns a promise only when a pending `await` suspends it. If every `await` finishes without suspending, the call returns the function's result, even when the body contains `await`. Calling it starts the body and returns when the body finishes or reaches a pending `await`. Top-level `await` is allowed. A rejected promise throws, and `try`/`catch` can catch it. A function that also contains `yield` is a generator, and `await` runs when `for ... of` pulls the next value. `async` is reserved for later multithreaded concurrency. It does not mark a function yet, and `await` does not require it.

```
import sys as {console}
import net as {fetch}

console.print('start')
var got = await fetch('http://127.0.0.1:18780/data.json')
console.print(got.status)
```

`serve` starts an HTTP server and runs a single-threaded event loop. The handler receives a request object with `method`, `url`, `path`, `headers`, and `body`. It may return a string body, or an object with `status`, `headers`, and `body`. A thrown handler error becomes status 500 unless `onError` returns a response. The default listen address is `0.0.0.0:8000`. `options` may set `hostname`, `port`, `handler`, `onListen`, and `onError`. `serve` does not return while the server is running. A handler may `await` and return the later value. If the handler returns a promise, `serve` sends the response when that promise settles.

```
import sys as {read}
import net as {parse}

try {
  parse(read("data.json"))
} catch var e {
  // missing file or invalid JSON
}
```

A quoted import specifier that starts with `http://` or `https://` loads Ally source from that URL at compile time with `/usr/bin/curl`. Named and namespace imports work the same way as local files. A local file may import a URL. A URL module may import a builtin, another `http` or `https` URL, or a relative URL resolved against the importing module URL per RFC 3986. If that relative URL does not end in `.ally` and the first GET fails, the compiler retries with `.ally` appended. From a URL module, `./`, `../`, a bare name, and a leading `/` stay on the URL graph; `file:` and other schemes fail. The same final URL after redirects is compiled once. A later `ally` or `--emit` fetches again. After a successful build, running the program does not fetch those modules. Compiling a URL import trusts that origin as native code with host I/O.

```
import 'https://127.0.0.1:18781/add.ally' as {add}
```


### System

```
import sys as {console}
// or: import sys as sys  (sys.console.print)

console.print(...arguments)
console.write(...arguments)
console.clear(...arguments)
console.yield(...arguments)
```

### Date

```
import date as date
// or: import date as {now}

date.now() dec
```

`date.now()` returns the current time as whole milliseconds since the Unix epoch (1970-01-01T00:00:00Z).

### Performance

```
import performance as performance
// or: import performance as {now}

performance.now() dec
```

`performance.now()` returns monotonic milliseconds since the `performance` module was first loaded. The value is a `dec` with sub-millisecond resolution, so it is the clock to use when timing work. It does not follow wall-clock adjustments.

### Math

```
import math as math

math.random() dec
math.abs(dec target) dec
math.ceil(dec target) dec
math.floor(dec target) dec
math.round(dec target) dec
math.sign(dec target) dec
math.trunc(dec target) dec
math.sqrt(dec target) dec
math.cbrt(dec target) dec
math.log(dec target) dec
math.cos(dec target) dec
math.cosh(dec target) dec
math.sin(dec target) dec
math.tan(dec target) dec
math.max(dec ...arguments) dec
math.min(dec ...arguments) dec
math.hypot(dec ...arguments) dec
math.acos(dec target) dec
math.acosh(dec target) dec
math.asin(dec target) dec
math.asinh(dec target) dec
math.atan(dec target) dec
math.atanh(dec target) dec
math.atan2(dec y, dec x) dec
math.clz32(dec target) dec
math.exp(dec target) dec
math.expm1(dec target) dec
math.fround(dec target) dec
math.imul(dec a, dec b) dec
math.log1p(dec target) dec
math.log2(dec target) dec
math.log10(dec target) dec
math.pow(dec base, dec exponent) dec
math.sinh(dec target) dec
math.tanh(dec target) dec

math.E
math.LN10
math.LN2
math.LOG10E
math.LOG2E
math.PI
math.SQRT1_2
math.SQRT2
```

Functions work in decimal, never through binary doubles. `math.sin`, `math.cos` and `math.tan` reduce even the largest arguments exactly, against 250 digits of 2/π, so `math.tan(1e30)` is `0.09048506806330217`. `abs`, `ceil`, `floor`, `round`, `sign`, `trunc`, `imul` and `clz32` are exact on the DEC64 coefficient. The other functions are computed with a 34-digit decimal intermediate and rounded once to DEC64, so `math.sqrt(2)` is `1.414213562373095` and `math.sin(math.PI)` is the true sine of the 17-digit decimal `math.PI`. `math.round` rounds halves toward positive infinity, like JavaScript. `math.fround` is binary by definition: it gives the exact value of the nearest float32, rounded once to DEC64. `math.random` returns a 16-digit decimal fraction. A result or argument that DEC64 cannot hold (infinities, magnitudes past about 3.6e143) is `nan` (null), as are domain errors such as `math.sqrt(-1)` and `math.log(0)`, and `math.max()` with no arguments.

### Number

The number helpers are called on the `dec` type as `dec.name(...)`. The `int` type has `toString`. The `flt` type has `toFixed`, `toString`, `isNaN`, and `isFinite`. `nil.toString` formats `null`, `true`, and `false`. `obj.toString` formats objects, arrays, and regexes. `var.toString` formats any value.

```
dec.isNaN(dec value) bool
dec.isFinite(dec value) bool
dec.isInteger(dec value) bool
dec.isSafeInteger(dec value) bool
dec.parseFloat(str text) dec
dec.parseInt(str text, dec radix) dec

dec.valueOf(dec value) dec
dec.toString(dec value, dec radix) str
int.toString(dec value, dec radix) str
dec.toFixed(dec value, dec digits) str
dec.toPrecision(dec value, dec digits) str
dec.toExponential(dec value, dec digits) str
dec.toLocaleString(dec value) str
dec.toScientific(dec value) str
dec.toEngineering(dec value) str
dec.format(dec value, dec places, str separator, dec separation, str point) str
dec.fromString(str text, str separator, str point) dec

flt.toFixed(flt value, dec digits) str
flt.toString(flt value, dec radix) str
flt.isNaN(flt value) bool
flt.isFinite(flt value) bool

nil.toString(nil value) str
obj.toString(obj value) str
var.toString(var value, dec radix) str

dec.EPSILON
dec.MAX_SAFE_INTEGER
dec.MIN_SAFE_INTEGER
dec.MAX_VALUE
dec.MIN_VALUE
dec.NaN
dec.POSITIVE_INFINITY
dec.NEGATIVE_INFINITY
```

Numbers follow the [DEC64](https://www.crockford.com/dec64.html) spec (56-bit signed coefficient, 8-bit signed exponent `-127..127`): `dec.MAX_SAFE_INTEGER` is `36028797018963967` (`2^55 - 1`), `dec.MIN_SAFE_INTEGER` is `-36028797018963968` (`-2^55`), `dec.EPSILON` is `1e-16`, `dec.MAX_VALUE` is `36028797018963967e127`, and `dec.MIN_VALUE` is `1e-127`. DEC64 has no infinities, so `dec.POSITIVE_INFINITY`, `dec.NEGATIVE_INFINITY` and `dec.NaN` are `nan` (`null`). `dec.isNaN` is true for `null` only. Rounding is exact decimal half-away-from-zero. `toLocaleString` formats for en-US with at most three fraction digits.

Numbers become text as [dec64.string](https://www.crockford.com/dec64.string.html) describes. `console.print` and `dec.toString` use standard mode: positional, unless that needs more than 20 integer digits or more than 18 digits after the point (leading zeros included), when it switches to scientific. Exponents read `e21` and `e-19`, with no plus sign, and trailing fraction zeros are dropped.

```
console.print(1e20, 123456789012345678, 0.000000000000000001, 0.0000000000000000001)
// 1e20 123456789012345680 0.000000000000000001 1e-19
dec.toScientific(1024)                // 1.024e3
dec.toEngineering(0.5)                // 500e-3, the exponent is a multiple of three
dec.format(1234567.5, 2, ",")         // 1,234,567.50
dec.format(1234567.891, 0, " ", 3, ",") // 1 234 567,891
dec.fromString("1,234.5", ",")        // 1234.5
```

`dec.format` takes the least number of fraction digits (`places`, default 0), a separator placed between groups of integer digits (default none), the digits per group (`separation`, default 3), and the decimal point (default `.`, and `""` leaves it out). `dec.fromString` reads a whole string as one number (an optional `-`, digits with separators, one point and an `e` exponent) and is `null` for anything else, where `dec.parseFloat` reads the longest leading number as JavaScript does. `dec.toExponential` and `dec.toPrecision` keep JavaScript's `e+N` form (for example `dec.toPrecision(1234.5, 3)` is `1.23e+3`). `dec.toString` with a radix other than 10 converts the exact decimal value, giving as many digits as carry 17 significant decimal digits: `dec.toString(255, 16)` is `ff` and `dec.toString(0.5, 2)` is `0.1`.
