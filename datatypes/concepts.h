#pragma once

#include <concepts> //pentru definirea conceptelor algebrice riguroase si pentru a restrictiona template-urile din a face operatii absurde
#include <complex>  //numerele complexe din STL, inregistrate mai jos ca si corp (necesare pentru FFT)

template <typename T>
inline constexpr bool is_commutative = false;  //implicit, niciun tip nu e considerat comutativ, daca nu specific eu altfel

//lista tipurilor de baza pe care le declar comutative (eticheta nu mai sta in interiorul clasei, ca sa pot include si double)
template <> inline constexpr bool is_commutative<int> = true;
template <> inline constexpr bool is_commutative<long long> = true;
template <> inline constexpr bool is_commutative<float> = true;
template <> inline constexpr bool is_commutative<double> = true;

//inversul pentru tipurile de baza; trebuie declarat inaintea conceptelor, ca field sa le gaseasca
inline double inverse(double a) { return 1.0 / a; }
inline float  inverse(float a)  { return 1.0f / a; }

//numerele complexe: comutative si cu invers, deci corp
template <> inline constexpr bool is_commutative<std::complex<float>> = true;
template <> inline constexpr bool is_commutative<std::complex<double>> = true;
template <> inline constexpr bool is_commutative<std::complex<long double>> = true;

inline std::complex<float>       inverse(std::complex<float> a)       { return 1.0f / a; }
inline std::complex<double>      inverse(std::complex<double> a)      { return 1.0 / a; }
inline std::complex<long double> inverse(std::complex<long double> a) { return 1.0L / a; }

template <typename T>
concept ring=           //definesc conceptul de inel
    std::regular<T> and //elementul poate fi creat gol, copiat, distrus, si comparat
    requires(T a, T b)
{
    {-a} -> std::same_as<T>;
    {a + b} -> std::same_as<T>;
    {a - b} -> std::same_as<T>;
    {a * b} -> std::same_as<T>;
    {a += b} -> std::same_as<T&>;
    {a -= b} -> std::same_as<T&>;
    {a *= b} -> std::same_as<T&>;
    {T(0)} -> std::same_as<T>;
    {T(1)} -> std::same_as<T>;
};

template <typename T>   //definesc conceptul de inel comutativ: inel + tipul se afla pe lista is_commutative
concept commutative_ring = ring<T> and is_commutative<T>;

template <typename T>   //vom presupune ca toate corpurile sunt comutative(nu lucram cu quaternioni si octonioni etc)
concept field = commutative_ring<T> and
    requires(T a, T b)
{
    {inverse(a)} -> std::same_as<T>;    //functie separata
    {a / b} -> std::same_as<T>;
    {a /= b} -> std::same_as<T&>;
};

template <typename T>   //tipurile permise pentru modulul elementelor modulare: doar intregi fara semn, fara bool si fara caractere
concept modulus_type =
    std::same_as<T, unsigned short> or
    std::same_as<T, unsigned int> or
    std::same_as<T, unsigned long> or
    std::same_as<T, unsigned long long>;
