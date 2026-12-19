#pragma once
#include "bigint.h"

class rational
{
private:
    bigInt num, den;

    void normalise()
    {
        if (den == bigInt(0))
            throw std::domain_error("numitor zero");
        if (den < bigInt(0))
        {
            num = -num;
            den = -den;
        }
        bigInt x = cmmdc(num, den);
        num /= x;
        den /= x;
    }

public:
    rational()
    {
        num = bigInt(0);
        den = bigInt(1);
    }

    rational(const bigInt &n, const bigInt &d = bigInt(1))
    {
        num = n;
        den = d;
        normalise();
    }

    rational(long long n, long long d = 1)
    {
        num = n;
        den = d;
        normalise();
    }

    bigInt numarator() const
    {
        return num;
    }

    bigInt numitor() const
    {
        return den;
    }

    std::string toString() const
    {
        if (den == bigInt(1))
            return num.toString();
        return num.toString() + "/" + den.toString();
    }

    double toDouble() const
    {
        if (num == bigInt(0))
            return 0.0;
        int cifreNum = abs(num).toString().size();
        int cifreDen = den.toString().size();
        int k = 18 + cifreDen - cifreNum;
        bigInt q;
        if (k >= 0)
            q = num * pow(bigInt(10), k) / den;
        else
            q = num / (den * pow(bigInt(10), -k));
        return std::stod(q.toString() + "e" + std::to_string(-k));
    }

    friend std::ostream &operator<<(std::ostream &out, const rational &a)
    {
        out << a.toString();
        return out;
    }

    friend rational operator-(const rational &a)
    {
        return rational(-a.num, a.den);
    }

    friend rational abs(const rational &a)
    {
        return rational(abs(a.num), a.den);
    }

    friend bool operator==(const rational &a, const rational &b)
    {
        return a.num == b.num and a.den == b.den;
    }

    friend bool operator!=(const rational &a, const rational &b)
    {
        return !(a == b);
    }

    friend bool operator<(const rational &a, const rational &b)
    {
        return a.num * b.den < b.num * a.den;
    }

    friend bool operator<=(const rational &a, const rational &b)
    {
        return !(b < a);
    }

    friend bool operator>(const rational &a, const rational &b)
    {
        return b < a;
    }

    friend bool operator>=(const rational &a, const rational &b)
    {
        return !(a < b);
    }

    friend rational operator+(const rational &a, const rational &b)
    {
        return rational(a.num * b.den + b.num * a.den, a.den * b.den);
    }

    friend rational operator-(const rational &a, const rational &b)
    {
        return rational(a.num * b.den - b.num * a.den, a.den * b.den);
    }

    friend rational operator*(const rational &a, const rational &b)
    {
        return rational(a.num * b.num, a.den * b.den);
    }

    friend rational operator/(const rational &a, const rational &b)
    {
        if (b.num == bigInt(0))
            throw std::domain_error("impartire la zero");
        return rational(a.num * b.den, a.den * b.num);
    }

    rational &operator+=(const rational &b)
    {
        *this = *this + b;
        return *this;
    }

    rational &operator-=(const rational &b)
    {
        *this = *this - b;
        return *this;
    }

    rational &operator*=(const rational &b)
    {
        *this = *this * b;
        return *this;
    }

    rational &operator/=(const rational &b)
    {
        *this = *this / b;
        return *this;
    }

    friend rational pow(const rational &a, long long n)
    {
        if (n < 0)
        {
            if (a.num == bigInt(0))
                throw std::domain_error("zero la putere negativa");
            return rational(pow(a.den, -n), pow(a.num, -n));
        }
        return rational(pow(a.num, n), pow(a.den, n));
    }

    friend rational inverse(const rational &a)
    {
        return rational(1) / a;
    }
};

template <> inline constexpr bool is_commutative<rational> = true;
