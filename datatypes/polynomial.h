//
// Created by felix on 10/9/26.
//

#pragma once

#include "concepts.h"
#include <ostream>  //optimizare mica dar buna totusi
#include <istream>  //pentru a inlocui iostream caci nu folosesc cout, cin, ci doar <<, >>
#include <vector>   //pentru polinoame care au in mod constant dimensiuni variabile
#include <initializer_list> //pentru usurinta de a lucra cu vectori, utila la polinoame mai tarziu
#include <stdexcept>    //exceptii standard in loc de const char*, ca mesajul sa apara cand eroarea nu e prinsa
#include <utility>      //std::pair, pentru cat si rest calculate impreuna
#include <sstream>      //pentru afisare: verific cum arata un coeficient inainte sa decid daca pun paranteze
#include <string>

inline constexpr int karatsuba_threshold = 32;     //sub acest grad, inmultirea brute e mai rapida; un singur prag, folosit peste tot (masurat: 32 e cel mai bun, atat pentru long long cat si pentru Zp)

template <typename T>
requires ring<T>
class polynomial {
private:
    std::vector<T> a;

    void normalize() {      //e privata, deoarece polinomul trebuie sa fie mereu curat, fiind mereu chemata functia de constructori
        while (a.size() > 1 && a.back() == T(0)) {      //ultimul coeficient nu e niciodată 0, cu excepția polinomului nul
            a.pop_back();
        }
    }       //daca nu ar fi privat, unele functii,(exemplul degree) ar da rezultate false

public:
    polynomial() {
        a.push_back(T(0));  //constructor implicit, mereu am polinomul nul
    }

    polynomial(std::initializer_list<T> list) {     //imi permite sa scriu mai usor polinomul ex: polynomial<int> p={1,2,3};
        for (auto x : list) {                     //!!! atentie, daca vreau elemente modulare voi scrie polynomial<Z7> p={Z7(1), Z7(2)}; datorita constructorului explicit la elemente modulare
            a.push_back(x);
        }
        if (a.empty()) {
            a.push_back(T(0));
        }
        normalize();
    }

    explicit polynomial(const std::vector<T>& vec) {    //constructor de conversie, converteste vectori in polinoame
        a = vec;                                        //explicit, nimic pe ascuns sau nedorit
        if (a.empty()) {
            a.push_back(T(0));
        }
        normalize();
    }

    explicit polynomial(const T& c) {       //polinomul constant c
        a.push_back(c);
        normalize();
    }

    template <std::integral I>
    explicit polynomial(I c) {      //polinomul constant dintr-un numar intreg; cu el, polynomial(0) si polynomial(1) exista, deci polinomul trece de conceptul ring
        a.push_back(T(c));
        normalize();
    }

    int degree() const {
        return (int)a.size() - 1;           //!!!a.size() returneaza numar fara semn, ma ajuta mai incolo la T() T point si la [] si la multe altele
    }

    T operator[](int i) const {
        if (i < 0)
            throw std::out_of_range("index negativ");
        if (i >= (int)a.size())
            return T(0);
        return a[i];
    }

    void set_coef(int i, T val) {
        if (i < 0)
            throw std::out_of_range("index negativ");
        if (i >= (int)a.size()) {
            if (val == T(0))
                return;
            a.resize(i + 1, T(0));
        }
        a[i] = val;
        normalize();
    }

    T operator()(T point) const {
        int deg = degree();
        T val = a[deg];
        for (int i = deg - 1; i >= 0; i--) {
            val = val * point + a[i];
        }
        return val;
    }

    const std::vector<T>& get_coefficients() const {
        return a;
    }

    polynomial& operator+=(const polynomial& P) {     //pe loc: adun direct in vectorul meu, fara sa construiesc un polinom nou
        if (P.a.size() > a.size())
            a.resize(P.a.size(), T(0));
        for (std::size_t i = 0; i < P.a.size(); i++)
            a[i] += P.a[i];
        normalize();
        return *this;
    }

    polynomial& operator-=(const polynomial& P) {
        if (P.a.size() > a.size())
            a.resize(P.a.size(), T(0));
        for (std::size_t i = 0; i < P.a.size(); i++)
            a[i] -= P.a[i];
        normalize();
        return *this;
    }
};

template <typename T>   //un polinom cu coeficienti dintr-un inel comutativ e tot comutativ; asa merg si polinoamele de polinoame (mai multe variabile)
requires ring<T>
inline constexpr bool is_commutative<polynomial<T>> = is_commutative<T>;

template <typename T>
requires ring<T>
int degree(const polynomial<T>& P) {
    return P.degree();
}

template <typename T>
requires ring<T>
polynomial<T> shift_left(int k, const polynomial<T>& P) {
    if (degree(P) == 0 && P[0] == T(0))
        return P;
    std::vector<T> vec;
    for (int i = 0; i < k; i++) {
        vec.push_back(T(0));
    }
    for (int i = 0; i <= degree(P); i++) {
        vec.push_back(P[i]);
    }
    return polynomial<T>(vec);
}

template <typename T>
requires ring<T>
polynomial<T> shift_right(int k, const polynomial<T>& P) {
    if (k > degree(P))
        return polynomial<T>();
    std::vector<T> vec;
    for (int i = k; i <= degree(P); i++) {
        vec.push_back(P[i]);
    }
    return polynomial<T>(vec);
}

template <typename T>
requires ring<T>
polynomial<T> subpolynomial(int start, int stop, const polynomial<T>& P) {
    std::vector<T> vec;
    for (int i = start; i <= stop; i++) {
        vec.push_back(P[i]);
    }
    return polynomial<T>(vec);
}

template <typename T>
requires ring<T>
polynomial<T> add(const polynomial<T>& P1, const polynomial<T>& P2) {
    polynomial<T> res = P1;
    res += P2;
    return res;
}

template <typename T>
requires ring<T>
polynomial<T> subtract(const polynomial<T>& P1, const polynomial<T>& P2) {
    polynomial<T> res = P1;
    res -= P2;
    return res;
}

template <typename T>
requires ring<T>
polynomial<T> scalar_multiply(T c, const polynomial<T>& P) {
    if (c == T(0))
        return polynomial<T>();
    int degp = degree(P);
    std::vector<T> vec(degp + 1, T(0));
    for (int i = 0; i <= degp; i++) {
        vec[i] = c * P[i];
    }
    return polynomial<T>(vec);
}

template <typename T>
requires ring<T>
polynomial<T> multiply_brute(const polynomial<T>& P1, const polynomial<T>& P2) {
    int deg1 = degree(P1), deg2 = degree(P2), degp = deg1 + deg2;
    const std::vector<T>& A = P1.get_coefficients();
    const std::vector<T>& B = P2.get_coefficients();
    std::vector<T> vec(degp + 1, T(0));
    for (int i = 0; i <= deg1; i++) {
        for (int j = 0; j <= deg2; j++) {
            vec[i + j] += A[i] * B[j];
        }
    }
    return polynomial<T>(vec);
}

template <typename T>   //Karatsuba pe vectori simpli de aceeasi lungime n; rezultatul are 2n - 1 coeficienti
requires commutative_ring<T>
std::vector<T> karatsuba_vec(const std::vector<T>& A, const std::vector<T>& B) {
    int n = (int)A.size();
    std::vector<T> res(2 * n - 1, T(0));
    if (n <= karatsuba_threshold) {     //cazul de baza: inmultire brute, fara alocari in plus
        for (int i = 0; i < n; i++)
            for (int j = 0; j < n; j++)
                res[i + j] += A[i] * B[j];
        return res;
    }

    int h = n / 2;          //partea de jos are h coeficienti, partea de sus n - h (n - h >= h)
    std::vector<T> A0(A.begin(), A.begin() + h), A1(A.begin() + h, A.end());
    std::vector<T> B0(B.begin(), B.begin() + h), B1(B.begin() + h, B.end());

    std::vector<T> SA = A1, SB = B1;    //(A0 + A1) si (B0 + B1), de lungime k
    for (int i = 0; i < h; i++) {
        SA[i] += A0[i];
        SB[i] += B0[i];
    }

    std::vector<T> Z0 = karatsuba_vec(A0, B0);    //A0 * B0, lungime 2h - 1
    std::vector<T> Z2 = karatsuba_vec(A1, B1);    //A1 * B1, lungime 2k - 1
    std::vector<T> Z1 = karatsuba_vec(SA, SB);    //(A0 + A1)(B0 + B1), lungime 2k - 1

    for (int i = 0; i < (int)Z0.size(); i++) {
        res[i] += Z0[i];
        Z1[i] -= Z0[i];
    }
    for (int i = 0; i < (int)Z2.size(); i++) {
        res[i + 2 * h] += Z2[i];
        Z1[i] -= Z2[i];
    }
    for (int i = 0; i < (int)Z1.size(); i++)        //Z1 e acum termenul din mijloc: A0*B1 + A1*B0
        res[i + h] += Z1[i];
    return res;
}

template <typename T>
requires commutative_ring<T>
polynomial<T> multiply_karatsuba(const polynomial<T>& P1, const polynomial<T>& P2) {
    int deg1 = degree(P1);
    int deg2 = degree(P2);
    if (deg1 == 0)
        return scalar_multiply(P1[0], P2);
    if (deg2 == 0)
        return scalar_multiply(P2[0], P1);
    if (deg1 < karatsuba_threshold || deg2 < karatsuba_threshold)   //daca unul e mic, brute e deja ieftin (n * m operatii)
        return multiply_brute(P1, P2);

    int n = (deg1 > deg2 ? deg1 : deg2) + 1;
    std::vector<T> A = P1.get_coefficients(), B = P2.get_coefficients();
    A.resize(n, T(0));      //le aduc la aceeasi lungime
    B.resize(n, T(0));
    std::vector<T> res = karatsuba_vec(A, B);
    res.resize(deg1 + deg2 + 1);
    return polynomial<T>(res);
}

template <typename T>   //catul si restul calculate impreuna, intr-o singura trecere
requires field<T>
std::pair<polynomial<T>, polynomial<T>> divide_qr(const polynomial<T>& P1, const polynomial<T>& P2) {
    if (degree(P2) == 0 && P2[0] == T(0)) {
        throw std::domain_error("impartire la polinomul nul");
    }
    std::vector<T> r_vec = P1.get_coefficients();
    int deg2 = degree(P2);
    if ((int)r_vec.size() - 1 < deg2) {
        return {polynomial<T>(), P1};
    }
    int deg_q = (int)r_vec.size() - 1 - deg2;
    std::vector<T> q_vec(deg_q + 1, T(0));

    while ((int)r_vec.size() - 1 >= deg2 && !(r_vec.size() == 1 && r_vec[0] == T(0))) {
        int curr_deg_r = (int)r_vec.size() - 1;
        T factor = r_vec[curr_deg_r] / P2[deg2];
        int pow = curr_deg_r - deg2;
        q_vec[pow] = factor;

        for (int i = 0; i <= deg2; i++) {
            r_vec[pow + i] -= factor * P2[i];
        }
        r_vec.pop_back();   //coeficientul de sus e 0 matematic; il scot fara sa verific, caci la double poate ramane ceva de genul 1e-16 din rotunjiri
        while (r_vec.size() > 1 && r_vec.back() == T(0)) {
            r_vec.pop_back();
        }
    }
    return {polynomial<T>(q_vec), polynomial<T>(r_vec)};
}

template <typename T>
requires field<T>
polynomial<T> divide_quotient(const polynomial<T>& P1, const polynomial<T>& P2) {
    return divide_qr(P1, P2).first;
}

template <typename T>
requires field<T>
polynomial<T> divide_remainder(const polynomial<T>& P1, const polynomial<T>& P2) {
    return divide_qr(P1, P2).second;
}

template <typename T>
requires ring<T>
polynomial<T> operator-(const polynomial<T>& P) {      //minusul unar, cerut de conceptul ring
    std::vector<T> vec = P.get_coefficients();
    for (auto& x : vec)
        x = -x;
    return polynomial<T>(vec);
}

template <typename T>
requires ring<T>
polynomial<T> operator+(const polynomial<T>& P1, const polynomial<T>& P2) {
    return add(P1, P2);
}

template <typename T>
requires ring<T>
polynomial<T> operator-(const polynomial<T>& P1, const polynomial<T>& P2) {
    return subtract(P1, P2);
}

template <typename T>
requires ring<T>
polynomial<T> operator*(T c, const polynomial<T>& P) {
    return scalar_multiply(c, P);
}

template <typename T>
requires ring<T>
polynomial<T> operator*(const polynomial<T>& P, T c) {
    return multiply_brute(P, polynomial<T>{c});
}

template <typename T>
requires ring<T> && (!commutative_ring<T>)          //inel necomutativ (de exemplu coeficienti matrice): ordinea factorilor se pastreaza
polynomial<T> operator*(const polynomial<T>& P1, const polynomial<T>& P2) {
    return multiply_brute(P1, P2);
}

template <typename T>
requires commutative_ring<T>
polynomial<T> operator*(const polynomial<T>& P1, const polynomial<T>& P2) {
    return multiply_karatsuba(P1, P2);
}

template <typename T>
requires field<T>
polynomial<T> operator/(const polynomial<T>& P1, const polynomial<T>& P2) {
    return divide_quotient(P1, P2);
}

template <typename T>
requires field<T>
polynomial<T> operator%(const polynomial<T>& P1, const polynomial<T>& P2) {
    return divide_remainder(P1, P2);
}

template <typename T>
requires ring<T>
polynomial<T>& operator*=(polynomial<T>& P1, const polynomial<T>& P2) {
    P1 = P1 * P2;
    return P1;
}

template <typename T>
requires field<T>
polynomial<T>& operator/=(polynomial<T>& P1, const polynomial<T>& P2) {
    P1 = P1 / P2;
    return P1;
}

template <typename T>
requires field<T>
polynomial<T>& operator%=(polynomial<T>& P1, const polynomial<T>& P2) {
    P1 = P1 % P2;
    return P1;
}

template <typename T>
requires ring<T>
bool operator==(const polynomial<T>& P1, const polynomial<T>& P2) {
    return P1.get_coefficients() == P2.get_coefficients();
}

template <typename T>
requires ring<T>
polynomial<T> derivative(const polynomial<T>& P) {
    int degp = degree(P);
    std::vector<T> vec(degp, T(0));
    for (int i = 1; i <= degp; i++) {
        vec[i - 1] = P[i] * T(i);
    }
    return polynomial<T>(vec);
}

template <typename T>
requires field<T>
polynomial<T> antiderivative(const polynomial<T>& P) {     //integral face parte din namespace ul std, asa ca am modificat din integral in antiderivative
    int degp = degree(P);
    std::vector<T> vec(degp + 2, T(0));
    for (int i = 0; i <= degp; i++) {
        if (P[i] == T(0))
            continue;
        if (T(i + 1) == T(0))
            throw std::domain_error("primitiva nu exista in aceasta caracteristica");      //eroare pentru corpuri cu caracteristica p, nu ai cum sa integrezi
        vec[i + 1] = P[i] / T(i + 1);
    }
    return polynomial<T>(vec);
}

template <typename T>
std::string coefficient_text(const T& c, bool langa_X) {     //coeficientul ca text, intre paranteze daca altfel s-ar citi gresit (ex: 1/2X ar parea 1/(2X))
    std::ostringstream ss;
    ss << c;
    std::string s = ss.str();
    bool deja_in_paranteze = !s.empty() && s.front() == '(' && s.back() == ')';
    bool nevoie;
    if (langa_X)
        nevoie = s.find_first_not_of("0123456789.") != std::string::npos;    //langa X raman fara paranteze doar numerele simple (ex: 3, 2.5)
    else
        nevoie = s.find_first_of("+- \n") != std::string::npos;             //termenul liber are nevoie de paranteze doar daca are + sau - in el
    if (!deja_in_paranteze && nevoie)
        return "(" + s + ")";
    return s;
}

template <typename T>
requires ring<T>
std::ostream& operator<<(std::ostream& out, const polynomial<T>& P) {
    int deg_p = degree(P);
    bool first = true;
    for (int i = deg_p; i >= 0; i--) {
        T coef = P[i];
        if (coef == T(0))
            continue;

        bool negativ = false;
        if constexpr (requires(const T& x, const T& y) { { x < y } -> std::convertible_to<bool>; }) {   //doar pentru tipurile ordonate are sens semnul minus (nu si pentru Zp sau complexe)
            if (coef < T(0)) {
                negativ = true;
                coef = -coef;
            }
        }

        if (first)
            out << (negativ ? "-" : "");
        else
            out << (negativ ? "-" : "+");
        first = false;

        if (i == 0) {
            out << coefficient_text(coef, false);
        } else {
            if (!(coef == T(1)))
                out << coefficient_text(coef, true);
            out << "X";
            if (i > 1)
                out << "^" << i;
        }
    }
    if (first) {
        out << T(0);
    }
    return out;
}

template <typename T>   //citeste gradul, apoi cei grad+1 coeficienti in ordine crescatoare (de la X^0 la X^grad)
requires ring<T>
std::istream& operator>>(std::istream& in, polynomial<T>& P) {
    int deg;
    if (!(in >> deg) || deg < 0) {
        in.setstate(std::ios::failbit);
        return in;
    }
    std::vector<T> vec;
    for (int i = 0; i <= deg; i++) {
        T coef;
        if (!(in >> coef))
            return in;
        vec.push_back(coef);
    }
    P = polynomial<T>(vec);
    return in;
}
