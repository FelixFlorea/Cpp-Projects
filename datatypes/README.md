# Algebra Library for C++20

A **header-only C++20 library** for polynomials, modular arithmetic, square matrices, arbitrary-precision integers and exact fractions, designed around **algebraic structures**: rings, commutative rings and fields.

The core idea is that **every operation asks for exactly the algebraic structure it needs**. Polynomial division requires coefficients from a field, so `polynomial<int> / polynomial<int>` does **not compile**: the mistake is caught by the compiler instead of producing a wrong result at run time. The same rule decides, at compile time, whether ℤ<sub>n</sub> is a field: `modular_element<unsigned int, 7>` has division, `modular_element<unsigned int, 6>` does not.

```cpp
#include "datatypes/algebra.h"
#include <iostream>

int main() {
    polynomial<int> P = {1, 2, 3};      // 1 + 2X + 3X^2
    polynomial<int> Q = {4, -1};        // 4 - X
    std::cout << P * Q << "\n";         // -3X^3+10X^2+7X+4
}
```

The project started as a single-file polynomial library and was split into one header per type, with exact number types (`bigInt`, `rational`) added on top.

---

## Table of contents

1. [Features](#features)
2. [Getting started](#getting-started)
3. [Quick tour](#quick-tour)
4. [Design philosophy](#design-philosophy)
5. [Algebraic concepts](#algebraic-concepts)
6. [`modular_element<T, mod>`](#modular_elementt-mod)
7. [`matrix<T, n>`](#matrixt-n)
8. [`polynomial<T>`](#polynomialt)
9. [`bigInt`](#bigint)
10. [`rational`](#rational)
11. [Error handling](#error-handling)
12. [Compile-time errors by design](#compile-time-errors-by-design)
13. [Complexity](#complexity)
14. [Benchmark: Karatsuba threshold](#benchmark-karatsuba-threshold)
15. [Testing](#testing)
16. [Known limitations](#known-limitations)
17. [Roadmap](#roadmap)
18. [FAQ](#faq)
19. [Author](#author)

---

## Features

| Component | What it provides |
| --- | --- |
| `ring`, `commutative_ring`, `field` | C++20 concepts describing algebraic structures |
| `modulus_type` | a concept restricting the modulus to unsigned integers (16, 32 or 64 bits) |
| `is_commutative<T>` | an explicit list of types whose multiplication is commutative; each type registers itself |
| `modular_element<T, mod>` | integers modulo any `mod` up to 2⁶⁴; a field exactly when `mod` is prime, checked at compile time with Miller–Rabin |
| `matrix<T, n>` | n×n matrices over any ring; itself a (non-commutative) ring |
| `polynomial<T>` | polynomials over any ring, itself a ring: addition, subtraction, scalar and polynomial multiplication (schoolbook and Karatsuba), division with remainder, evaluation, derivative, antiderivative, input/output |
| `bigInt` | arbitrary-precision signed integers |
| `rational` | exact fractions of `bigInt`s, always in lowest terms; a field |
| `std::complex<float / double / long double>` | registered as fields |

The library depends **only on the standard library**.

### Structure

```
datatypes/
├── concepts.h     ring, commutative_ring, field, modulus_type, is_commutative
├── modular.h      modular_element<T, mod>, compile-time Miller–Rabin
├── matrix.h       matrix<T, n>
├── polynomial.h   polynomial<T>
├── bigint.h       bigInt
├── rational.h     rational
└── algebra.h      includes everything
bigint_test.cpp    test suite (assert-based)
```

Each file includes only what it uses. `concepts.h` defines the rules; every type registers its own properties (for example `is_commutative<rational> = true` at the end of `rational.h`), so a new type can be added without touching the existing files.

---

## Getting started

### Requirements

- A compiler with **C++20** support, including concepts. Tested with GCC 13 and Clang 18.
- GCC or Clang specifically, because `modular_element` uses the `unsigned __int128` extension for 64-bit moduli.
- Nothing else: no build system, no external dependencies.

### Usage

Copy the `datatypes/` folder next to your code and include everything:

```cpp
#include "datatypes/algebra.h"
```

or only what you need, for example `#include "datatypes/rational.h"`.

Compile with C++20 enabled:

```bash
g++ -std=c++20 main.cpp -o main
./main
```

---

## Quick tour

### Integer polynomials

```cpp
polynomial<int> P = {1, 2, 3};      // coefficients from X^0 upwards: 1 + 2X + 3X^2
polynomial<int> Q = {4, -1};        // 4 - X

P + Q;              // 3X^2+X+5
P * Q;              // -3X^3+10X^2+7X+4
Q - P;              // -3X^2-3X+3
-P;                 // -3X^2-2X-1
2 * P;              // 6X^2+4X+2
P(2);               // 17       (Horner evaluation)
derivative(P);      // 6X+2
degree(P);          // 2
P[1];               // 2        (coefficient of X)
P[10];              // 0        (above the degree, every coefficient is 0)
P - P;              // 0        (normalized: degree 0, no trailing zeros)
```

### Modular arithmetic

```cpp
using Z7 = modular_element<unsigned int, 7>;

Z7 a(3), b(5);
a + b;              // 1
a - b;              // 5
a * b;              // 1
a / b;              // 2
-a;                 // 4
a.inverse();        // 5        (3 · 5 = 15 ≡ 1 mod 7)
Z7::pow_log(a, 6);  // 1        (Fermat's little theorem)
Z7::pow_log(a, -1); // 5        (negative exponents use the inverse)
Z7(-10);            // 4        (negative values are reduced into [0, 6])
```

Moduli up to 2⁶⁴ work, with no overflow:

```cpp
using Zbig = modular_element<unsigned long long, 18446744073709551557ULL>;  // largest 64-bit prime
Zbig(-1) * Zbig(-1);    // 1
Zbig(-1) + Zbig(-1);    // 18446744073709551555
```

### Polynomials over a field: division with remainder

```cpp
polynomial<Z7> A = {Z7(1), Z7(0), Z7(2), Z7(3)};   // 1 + 2X^2 + 3X^3
polynomial<Z7> B = {Z7(2), Z7(1)};                 // 2 + X

A / B;              // 3X^2+3X+1
A % B;              // 6
divide_qr(A, B);    // {3X^2+3X+1, 6}   (both in one pass)
A(Z7(-2));          // 6        (remainder theorem: A mod (X + 2) = A(-2))
antiderivative(A);  // 6X^4+3X^3+X
```

### Exact polynomials over the rationals

```cpp
polynomial<rational> R1 = {rational(1), rational(0), rational(1)};   // X^2 + 1
polynomial<rational> R2 = {rational(1), rational(2)};                // 2X + 1

R1 / R2;            // (1/2)X-1/4
R1 % R2;            // 5/4
antiderivative(R1); // (1/3)X^3+X
```

### Real polynomials

```cpp
polynomial<double> D1 = {-1.0, 0.0, 1.0};   // X^2 - 1
polynomial<double> D2 = {-1.0, 1.0};        // X - 1

D1 / D2;            // X+1
D1 % D2;            // 0
```

### Big integers and fractions

```cpp
bigInt x("123456789012345678901234567890");
x * x;                          // 15241578753238836750495351562536198787501905199875019052100
pow(bigInt(2), 100);            // 1267650600228229401496703205376
cmmdc(bigInt(12), bigInt(18));  // 6

rational h(0);
for (int i = 1; i <= 20; i++)
    h += rational(1, i);
h;                              // 55835135/15519504   (exact)
h.toDouble();                   // 3.59774
rational(6, 8);                 // 3/4                 (always in lowest terms)
pow(rational(2, 3), -2);        // 9/4
```

### Matrices: Fibonacci in logarithmic time

```cpp
//  [1 1]^n   [F(n+1)  F(n)  ]
//  [1 0]   = [F(n)    F(n-1)]
matrix<long long, 2> F = {{1, 1}, {1, 0}};
matrix<long long, 2>::pow_log(F, 10).m[0][1];   // 55

matrix<bigInt, 2> G = {{1, 1}, {1, 0}};
matrix<bigInt, 2>::pow_log(G, 100).m[0][1];     // 354224848179261915075
```

With `long long`, `n` can go up to 91. With `bigInt` there is no limit, and with `matrix<modular_element<unsigned int, p>, 2>` the result is computed modulo `p`.

### Nested structures

Because `polynomial` and `matrix` are themselves rings, they can be used as coefficients:

```cpp
// multivariate polynomials: polynomials in Y whose coefficients are polynomials in X
using PQ = polynomial<rational>;
polynomial<PQ> X = {PQ{rational(0), rational(1)}};
polynomial<PQ> Y = {PQ(0), PQ(1)};
(X + Y) * (X + Y);      // X^2 + 2XY + Y^2

// matrix coefficients: the order of the factors is preserved
using M2 = matrix<bigInt, 2>;
M2 A = {{0, 1}, {0, 0}}, B = {{0, 0}, {1, 0}};
polynomial<M2> P = {A, M2(1)};      // A + X
polynomial<M2> Q = {B, M2(1)};      // B + X
(P * Q)[0] == A * B;                // true, and A * B != B * A
```

---

## Design philosophy

1. **Algebra first.** The code states the same rules as the mathematics. Operations are constrained by concepts, so an operation without mathematical meaning is rejected at compile time.
2. **Invariants protected by the type.** Each class that has a rule to keep makes its data private and enforces the rule in its constructors:
   - `modular_element`: the stored value is always in `[0, mod − 1]`;
   - `polynomial`: the coefficient vector is never empty and never ends in a zero (except for the zero polynomial);
   - `bigInt`: no leading zeros, and zero is never negative;
   - `rational`: always in lowest terms, with a positive denominator; zero is `0/1`.

   `matrix` has no such rule (any n×n values form a valid matrix), so it is a `struct` with public data.
3. **Each type describes itself.** `concepts.h` only defines the rules. A type declares that it is commutative, or provides `inverse`, in its own file, so the library grows without editing existing files.
4. **No hidden conversions where they would be dangerous.** Converting constructors of `modular_element`, `matrix` and `polynomial` are `explicit`: an `int` never silently becomes a `modular_element`. `bigInt` and `rational` deliberately accept plain integers implicitly (`a + 5`), because the conversion is exact and lossless.
5. **Zero runtime cost for the checks.** Concepts, and the primality test on the modulus, are evaluated entirely at compile time.

---

## Algebraic concepts

```
ring  →  commutative_ring  →  field
```

Each level contains the previous one and adds one requirement.

### `ring<T>`

```cpp
template <typename T>
concept ring =
    std::regular<T> and
    requires(T a, T b) {
        {-a}     -> std::same_as<T>;
        {a + b}  -> std::same_as<T>;
        {a - b}  -> std::same_as<T>;
        {a * b}  -> std::same_as<T>;
        {a += b} -> std::same_as<T&>;
        {a -= b} -> std::same_as<T&>;
        {a *= b} -> std::same_as<T&>;
        {T(0)}   -> std::same_as<T>;
        {T(1)}   -> std::same_as<T>;
    };
```

| Requirement | Meaning |
| --- | --- |
| `std::regular<T>` | the type behaves like a value: default-constructible, copyable, movable, equality-comparable |
| `-a` | every element has an additive inverse |
| `a + b`, `a - b`, `a * b` | closed operations that return a `T` |
| `+=`, `-=`, `*=` returning `T&` | in-place operations that return the modified object itself |
| `T(0)`, `T(1)` | the additive and multiplicative identities, built from the integers 0 and 1 |

Because `T(1)` is required, the concept describes a **ring with unity**.

### `commutative_ring<T>`

```cpp
template <typename T>
concept commutative_ring = ring<T> and is_commutative<T>;
```

Commutativity cannot be checked by the compiler: for matrices, both `a * b` and `b * a` compile, but they give different results. Commutative types are therefore **declared explicitly**. The default is `false`; built-in types are registered in `concepts.h`, and every other type registers itself in its own header:

```cpp
// concepts.h
template <> inline constexpr bool is_commutative<int> = true;
template <> inline constexpr bool is_commutative<double> = true;
template <> inline constexpr bool is_commutative<std::complex<double>> = true;   // ...

// modular.h, bigint.h, rational.h
template <typename T, T mod>
inline constexpr bool is_commutative<modular_element<T, mod>> = true;
template <> inline constexpr bool is_commutative<bigInt> = true;
template <> inline constexpr bool is_commutative<rational> = true;

// polynomial.h: a polynomial ring is commutative exactly when its coefficients are
template <typename T> requires ring<T>
inline constexpr bool is_commutative<polynomial<T>> = is_commutative<T>;
```

Forgetting to register a commutative type only costs speed (the schoolbook multiplication is used instead of Karatsuba); the result stays correct.

### `field<T>`

```cpp
template <typename T>
concept field = commutative_ring<T> and
    requires(T a, T b) {
        {inverse(a)} -> std::same_as<T>;
        {a / b}      -> std::same_as<T>;
        {a /= b}     -> std::same_as<T&>;
    };
```

The free function `inverse(a)` is what separates a real field from a type that merely has a `/` operator. `int` and `bigInt` have `a / b` (integer division) but no `inverse`, so they are correctly **not** fields.

All fields are assumed to be commutative (quaternion-like structures are out of scope).

`inverse` overloads for `float`, `double` and `std::complex` are declared **before** the concepts, because for types outside the library the compiler only looks for functions declared earlier in the file. The overloads for the library's own types can appear later, because the compiler also searches next to the type (argument-dependent lookup).

### `modulus_type<T>`

```cpp
template <typename T>
concept modulus_type =
    std::same_as<T, unsigned short> or
    std::same_as<T, unsigned int> or
    std::same_as<T, unsigned long> or
    std::same_as<T, unsigned long long>;
```

The allowed types are listed explicitly, because `std::unsigned_integral` would also accept `bool` and character types. `unsigned long` is needed in addition to `unsigned long long` because, on Linux, `std::uint64_t` and `std::size_t` are `unsigned long`.

### Which types satisfy which concept

| Type | `ring` | `commutative_ring` | `field` |
| --- | :---: | :---: | :---: |
| `int`, `long long`, `bigInt` | yes | yes | no |
| `float`, `double`, `std::complex<double>`, `rational` | yes | yes | yes |
| `modular_element<T, p>`, p prime | yes | yes | yes |
| `modular_element<T, n>`, n composite | yes | yes | no |
| `matrix<T, n>` | yes | no | no |
| `polynomial<T>` | yes | if `T` is | no |

### What each operation requires

| Operation | Requires |
| --- | --- |
| `polynomial<T>`, `matrix<T, n>` | `ring<T>` |
| polynomial `+`, `-`, `*`, `derivative`, evaluation | `ring<T>` |
| Karatsuba multiplication | `commutative_ring<T>` |
| polynomial `/`, `%`, `divide_qr`, `antiderivative` | `field<T>` |
| `modular_element` `inverse`, `/`, `/=` | prime modulus |

---

## `modular_element<T, mod>`

```cpp
template <typename T, T mod>
requires modulus_type<T>
class modular_element;
```

An element of ℤ<sub>mod</sub>. Both the storage type and the modulus are **template parameters**, so they are part of the type:

- `modular_element<unsigned int, 7>` and `modular_element<unsigned int, 11>` are different types and cannot be mixed by accident;
- the compiler knows the modulus in advance and can optimize the `%` operation;
- `modular_element<double, 7>` and `modular_element<int, 7>` do not compile (`modulus_type`), and a modulus below 2 is rejected by a `static_assert`.

### Ring or field: decided at compile time

Every modulus gives a commutative ring. `inverse`, `/` and `/=` carry the constraint `requires (is_prime(mod))`, so they only exist for prime moduli. `field<modular_element<unsigned int, 6>>` is therefore false without any extra code: the concept simply does not find `inverse`.

`is_prime` is a **deterministic Miller–Rabin test** written as `constexpr`, so it runs inside the compiler and costs nothing at run time:

1. write n − 1 = d · 2ˢ with d odd;
2. for each base a, compute aᵈ mod n and square it up to s − 1 times;
3. if n is prime, this sequence must either start at 1 or pass through n − 1 (the only square roots of 1 modulo a prime are ±1); otherwise n is composite.

With the first 12 primes (2, 3, …, 37) as bases, the test is **exact for every n < 2⁶⁴**. It correctly rejects Carmichael numbers such as 561, which fool the simpler Fermat test.

### Invariant

The stored value `v`, of type `T`, is always in `[0, mod − 1]`. It is private, so it cannot be set to an invalid value from outside.

### Constructors

| Constructor | Access | Behaviour |
| --- | --- | --- |
| `modular_element()` | public | the element 0 |
| `explicit modular_element(long long x)` | public | the **safe** path: reduces any value, including negative ones and the smallest `long long`, into `[0, mod − 1]` |
| `modular_element(T val, direct_tag)` | private | the **fast** path: stores a value that is already reduced, skipping `%` |

### Operations without overflow

| Operation | Implementation |
| --- | --- |
| `a + b` | checks `a >= mod - b` before adding, so the sum never exceeds `T`, even for moduli close to 2⁶⁴ |
| `a - b` | `a - b` or `a + (mod - b)`, never negative |
| `a * b` | product in a wider type: `unsigned long long` for moduli up to 32 bits, `unsigned __int128` for 64-bit moduli |
| `-a` | `mod - v`, with 0 handled separately |
| `a / b` | `a * b.inverse()` (prime modulus only) |
| `+=`, `-=`, `*=`, `/=` | in place, using the same overflow-free helpers |
| `==` | compares values (`!=` is generated automatically in C++20) |
| `val()` | read-only access to the stored value |
| `<<`, `>>` | print the value; read a `long long` and reduce it |

### Exponentiation and inverse

- `pow_log(base, exp)` uses **binary exponentiation**: O(log exp). A negative exponent uses the inverse, a⁻ᵉ = (a⁻¹)ᵉ; for a composite modulus it throws, because the inverse does not always exist.
- `inverse()` uses **Fermat's little theorem**: a⁻¹ = a<sup>mod − 2</sup>. The exponent is handled as an unsigned 64-bit value, so it works for moduli above 2⁶³. It throws for 0.
- A free function `inverse(a)` is also provided, as required by the `field` concept.

---

## `matrix<T, n>`

```cpp
template <typename T, unsigned int n>
requires ring<T>
struct matrix {
    T m[n][n];
    ...
};
```

A square n×n matrix whose elements come from any ring. The size is a template parameter, so matrices of different sizes are different types. Elements are stored in a fixed-size array (no dynamic allocation) and accessed directly as `M.m[i][j]`.

`matrix` is itself a **ring** (not commutative), so it can be used as a polynomial coefficient or nested inside another matrix.

### Members and functions

| Member / function | Description |
| --- | --- |
| `matrix()` | the zero matrix |
| `explicit matrix(long long c)` | the scalar matrix c·I; `matrix(0)` is the zero matrix and `matrix(1)` the identity, which is what makes `matrix` a ring |
| `matrix M = {{a, b}, {c, d}};` | brace initialization; throws `std::invalid_argument` if the dimensions do not match |
| `static identity()` | the identity matrix |
| `-M`, `M1 + M2`, `M1 - M2`, `M1 * M2` | matrix operations |
| `+=`, `-=`, `*=` | in-place versions |
| `==` | element-wise comparison |
| `transpose(M)`, `trace(M)` | transpose and sum of the diagonal |
| `static pow_log(base, exp)` | binary exponentiation; throws for a negative exponent |
| `<<`, `>>` | prints row by row as `[ a b ]`; reads the n² elements row by row |

### Implementation notes

- **Loop order `i, k, j`** in multiplication: matrices are stored row by row, so with `j` in the innermost loop the memory is read sequentially, which is cache-friendly.
- **Factor order is preserved** (`m1[i][k] * m2[k][j]`), so multiplication is also correct for non-commutative element types.
- **`*=` is not in place** (`m1 = m1 * m2`): every new element needs several old ones, so writing in place would overwrite values that are still needed.
- **`>>` is all-or-nothing**: input is read into a temporary matrix, and the target is only changed if every element was read successfully.

---

## `polynomial<T>`

```cpp
template <typename T>
requires ring<T>
class polynomial;
```

Coefficients are stored in **increasing order**: index `i` holds the coefficient of Xⁱ. This makes the formulas natural: in a product, Xⁱ · Xʲ lands at index `i + j`.

`polynomial<T>` is itself a **ring**, commutative exactly when `T` is. This allows polynomials in several variables (`polynomial<polynomial<T>>`) and polynomials with matrix coefficients.

### Invariant: always normalized

1. the coefficient vector is **never empty**; the zero polynomial is `{0}`;
2. the last coefficient is **never zero**, except for the zero polynomial.

The private function `normalize()` is called by every constructor and every in-place operation. Consequences:

- `degree()` is always simply `size − 1`;
- `operator==` compares coefficient vectors directly.

By convention, the degree of the zero polynomial is 0.

### Constructors

| Constructor | `explicit` | Use |
| --- | :---: | --- |
| `polynomial()` | — | the zero polynomial |
| `polynomial(std::initializer_list<T>)` | no | `polynomial<int> P = {1, 2, 3};` |
| `polynomial(const std::vector<T>&)` | yes | conversion from a vector |
| `polynomial(const T& c)` | yes | the constant polynomial c |
| `polynomial(I c)`, `I` any integer type | yes | the constant polynomial `T(c)`; gives `polynomial(0)` and `polynomial(1)`, required by `ring` |

For `modular_element` coefficients, each value must be written explicitly, because that constructor is `explicit`: `polynomial<Z7> A = {Z7(1), Z7(2)};`.

### Member functions

| Member | Description |
| --- | --- |
| `degree()` | the degree, as an `int` |
| `operator[](int i)` | the coefficient of Xⁱ; returns `T(0)` above the degree; throws for a negative index |
| `set_coef(int i, T val)` | sets a coefficient, extending the polynomial if needed, then renormalizes |
| `operator()(T x)` | evaluation with **Horner's scheme**: P(x) = a₀ + x(a₁ + x(a₂ + …)) |
| `get_coefficients()` | `const` reference to the coefficient vector |
| `+=`, `-=` | **in place**: work directly on the coefficient vector, without building a new polynomial |

`operator[]` returns a **copy**, so coefficients can only be read through it. Writing `P[2] = 0` could break the normalization invariant; `set_coef` exists for writing and renormalizes.

### Free functions and operators

| Function / operator | Description |
| --- | --- |
| `degree(P)` | the degree, in mathematical notation |
| `-P`, `P1 + P2`, `P1 - P2` | coefficient by coefficient |
| `c * P`, `P * c` | multiplication by a scalar (factor order preserved) |
| `P1 * P2` | polynomial multiplication, with automatic algorithm choice |
| `divide_qr(P1, P2)` | quotient and remainder in **one pass**, as a `std::pair` (requires `field<T>`) |
| `P1 / P2`, `P1 % P2` | quotient and remainder, built on `divide_qr` |
| `*=`, `/=`, `%=` | compound assignment |
| `==` | equality |
| `derivative(P)` | the derivative |
| `antiderivative(P)` | the antiderivative with integration constant 0 (requires `field<T>`) |
| `<<` | prints from the highest degree down (see below) |
| `>>` | reads the degree, then the coefficients from X⁰ upwards |

Helper functions are also available: `shift_left(k, P)`, `shift_right(k, P)`, `subpolynomial(start, stop, P)`, `add`, `subtract`, `scalar_multiply`, `multiply_brute`, `multiply_karatsuba`, `karatsuba_vec`, `divide_quotient`, `divide_remainder`.

### Printing

- zero terms are skipped, and coefficients equal to 1 are not written: `X^2+X`;
- for **ordered** coefficient types (`int`, `double`, `bigInt`, `rational`), negative coefficients are printed with a minus sign: `X^2-1`, `-X`, `-3X^2-2X-1`. Ordered types are detected at compile time with `if constexpr (requires { x < y; })`; for ℤ<sub>p</sub> or complex numbers a sign has no meaning, so it is not used;
- a coefficient that would read ambiguously next to `X` is put in parentheses: `(1/2)X-1/4` instead of `1/2X-1/4`.

### Multiplication: algorithm selection by concepts

```cpp
template <typename T> requires ring<T> && (!commutative_ring<T>)
polynomial<T> operator*(const polynomial<T>&, const polynomial<T>&);   // schoolbook

template <typename T> requires commutative_ring<T>
polynomial<T> operator*(const polynomial<T>&, const polynomial<T>&);   // Karatsuba from degree 32
```

The two constraints exclude each other, so the compiler always picks exactly one overload.

**Schoolbook multiplication** multiplies every coefficient with every other one: O(n · m).

**Karatsuba multiplication** (`karatsuba_vec`), on two coefficient vectors of the same length n:

1. below a single threshold of 32, the schoolbook method is used;
2. both vectors are split at h = n / 2 into a low part and a high part;
3. three recursive products: `Z0 = low · low`, `Z2 = high · high`, `Z1 = (low + high) · (low + high)`;
4. the middle term is `Z1 − Z0 − Z2`;
5. the result is `Z2 · X²ʰ + (Z1 − Z0 − Z2) · Xʰ + Z0`.

Three half-size products instead of four give roughly **O(n^1.58)** instead of O(n²). The recursion works directly on `std::vector<T>`, without building or normalizing polynomials at each level. If one of the factors has degree below the threshold, schoolbook multiplication is used directly, since it is already cheap.

Karatsuba is restricted to commutative rings because one of its base cases (`scalar_multiply(P2[0], P1)`) swaps the order of the factors.

### Division with remainder

`divide_qr` implements **long division**: at every step, the leading coefficient of the remainder is divided by the leading coefficient of the divisor, and the corresponding multiple of the divisor is subtracted. Cost: O(n · m).

- Division by the zero polynomial throws.
- After each step, the top coefficient is removed **without checking** that it is zero: it is zero mathematically, but with `double` a value like 1e-16 may remain from rounding.

### Derivative and antiderivative

- `derivative` only needs a ring: the coefficient of Xⁱ is multiplied by `T(i)`. In ℤ<sub>p</sub>, the derivative of Xᵖ is 0, which is correct in characteristic p.
- `antiderivative` needs a field: the coefficient of Xⁱ is divided by `T(i + 1)`. If `T(i + 1)` is zero (in ℤ<sub>p</sub>, when `i + 1` is a multiple of `p`) and there is a term to integrate, it throws.
- The function is named `antiderivative` rather than `integral` to avoid a name clash with the C++20 concept `std::integral`.

---

## `bigInt`

Arbitrary-precision signed integers, stored as a vector of decimal digits in **reverse order** (units first) plus a sign. Storing units first makes carries natural: they move towards higher indices, and a new leading digit is a simple `push_back`.

| Function / operator | Description |
| --- | --- |
| `bigInt()`, `bigInt(long long)` | zero; any `long long`, including the smallest one (implicit, so `a + 5` works) |
| `explicit bigInt(const std::string&)` | from text, e.g. `bigInt("-123")`; leading zeros are removed |
| `toString()`, `<<` | text output |
| `-a`, `abs(a)` | sign change, absolute value |
| `==`, `!=`, `<`, `<=`, `>`, `>=` | comparisons |
| `+`, `-`, `*` | schoolbook addition, subtraction (with borrow) and multiplication (products on position i + j, then a single carry pass) |
| `divmod(a, b)` | quotient and remainder of long division in one pass, as a `std::pair` |
| `/`, `%` | quotient truncated towards zero, remainder with the sign of the dividend (same convention as built-in C++ integers) |
| `+=`, `-=`, `*=`, `/=`, `%=` | compound assignment |
| `cmmdc(a, b)` | greatest common divisor (Euclid), always non-negative |
| `pow(a, n)` | binary exponentiation; throws for n < 0 |

Invariant: no leading zeros (zero is `{0}`), and zero is never negative.

---

## `rational`

Exact fractions with `bigInt` numerator and denominator. A **field**, so `polynomial<rational>` supports exact division.

| Function / operator | Description |
| --- | --- |
| `rational()`, `rational(n, d = 1)` | from `bigInt`s or `long long`s; `rational(6, 8)` is `3/4` |
| `numarator()`, `numitor()` | numerator and denominator |
| `toString()`, `<<` | `3/4`, or just `3` when the denominator is 1 |
| `toDouble()` | conversion to `double`, computing the first 18 significant digits with `bigInt`, so it works even when the numerator and denominator are far larger than a `double` can hold |
| `-a`, `abs(a)`, `inverse(a)` | negation, absolute value, inverse |
| `==`, `<`, … | comparisons; a/b < c/d is tested as a·d < c·b (valid because denominators are positive) |
| `+`, `-`, `*`, `/` | the school formulas, then reduction to lowest terms |
| `+=`, `-=`, `*=`, `/=` | compound assignment |
| `pow(a, n)` | any integer exponent, including negative ones: (2/3)⁻² = 9/4 |

Invariant: always in lowest terms, with a positive denominator; zero is `0/1`.

---

## Error handling

Runtime errors throw standard exceptions from `<stdexcept>`, so an uncaught error shows its message. The messages are in Romanian.

| Situation | Function | Exception |
| --- | --- | --- |
| division by zero | `bigInt` `/` `%`, `rational` `/` | `std::domain_error` |
| zero denominator | `rational` constructor | `std::domain_error` |
| negative exponent | `pow(bigInt, n)`, `matrix::pow_log` | `std::domain_error` |
| 0 to a negative power | `pow(rational, n)` | `std::domain_error` |
| inverse of 0 | `modular_element::inverse`, `/`, `/=`, `pow_log` | `std::domain_error` |
| negative exponent, composite modulus | `modular_element::pow_log` | `std::domain_error` |
| wrong dimensions in a brace list | `matrix` constructor | `std::invalid_argument` |
| negative index | `polynomial::operator[]`, `set_coef` | `std::out_of_range` |
| division by the zero polynomial | `/`, `%`, `divide_qr` on polynomials | `std::domain_error` |
| antiderivative in characteristic p | `antiderivative` | `std::domain_error` |

```cpp
try {
    Z7(0).inverse();
} catch (const std::domain_error& e) {
    std::cout << e.what();
}
```

---

## Compile-time errors by design

These lines are rejected by the compiler, which is the intended behaviour:

```cpp
polynomial<int> R = P / Q;                                  // int is not a field
modular_element<int, 7> x;                                  // the modulus type must be unsigned
modular_element<unsigned int, 1> y;                         // modulus below 2 (static_assert)
modular_element<unsigned int, 6>(1) / modular_element<unsigned int, 6>(1);  // 6 is not prime
modular_element<unsigned int, 7> c = 3;                     // explicit constructor
auto d = Z7(1) + modular_element<unsigned int, 11>(1);      // different types
polynomial<Z7> A = {1, 2};                                  // ints are not converted implicitly
polynomial<bigInt> B = P2 / Q2;                             // bigInt is not a field
```

---

## Complexity

n and m are polynomial degrees or numbers of digits; k is the matrix size.

| Operation | Complexity |
| --- | --- |
| polynomial addition, subtraction, scalar multiplication | O(n) |
| derivative, antiderivative, evaluation (Horner) | O(n) |
| schoolbook polynomial multiplication | O(n · m) |
| Karatsuba multiplication | about O(n^1.58) |
| polynomial division with remainder | O(n · m) |
| `modular_element::pow_log`, `inverse` | O(log exp), O(log mod) |
| `is_prime` (Miller–Rabin) | compile time only |
| matrix multiplication | O(k³) |
| `matrix::pow_log` | O(k³ · log exp) |
| `bigInt` addition, subtraction, comparison | O(n) |
| `bigInt` multiplication | O(n · m) |
| `bigInt` division | O(n · m), with up to 9 subtractions per digit |
| `rational` operations | dominated by the `cmmdc` reduction (Euclid with `bigInt` division) |

---

## Benchmark: Karatsuba threshold

Schoolbook vs. Karatsuba multiplication of two polynomials with n coefficients (µs per multiplication, `g++ -O2`):

| n    | `long long` schoolbook | `long long` Karatsuba | ℤ<sub>998244353</sub> schoolbook | ℤ<sub>998244353</sub> Karatsuba |
|------|-----------------------:|----------------------:|----------------------:|---------------------:|
| 64   | 2.2                    | 1.6                   | 4.3                   | 3.8                  |
| 256  | 28                     | 16                    | 64                    | 36                   |
| 1024 | 426                    | 169                   | 1011                  | 324                  |
| 2048 | 1646                   | 514                   | 3958                  | 1058                 |

Thresholds 16, 32, 64 and 128 were measured; 32 was the fastest for both coefficient types, so a single threshold of 32 is used everywhere. In the previous version (Karatsuba on `polynomial` objects, threshold 64), Karatsuba only became faster than schoolbook from about degree 256–512.

---

## Testing

`bigint_test.cpp` contains the test suite:

- unit tests for every type and operator, including edge cases (`-0`, `"007"`, the smallest `long long`, moduli next to 2⁶⁴);
- **randomized tests**: hundreds of random operations on `bigInt` and `rational` compared with built-in arithmetic, and the identities `a = b·q + r, |r| < |b|`, `(a + b) − b = a`;
- **property tests**: `A == (A / B) * B + A % B`, `derivative(antiderivative(A)) == A`, Karatsuba equal to schoolbook for many degree combinations around the threshold;
- **compile-time tests** of the concepts with `static_assert` (`field<rational>`, `!field<bigInt>`, `!field<modular_element<unsigned int, 6>>`, `ring<matrix<...>>`, …) and of `is_prime`.

```bash
g++ -std=c++20 -Wall -Wextra -Wpedantic -g -fsanitize=address,undefined bigint_test.cpp -o test
./test      # Toate testele au trecut
```

The build is warning-free with `-Wall -Wextra -Wpedantic` on GCC 13 and Clang 18, and clean under AddressSanitizer and UndefinedBehaviorSanitizer.

---

## Known limitations

- `int` and `long long` coefficients can overflow silently. For exact results, use `bigInt` or `rational`.
- With `double`, rounding can leave tiny coefficients (around 1e-16) instead of exact zeros, which affects the degree.
- The modulus of `modular_element` is fixed at compile time.
- Everything lives in the global namespace.
- 64-bit moduli rely on `unsigned __int128`, a GCC/Clang extension (not available on MSVC).
- `bigInt` stores one decimal digit per element, which keeps the code simple but makes it much slower than libraries such as GMP; division uses repeated subtraction.
- Multivariate polynomials print every variable as `X`, so `(X + Y)²` prints as `X^2+(2X)X+X^2`.
- `matrix::pow_log` does not support negative exponents (matrix inversion is not implemented yet).

---

## Roadmap

### Short term

- a dedicated `namespace`, with helpers in a `detail` namespace;
- more types in `is_commutative` (`unsigned`, `short`, `long`);
- a variable name per nesting level when printing multivariate polynomials;
- `bigInt` in base 10⁹ instead of base 10 (about 9× fewer digits, up to ~80× faster multiplication), with a benchmark before and after.

### Planned layout

```text
datatypes/                    number types and algebraic structures (this folder)
transforms/
├── fft.h                     Fast Fourier Transform on std::complex
└── ntt.h                     Number Theoretic Transform on modular_element (998244353 = 119 · 2²³ + 1)
series/
├── newton_inversion.h        inverse of a power series mod X^N in O(N log N)
├── formal_series.h           logarithm, exponential, real/complex powers
└── taylor_laurent.h          Taylor and Laurent expansions
roots/
├── durand_kerner.h           all complex roots at once (Durand–Kerner / Weierstrass)
└── cantor_zassenhaus.h       factorization and roots over Z_p
evaluation/
├── fast_interpolation.h      Lagrange interpolation in O(N log² N)
└── multipoint_eval.h         evaluation at M points in O(N log² N) with subproduct trees
```

The `series/` and `evaluation/` modules reach their target complexity only on top of fast multiplication, so `transforms/` comes first.

### Polynomial algebra

- polynomial GCD (Euclid's algorithm) and extended GCD (Bézout coefficients);
- composition P(Q(X));
- irreducibility tests, resultant and discriminant;
- Sturm sequences (number of real roots in an interval);
- parsing from text (`"3X^2 + 2X - 1"`) and LaTeX output.

### Fast algorithms

- NTT over ℤ<sub>p</sub> and FFT over complex numbers;
- Newton iteration for series inversion, then fast division;
- logarithm, exponential and square root of formal power series;
- Taylor shift: computing P(X + a);
- allocation-free Karatsuba;
- Montgomery / Barrett reduction for a modulus chosen at run time.

### New number types

- `complex<T>` over any ring: Gaussian integers ℤ[i], ℚ(i), and GF(p²) when p ≡ 3 (mod 4);
- finite fields GF(pⁿ) as polynomials modulo an irreducible polynomial;
- bit-packed polynomials over GF(2).

### Linear algebra

- determinant (Gaussian elimination over fields, Bareiss over rings), inverse, rank, linear systems;
- characteristic polynomial, connecting matrices and polynomials (with Cayley–Hamilton as a test);
- Berlekamp–Massey (shortest linear recurrence) and Kitamasa's method;
- rectangular and runtime-sized matrices.

### Applications

- **Signal processing:** convolution, FIR/IIR filters as ratios of polynomials in z⁻¹, Z-transform and frequency response, poles and zeros, Chebyshev polynomials, fixed-point arithmetic.
- **Coding theory and telecommunications:** CRC (polynomial division over GF(2)), Reed–Solomon over GF(2⁸), BCH and cyclic codes, LFSRs.
- **Hardware:** using the library as a reference model for FPGA implementations (polynomial multipliers, CRC, GF(2⁸) arithmetic).
- **A scientific calculator** built on `bigInt` and `rational`.

### Engineering

- CMake target, continuous integration, Doxygen documentation;
- modern C++: move semantics, `constexpr` everywhere possible, `std::span`, ranges, `std::expected`, C++20 modules.

---

## FAQ

**Why header-only?**
Template code must be visible wherever it is used, so headers are the natural form for a template library. The trade-off is longer compile times as the library grows.

**Why write `bigInt` and `matrix` instead of using GMP or Eigen?**
For a production project, GMP, Boost.Multiprecision or Eigen would be the right choice: they are much faster and extensively tested. These types were written to understand how the algorithms work from the inside (schoolbook arithmetic, long division, Karatsuba, Miller–Rabin), and to try a generic design driven by algebraic structures, where polynomials and matrices work over any ring and invalid operations are rejected by the compiler.

**Why are there no destructors or copy constructors?**
They are not needed. Memory is managed by `std::vector`, and the compiler-generated copy and move operations are correct (the "rule of zero").

**Why does `T(0)` appear in the concept?**
Algebraically, `T(0)` and `T(1)` are the identities for addition and multiplication. In code, they mean building an element from the integers 0 and 1. The concept only checks that they can be built; that they really are identities is a convention respected by the constructors.

**Why is `matrix` a `struct` and the others `class`?**
`modular_element`, `polynomial`, `bigInt` and `rational` have invariants to protect, so their data is private. Any n×n values form a valid matrix, so there is nothing to protect.

**Do the concepts cost anything at run time?**
No. They, and the primality test on the modulus, are checked entirely at compile time.

---

## Author

**Felix Florea**
