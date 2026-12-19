#pragma once

#include "concepts.h"
#include <ostream>
#include <istream>
#include <stdexcept>
#include <type_traits>

__extension__ typedef unsigned __int128 uint128;   //intreg de 128 de biti (extensie GCC/Clang), pentru produsul a doua numere de 64 de biti

constexpr unsigned long long mulmod_u64(unsigned long long a, unsigned long long b, unsigned long long m) {
    return static_cast<unsigned long long>(static_cast<uint128>(a) * b % m);
}

constexpr unsigned long long powmod_u64(unsigned long long b, unsigned long long e, unsigned long long m) {
    unsigned long long r = 1 % m;
    b %= m;
    while (e > 0) {
        if (e & 1)
            r = mulmod_u64(r, b, m);
        b = mulmod_u64(b, b, m);
        e >>= 1;
    }
    return r;
}

constexpr bool is_prime(unsigned long long n) {     //Miller-Rabin determinist: cu aceste 12 baze e exact pentru orice n < 2^64
    if (n < 2)
        return false;
    for (unsigned long long p : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        if (n % p == 0)
            return n == p;
    }
    unsigned long long d = n - 1;       //n - 1 = d * 2^s, cu d impar
    int s = 0;
    while (d % 2 == 0) {
        d /= 2;
        s++;
    }
    for (unsigned long long a : {2ULL, 3ULL, 5ULL, 7ULL, 11ULL, 13ULL, 17ULL, 19ULL, 23ULL, 29ULL, 31ULL, 37ULL}) {
        unsigned long long x = powmod_u64(a, d, n);
        if (x == 1 || x == n - 1)
            continue;
        bool compus = true;
        for (int r = 1; r < s; r++) {
            x = mulmod_u64(x, x, n);
            if (x == n - 1) {
                compus = false;
                break;
            }
        }
        if (compus)
            return false;
    }
    return true;
}

template <typename T, T mod>
requires modulus_type<T>        //modulul poate fi doar intreg fara semn (vezi conceptul modulus_type)
class modular_element {         //orice modul >= 2 da un inel comutativ; daca modulul e prim, avem si corp
    static_assert(mod >= 2, "modulul trebuie sa fie cel putin 2");

private:
    T v;
    struct direct_tag {};
    using wide = std::conditional_t<(sizeof(T) <= 4), unsigned long long, uint128>;   //tip destul de mare cat sa incapa produsul a doua valori

    modular_element(T val, direct_tag) {  // retin valoarea fara sa mai calculez %, foarte util!!!!
        v = val;
    }

    static T add(T a, T b) {        //a + b mod, fara sa depasesc tipul T, chiar si pentru moduli aproape de 2^64
        if (a >= mod - b)
            return static_cast<T>(a - (mod - b));
        return static_cast<T>(a + b);
    }

    static T sub(T a, T b) {
        if (a >= b)
            return static_cast<T>(a - b);
        return static_cast<T>(a + (mod - b));
    }

    static T mul(T a, T b) {
        return static_cast<T>(static_cast<wide>(a) * b % mod);
    }

    static modular_element pow_u(modular_element base, unsigned long long exp) {   //exponent fara semn, ca sa incapa si mod - 2 pentru moduli mari
        modular_element res(1);
        while (exp > 0) {
            if (exp & 1)
                res = res * base;
            base = base * base;
            exp >>= 1;
        }
        return res;
    }

public:
    modular_element() {     //constructor implicit, intializeaza cu 0 elementul modular
        v = 0;
    }

    explicit modular_element(long long x) {      //constructor de conversie, lent dar sigur, obligatoriu explicit, ca sa nu faca conversii pe ascuns
        unsigned long long m = mod;
        unsigned long long ax = (x < 0) ? 0ULL - static_cast<unsigned long long>(x) : static_cast<unsigned long long>(x);   //valoarea absoluta, fara depasire nici pentru cel mai mic long long
        unsigned long long r = ax % m;
        if (x < 0 && r != 0)
            r = m - r;
        v = static_cast<T>(r);
    }

    T val() const {   //metoda publica read-only care nu modifica v
        return v;
    }

    modular_element operator-() const {
        if (v == 0)
            return modular_element(0, direct_tag{});    //nu mai fac operatia % ci direct iau elementul modular care stiu ca se afla in Zp
        return modular_element(static_cast<T>(mod - v), direct_tag{});
    }

    friend modular_element operator+(const modular_element& x, const modular_element& y) {
        return modular_element(add(x.v, y.v), direct_tag{});
    }

    friend modular_element operator-(const modular_element& x, const modular_element& y) {
        return modular_element(sub(x.v, y.v), direct_tag{});
    }

    friend modular_element operator*(const modular_element& x, const modular_element& y) {
        return modular_element(mul(x.v, y.v), direct_tag{});
    }

    static modular_element pow_log(modular_element base, long long exp) {
        if (exp < 0) {
            if constexpr (is_prime(mod))
                return pow_u(base.inverse(), 0ULL - static_cast<unsigned long long>(exp));     //daca am exponent negativ, pentru inversul inversului
            else
                throw std::domain_error("exponent negativ: modulul nu e prim, inversul nu exista mereu");
        }
        return pow_u(base, static_cast<unsigned long long>(exp));
    }

    modular_element inverse() const requires (is_prime(mod)) {    //exista doar daca modulul e prim
        if (v == 0)
            throw std::domain_error("0 nu are invers");
        return pow_u(*this, static_cast<unsigned long long>(mod) - 2);   //mica teorema a lui Fermat: a^(p-2) = a^(-1)
    }

    friend modular_element operator/(const modular_element& x, const modular_element& y) requires (is_prime(mod)) {
        return x * y.inverse();
    }

    friend modular_element& operator+=(modular_element& x, const modular_element& y) {
        x.v = add(x.v, y.v);
        return x;
    }

    friend modular_element& operator-=(modular_element& x, const modular_element& y) {
        x.v = sub(x.v, y.v);
        return x;
    }

    friend modular_element& operator*=(modular_element& x, const modular_element& y) {
        x.v = mul(x.v, y.v);
        return x;
    }

    friend modular_element& operator/=(modular_element& x, const modular_element& y) requires (is_prime(mod)) {
        x = x / y;
        return x;
    }

    friend bool operator==(const modular_element& x, const modular_element& y) {
        return x.v == y.v;
    }

    friend std::ostream& operator<<(std::ostream& out, const modular_element& p) {
        out << p.v;
        return out;
    }

    friend std::istream& operator>>(std::istream& in, modular_element& p) {
        long long x;
        if (!(in >> x)) return in;
        p = modular_element(x);
        return in;
    }
};

template <typename T, T mod>
inline constexpr bool is_commutative<modular_element<T, mod>> = true;  //trec elementele modulare pe lista tipurilor comutative

template <typename T, T mod>
requires (is_prime(mod))
modular_element<T, mod> inverse(const modular_element<T, mod>& a) {       //inversul ca functie separata, cerut de conceptul field; exista doar pentru moduli primi
    return a.inverse();
}
