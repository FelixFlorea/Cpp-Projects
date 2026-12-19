#pragma once

#include "concepts.h"
#include <ostream>
#include <istream>
#include <initializer_list>
#include <stdexcept>

template <typename T, unsigned int n>        //doar matrice patratice momentan, n>=1
requires ring<T>        //elementele din matrice trebuie sa fie dintr un inel pentru a putea efectua operatii
struct matrix {
    T m[n][n];

    matrix() {          //constructor implicit
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                m[i][j] = T(0);
    }

    explicit matrix(long long c) {      //matricea scalara c*I; cu ea, matrix(0) e matricea nula si matrix(1) e identitatea, deci matrix trece de conceptul ring
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                m[i][j] = (i == j) ? T(c) : T(0);
    }

    matrix(std::initializer_list<std::initializer_list<T>> rows) {     //imi permite sa scriu matrix<int, 2> M = {{0, 1}, {1, 0}};
        if (rows.size() != n)
            throw std::invalid_argument("numar gresit de linii");
        unsigned int i = 0;
        for (const auto& row : rows) {
            if (row.size() != n)
                throw std::invalid_argument("numar gresit de coloane");
            unsigned int j = 0;
            for (const auto& x : row)
                m[i][j++] = x;
            i++;
        }
    }
    static matrix identity() {
        matrix I;
        for (unsigned int i = 0; i < n; i++)
            I.m[i][i] = T(1);
        return I;
    }

    matrix operator-() const {
        matrix result;
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                result.m[i][j] = -m[i][j];
        return result;
    }

    friend matrix operator+(const matrix& m1, const matrix& m2) {
        matrix result;
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                result.m[i][j] = m1.m[i][j] + m2.m[i][j];
        return result;
    }

    friend matrix operator-(const matrix& m1, const matrix& m2) {
        matrix result;
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                result.m[i][j] = m1.m[i][j] - m2.m[i][j];
        return result;
    }

    friend matrix operator*(const matrix& m1, const matrix& m2) {
        matrix result;
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int k = 0; k < n; k++)
                for (unsigned int j = 0; j < n; j++)
                    result.m[i][j] = result.m[i][j] + m1.m[i][k] * m2.m[k][j];
        return result;
    }

    friend matrix& operator+=(matrix& m1, const matrix& m2) {
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                m1.m[i][j] = m1.m[i][j] + m2.m[i][j];
        return m1;
    }

    friend matrix& operator-=(matrix& m1, const matrix& m2) {
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                m1.m[i][j] = m1.m[i][j] - m2.m[i][j];
        return m1;
    }

    friend matrix& operator*=(matrix& m1, const matrix& m2) {
        m1 = m1 * m2;      
        return m1;
    }

    friend bool operator==(const matrix& m1, const matrix& m2) {
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                if (m1.m[i][j] != m2.m[i][j])
                    return false;
        return true;
    }

    friend matrix transpose(const matrix& mat) {
        matrix result;
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                result.m[i][j] = mat.m[j][i];
        return result;
    }

    friend T trace(const matrix& mat) {
        T result = T(0);
        for (unsigned int i = 0; i < n; i++)
            result = result + mat.m[i][i];
        return result;
    }

    static matrix pow_log(matrix base, long long exp) {
        if (exp < 0)
            throw std::domain_error("exponent negativ: inversa matricei nu e implementata");
        matrix result = matrix::identity();
        while (exp > 0) {
            if (exp & 1)
                result = result * base;
            base = base * base;
            exp >>= 1;
        }
        return result;
    }

    friend std::ostream& operator<<(std::ostream& out, const matrix& mat) {
        for (unsigned int i = 0; i < n; i++) {
            out << "[ ";
            for (unsigned int j = 0; j < n; j++) {
                out << mat.m[i][j];
                if (j < n - 1) out << " ";
            }
            out << " ]\n";
        }
        return out;
    }

    friend std::istream& operator>>(std::istream& in, matrix& mat) {    //citeste cele n*n elemente linie cu linie, fara paranteze
        matrix res;
        for (unsigned int i = 0; i < n; i++)
            for (unsigned int j = 0; j < n; j++)
                if (!(in >> res.m[i][j]))
                    return in;
        mat = res;
        return in;
    }
};
