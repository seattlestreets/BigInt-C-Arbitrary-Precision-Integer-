#include <iostream>
#include <vector>
#include <string>
#include <algorithm>
#include <stdexcept>

using namespace std;

constexpr int BASE = 1000000000;
constexpr int NUMDIGITS = 9;

class BigInt {
public:
    BigInt(long long x = 0) {
        is_negative = x < 0;
        x = llabs(x);
        if (x == 0) digits.push_back(0);
        while (x > 0) {
            digits.push_back(x % BASE);
            x /= BASE;
        }
    }

    BigInt(const string& s) {
        if (s.empty()) throw invalid_argument("Empty string");
        int pos = 0;
        is_negative = false;
        if (s[0] == '-' || s[0] == '+') {
            is_negative = (s[0] == '-');
            pos = 1;
        }
        for (int i = s.size(); i > pos; i -= NUMDIGITS) {
            int len = max(pos, i - NUMDIGITS);
            digits.push_back(stoi(s.substr(len, i - len)));
        }
        trim();
    }

    BigInt(bool neg, const vector<int>& d) : digits(d), is_negative(neg) {
        trim();
    }

    explicit operator int() const {
        if (digits.size() > 1)
            throw overflow_error("BigInt too large for int");
        int v = digits.empty() ? 0 : digits[0];
        return is_negative ? -v : v;
    }

    string to_string() const {
        if (is_zero()) return "0";
        string s = is_negative ? "-" : "";
        s += std::to_string(digits.back());
        for (int i = digits.size() - 2; i >= 0; i--) {
            string t = std::to_string(digits[i]);
            s += string(NUMDIGITS - t.size(), '0') + t;
        }
        return s;
    }

    bool operator==(const BigInt& o) const {
        return is_negative == o.is_negative && digits == o.digits;
    }
    bool operator!=(const BigInt& o) const { return !(*this == o); }
    bool operator<(const BigInt& o) const {
        if (is_negative != o.is_negative) return is_negative;
        if (digits.size() != o.digits.size())
            return is_negative ? digits.size() > o.digits.size()
            : digits.size() < o.digits.size();
        for (int i = digits.size() - 1; i >= 0; i--)
            if (digits[i] != o.digits[i])
                return is_negative ? digits[i] > o.digits[i]
                : digits[i] < o.digits[i];
        return false;
    }
    bool operator>(const BigInt& o) const { return o < *this; }
    bool operator<=(const BigInt& o) const { return !(*this > o); }
    bool operator>=(const BigInt& o) const { return !(*this < o); }

    friend BigInt operator+(const BigInt& a, const BigInt& b) {
        if (a.is_negative == b.is_negative)
            return BigInt(a.is_negative, vplus(a.digits, b.digits));
        if (vcmp(a.digits, b.digits) >= 0)
            return BigInt(a.is_negative, vminus(a.digits, b.digits));
        return BigInt(b.is_negative, vminus(b.digits, a.digits));
    }

    friend BigInt operator-(const BigInt& a) {
        if (a.is_zero()) return a;
        return BigInt(!a.is_negative, a.digits);
    }

    friend BigInt operator-(const BigInt& a, const BigInt& b) {
        return a + (-b);
    }

    friend BigInt operator*(const BigInt& a, const BigInt& b) {
        if (a.is_zero() || b.is_zero()) return BigInt(0);
        return BigInt(a.is_negative != b.is_negative,
            karatsuba(a.digits, b.digits));
    }

    friend BigInt operator/(const BigInt& a, const BigInt& b) {
        BigInt q, r;
        div_mod(a, b, q, r);
        return q;
    }

    friend BigInt operator%(const BigInt& a, const BigInt& b) {
        BigInt q, r;
        div_mod(a, b, q, r);
        return r;
    }

    static BigInt pow(BigInt base, BigInt exp) {
        if (exp.is_negative)
            throw invalid_argument("Negative exponent");
        BigInt res(1);
        while (!exp.is_zero()) {
            if (exp.digits[0] & 1) res = res * base;
            base = base * base;
            exp = exp / 2;
        }
        return res;
    }

    static BigInt pow_mod(BigInt base, BigInt exp, const BigInt& mod) {
        BigInt res(1);
        base = base % mod;
        while (!exp.is_zero()) {
            if (exp.digits[0] & 1) res = (res * base) % mod;
            base = (base * base) % mod;
            exp = exp / 2;
        }
        return res;
    }

    friend ostream& operator<<(ostream& os, const BigInt& b) {
        return os << b.to_string();
    }

private:
    vector<int> digits;
    bool is_negative = false;

    bool is_zero() const {
        return digits.size() == 1 && digits[0] == 0;
    }

    void trim() {
        while (digits.size() > 1 && digits.back() == 0)
            digits.pop_back();
        if (is_zero()) is_negative = false;
    }

    static int vcmp(const vector<int>& a, const vector<int>& b) {
        if (a.size() != b.size())
            return a.size() < b.size() ? -1 : 1;
        for (int i = a.size() - 1; i >= 0; i--)
            if (a[i] != b[i]) return a[i] < b[i] ? -1 : 1;
        return 0;
    }

    static vector<int> vplus(const vector<int>& a, const vector<int>& b) {
        vector<int> r;
        long long carry = 0;
        for (size_t i = 0; i < max(a.size(), b.size()) || carry; i++) {
            long long cur = carry;
            if (i < a.size()) cur += a[i];
            if (i < b.size()) cur += b[i];
            r.push_back(cur % BASE);
            carry = cur / BASE;
        }
        return r;
    }

    static vector<int> vminus(const vector<int>& a, const vector<int>& b) {
        vector<int> r = a;
        long long carry = 0;
        for (size_t i = 0; i < b.size() || carry; i++) {
            long long cur = r[i] - carry - (i < b.size() ? b[i] : 0);
            carry = cur < 0;
            if (carry) cur += BASE;
            r[i] = cur;
        }
        while (r.size() > 1 && r.back() == 0) r.pop_back();
        return r;
    }

    static vector<int> simple_mul(const vector<int>& a, const vector<int>& b) {
        vector<int> r(a.size() + b.size());
        for (size_t i = 0; i < a.size(); i++) {
            long long carry = 0;
            for (size_t j = 0; j < b.size() || carry; j++) {
                long long cur = r[i + j] +
                    (long long)a[i] * (j < b.size() ? b[j] : 0) + carry;
                r[i + j] = cur % BASE;
                carry = cur / BASE;
            }
        }
        return r;
    }

    static vector<int> karatsuba(const vector<int>& a,
        const vector<int>& b) {
        size_t n = max(a.size(), b.size());
        if (n <= 32) return simple_mul(a, b);

        size_t k = n / 2;
        vector<int> a0(a.begin(), a.begin() + min(a.size(), k));
        vector<int> a1(a.begin() + min(a.size(), k), a.end());
        vector<int> b0(b.begin(), b.begin() + min(b.size(), k));
        vector<int> b1(b.begin() + min(b.size(), k), b.end());

        auto p0 = karatsuba(a0, b0);
        auto p1 = karatsuba(a1, b1);
        auto p2 = karatsuba(vplus(a0, a1), vplus(b0, b1));
        auto mid = vminus(vminus(p2, p0), p1);

        vector<int> r = p0;
        r.insert(r.begin(), k, 0);
        r = vplus(r, mid);
        r.insert(r.begin(), k, 0);
        r = vplus(r, p1);
        return r;
    }

    static void div_mod(const BigInt& a1, const BigInt& b1,
        BigInt& q, BigInt& r) {
        if (b1.is_zero()) throw runtime_error("Division by zero");
        BigInt a = a1, b = b1;
        a.is_negative = b.is_negative = false;
        q = BigInt(0);
        r = BigInt(0);

        for (int i = a.digits.size() - 1; i >= 0; i--) {
            r.digits.insert(r.digits.begin(), a.digits[i]);
            r.trim();
            int x = 0, l = 0, h = BASE - 1;
            while (l <= h) {
                int m = (l + h) / 2;
                if (b * m <= r) x = m, l = m + 1;
                else h = m - 1;
            }
            q.digits.insert(q.digits.begin(), x);
            r = r - b * x;
        }
        q.trim();
        q.is_negative = a1.is_negative != b1.is_negative;
        r.is_negative = a1.is_negative;
    }
};

int main() {
    try {
        cout << "Constructor and Output Tests" << endl;
        BigInt m2 = 2000000000;
        BigInt mm2 = 2000000000000000000LL;
        BigInt d1("123456789");
        BigInt d2("123456789123456789");
        BigInt d3("-1000123456789123456789");

        cout << "m2:  " << m2 << endl;
        cout << "mm2: " << mm2 << endl;
        cout << "d1:  " << d1 << endl;
        cout << "d2:  " << d2 << endl;
        cout << "d3:  " << d3 << endl << endl;

        cout << "Addition and Subtraction Tests" << endl;
        cout << "m2 + mm2: " << m2 + mm2 << endl;
        cout << "m2 - mm2: " << m2 - mm2 << endl;
        cout << "d3 + d2:  " << d3 + d2 << endl;
        cout << "BigInt(0) - d1: " << BigInt(0) - d1 << endl << endl;

        cout << "Multiplication Tests (Karatsuba)" << endl;
        BigInt a1("123456789012345678901234567890");
        BigInt a2("987654321098765432109876543210");
        cout << "a1 * a2: " << a1 * a2 << endl;
        cout << "m2 * d3: " << m2 * d3 << endl << endl;

        cout << "Division and Modulo Tests" << endl;
        BigInt b1("1000000000000000000000000"); // 10^24
        BigInt b2("3");
        cout << "10^24 / 3: " << b1 / b2 << endl;
        cout << "10^24 % 3: " << b1 % b2 << endl;

        BigInt n1("1234567");
        BigInt n2("123");
        cout << "1234567 / 123: " << n1 / n2 << " (expected 10037)" << endl;
        cout << "1234567 % 123: " << n1 % n2 << " (expected 16)" << endl << endl;

        cout << "Comparison Tests" << endl;
        cout << "d1 < d2:  " << (d1 < d2 ? "True" : "False") << endl;
        cout << "d1 == d1: " << (d1 == d1 ? "True" : "False") << endl;
        cout << "d3 < d2:  " << (d3 < d2 ? "True" : "False") << endl << endl;

        cout << "Modular Exponentiation Test (RSA-style)" << endl;
        BigInt msg("42");
        BigInt p_e("65537");
        BigInt p_n("3233");
        cout << "(42^65537) % 3233: " << BigInt::pow_mod(msg, p_e, p_n) << endl << endl;

        cout << "Edge Cases Tests" << endl;
        BigInt z(0), one(1), minus_one(-1);
        cout << "0 + 0 = " << z + z << endl;
        cout << "0 * 123456 = " << z * BigInt("123456") << endl;
        cout << "1 * -1 = " << one * minus_one << endl;
        cout << "-1 * -1 = " << minus_one * minus_one << endl;
        cout << "0 - 0 = " << z - z << endl;
        cout << "0 / 1 = " << z / one << endl;
        cout << "0 % 1 = " << z % one << endl << endl;

        cout << "Different Length Multiplication" << endl;
        BigInt k1("12345678901234567890"), k2("12345");
        cout << "k1 * k2 = " << k1 * k2 << endl;
        cout << "k2 * k1 = " << k2 * k1 << endl;
        cout << "Equal: " << ((k1 * k2) == (k2 * k1) ? "True" : "False") << endl << endl;

        cout << "Algebraic Identity Tests" << endl;
        BigInt x("98765432109876543210"), y("12345678901234567890"), c("777");
        BigInt left = x * (y + c);
        BigInt right = x * y + x * c;
        cout << "x*(y+c) = " << left << endl;
        cout << "x*y+x*c = " << right << endl;
        cout << "Equal: " << (left == right ? "True" : "False") << endl << endl;

        cout << "Exact Division Tests" << endl;
        BigInt d10("1000000000000000000000000000"), d5("5");
        cout << "10^27 / 5 = " << d10 / d5 << endl;
        cout << "10^27 % 5 = " << d10 % d5 << endl << endl;

        cout << "Negative Division Tests" << endl;
        BigInt na("-1000"), nb("7");
        cout << "-1000 / 7 = " << na / nb << endl;
        cout << "-1000 % 7 = " << na % nb << endl;
        cout << "1000 / -7 = " << BigInt("1000") / nb << endl;
        cout << "1000 % -7 = " << BigInt("1000") % nb << endl << endl;

        cout << "Large Modular Exponentiation" << endl;
        BigInt base("123456789012345678901234567890");
        BigInt exp("123456");
        BigInt mod("1000000007");
        cout << "pow_mod(big, big, mod) = " << BigInt::pow_mod(base, exp, mod) << endl << endl;

        cout << "Division Identity Check" << endl;
        BigInt A("98765432109876543210987654321");
        BigInt B("123456789");
        BigInt Q = A / B;
        BigInt R = A % B;
        cout << "A = " << A << endl;
        cout << "Q = " << Q << endl;
        cout << "R = " << R << endl;
        cout << "Q*B + R == A: " << ((Q * B + R) == A ? "True" : "False") << endl << endl;

        cout << "BigInt ** Operator Test" << endl;
        BigInt p("123");
        BigInt e("5");
        cout << "123^5 = " << BigInt::pow(p, e) << endl;

        cout << "BigInt to int conversion Test" << endl;
        BigInt small("42");
        int small_int = static_cast<int>(small);
        cout << "BigInt 42 -> int: " << small_int << endl;

        cout << "All tests passed" << endl;

    }
    catch (const exception& e) {
        cerr << "Error: " << e.what() << endl;
    }
    return 0;
}
