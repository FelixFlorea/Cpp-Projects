#pragma once // sa apara definit odata
#include "concepts.h"
#include <algorithm>
#include <ostream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

class bigInt
{
private:
    std::vector<short int> cifre;
    bool negative = false;

    void normalise()
    {
        if (cifre.empty())
        {
            cifre.push_back(0);
        }
        while (cifre.size() > 1 and cifre.back() == 0)
        {
            cifre.pop_back();
        }
        if (cifre.size() == 1 and cifre[0] == 0)
        {
            negative = false;
        }
    }

public:
    bigInt()
    {
        cifre.push_back(0);
    }

    bigInt(long long x)
    {
        if (x < 0)
        {
            negative = true;
            while (x)
            {
                cifre.push_back(-(x % 10));
                x /= 10;
            }
        }
        else
        {
            while (x)
            {
                cifre.push_back(x % 10);
                x /= 10;
            }
        }
        normalise();
    }

    explicit bigInt(const std::string &s)
    {
        if (s[0] == '-')
        {
            negative = true;
        }
        int i = s.size() - 1;
        if (negative == true)
        {
            while (i > 0)
            {
                cifre.push_back(s[i] - '0');
                i--;
            }
        }
        else
        {
            while (i >= 0)
            {
                cifre.push_back(s[i] - '0');
                i--;
            }
        }
        normalise();
    }

    std::string toString() const
    {
        std::string s;
        if (negative == true)
        {
            s.push_back('-');
        }
        int n = cifre.size() - 1;
        for (int i = n; i >= 0; i--)
            s.push_back(cifre[i] + '0');
        return s;
    }

    friend std::ostream &operator<<(std::ostream &out, const bigInt &a)
    {
        out << a.toString();
        return out;
    }

    friend bigInt abs(const bigInt &a)
    {
        bigInt b = a;
        b.negative = false;
        b.normalise();
        return b;
    }

    friend bigInt operator-(const bigInt &a)
    {
        bigInt b = a;
        b.negative = !(a.negative);
        b.normalise();
        return b;
    }

    friend bool operator==(const bigInt &a, const bigInt &b)
    {
        if (a.negative != b.negative or a.cifre.size() != b.cifre.size())
            return false;
        else
        {
            int n = a.cifre.size() - 1;
            while (n >= 0)
            {
                if (a.cifre[n] != b.cifre[n])
                    return false;
                n--;
            }
        }
        return true;
    }

    friend bool operator!=(const bigInt &a, const bigInt &b)
    {
        return !(a == b);
    }

    friend bool operator<(const bigInt &a, const bigInt &b)
    {
        if (a.negative != b.negative)
            return a.negative;
        else
        {
            bool ok = a.negative;
            int marimea = a.cifre.size() - 1, marimeb = b.cifre.size() - 1;
            if (ok == 1)   // daca sunt negative ambele
            {
                if (marimea != marimeb)
                {
                    return marimea > marimeb;
                }
                while (marimea >= 0 and a.cifre[marimea] == b.cifre[marimea])
                {
                    marimea--;
                }
                if (marimea >= 0)
                    return a.cifre[marimea] > b.cifre[marimea];
            }
            else     // daca sunt ambele pozitive
            {
                if (marimea != marimeb)
                {
                    return marimea < marimeb;
                }
                while (marimea >= 0 and a.cifre[marimea] == b.cifre[marimea])
                {
                    marimea--;
                }
                if (marimea >= 0)
                    return a.cifre[marimea] < b.cifre[marimea];
            }
        }
        return false;
    }

    friend bool operator<=(const bigInt &a, const bigInt &b)
    {
        return (a < b) or (a == b);
    }

    friend bool operator>(const bigInt &a, const bigInt &b)
    {
        return !(a < b) and (a != b);
    }

    friend bool operator>=(const bigInt &a, const bigInt &b)
    {
        return !(a < b);
    }

    friend bigInt operator+(const bigInt &a, const bigInt &b)
    {
        bigInt res;
        res.cifre.clear();
        if (a.negative == b.negative)
        {
            int n = std::max(a.cifre.size(), b.cifre.size());
            short int transport = 0;
            for (int i = 0; i < n; i++)
            {
                short int cifraA = (i < (int)a.cifre.size()) ? a.cifre[i] : 0;
                short int cifraB = (i < (int)b.cifre.size()) ? b.cifre[i] : 0;
                short int suma = cifraA + cifraB + transport;
                transport = suma / 10;
                res.cifre.push_back(suma % 10);
            }
            if (transport > 0)
                res.cifre.push_back(transport);
            res.negative = a.negative;
        }
        else
        {
            bool aMaiMare;
            if (a.cifre.size() != b.cifre.size())
                aMaiMare = a.cifre.size() > b.cifre.size();
            else
            {
                int i = a.cifre.size() - 1;
                while (i >= 0 and a.cifre[i] == b.cifre[i])
                    i--;
                aMaiMare = (i < 0) or (a.cifre[i] > b.cifre[i]);
            }
            const bigInt &mare = aMaiMare ? a : b;
            const bigInt &mic = aMaiMare ? b : a;

            int n = mare.cifre.size();
            short int imprumut = 0;
            for (int i = 0; i < n; i++)
            {
                short int cifraMic = (i < (int)mic.cifre.size()) ? mic.cifre[i] : 0;
                short int dif = mare.cifre[i] - cifraMic - imprumut;
                if (dif < 0)
                {
                    dif += 10;
                    imprumut = 1;
                }
                else
                    imprumut = 0;
                res.cifre.push_back(dif);
            }
            res.negative = mare.negative;
        }
        res.normalise();
        return res;
    }

    friend bigInt operator-(const bigInt &a, const bigInt &b)
    {
        return a + (-b);
    }

    friend bigInt operator*(const bigInt &a, const bigInt &b)
    {
        int n = a.cifre.size(), m = b.cifre.size();
        bigInt rez;
        std::vector<long long> res(n + m, 0);
        for (int i = 0; i < n; i++)
        {
            for (int j = 0; j < m; j++)
            {
                res[i + j] += a.cifre[i] * b.cifre[j];
            }
        }
        long long transport = 0, dim = n + m;
        for (int i = 0; i < dim; i++)
        {
            res[i] = res[i] + transport;
            transport = res[i] / 10;
            res[i] %= 10;
        }
        rez.negative = (a.negative ^ b.negative);
        rez.cifre.assign(res.begin(), res.end());
        rez.normalise();
        return rez;
    }

    friend std::pair<bigInt, bigInt> divmod(const bigInt &a, const bigInt &b)
    {
        if (b == bigInt(0))
            throw std::domain_error("impartire la zero");

        bigInt B = abs(b);

        bigInt cat, rest;
        cat.cifre.clear();

        for (int i = a.cifre.size() - 1; i >= 0; i--)
        {
            rest = rest * bigInt(10) + bigInt(a.cifre[i]);
            short int q = 0;
            while (rest >= B)
            {
                rest = rest - B;
                q++;
            }
            cat.cifre.push_back(q);
        }

        std::reverse(cat.cifre.begin(), cat.cifre.end());

        cat.negative = (a.negative != b.negative);
        rest.negative = a.negative;
        cat.normalise();
        rest.normalise();
        return {cat, rest};
    }

    friend bigInt operator/(const bigInt &a, const bigInt &b)
    {
        return divmod(a, b).first;
    }

    friend bigInt operator%(const bigInt &a, const bigInt &b)
    {
        return divmod(a, b).second;
    }

    bigInt &operator+=(const bigInt &b)
    {
        *this = *this + b;
        return *this;
    }

    bigInt &operator-=(const bigInt &b)
    {
        *this = *this - b;
        return *this;
    }

    bigInt &operator*=(const bigInt &b)
    {
        *this = *this * b;
        return *this;
    }

    bigInt &operator/=(const bigInt &b)
    {
        *this = *this / b;
        return *this;
    }

    bigInt &operator%=(const bigInt &b)
    {
        *this = *this % b;
        return *this;
    }

    friend bigInt cmmdc(const bigInt &a, const bigInt &b)
    {
        if (b == bigInt(0))
            return abs(a);
        else
            return cmmdc(b, a % b);
    }

    friend bigInt pow(bigInt a, long long n)
    {
        if (n < 0)
            throw std::domain_error("putere negativa");
        bigInt rez(1);
        while (n > 0)
        {
            if (n % 2 == 1)
                rez *= a;
            a *= a;
            n /= 2;
        }
        return rez;
    }
};

template <> inline constexpr bool is_commutative<bigInt> = true;
