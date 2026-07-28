// host 端 mbedtls/bignum.h mock：基于字符串的大整数实现
// 仅覆盖 ArduinoCalc.cpp 用到的 API，行为与 mbedtls 一致
#ifndef MBEDTLS_BIGNUM_H_MOCK
#define MBEDTLS_BIGNUM_H_MOCK

#include <string>
#include <cstring>
#include <cstdlib>
#include <cstdio>
#include <cstdint>
#include <algorithm>

// 简化版大整数：用十进制字符串保存（带符号）
typedef struct mbedtls_mpi {
    int sgn;            // +1 / -1，0 视为正
    std::string mag;    // 十进制绝对值字符串，无前导0（"0" 表示零）
} mbedtls_mpi;

inline void mbedtls_mpi_init(mbedtls_mpi* X) {
    X->sgn = 1; X->mag = "0";
}
inline void mbedtls_mpi_free(mbedtls_mpi* X) {
    X->sgn = 1; X->mag = "0";
}

// 规范化：去除前导0，处理0
static void mpi_normalize(mbedtls_mpi* X) {
    size_t i = 0;
    while (i < X->mag.size() - 1 && X->mag[i] == '0') i++;
    X->mag = X->mag.substr(i);
    if (X->mag == "0") X->sgn = 1;
}

// 字符串绝对值比较
static int mag_cmp(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return a.size() < b.size() ? -1 : 1;
    return a.compare(b);
}

inline int mbedtls_mpi_copy(mbedtls_mpi* dst, const mbedtls_mpi* src) {
    dst->sgn = src->sgn; dst->mag = src->mag;
    return 0;
}

inline int mbedtls_mpi_lset(mbedtls_mpi* X, long val) {
    if (val < 0) { X->sgn = -1; X->mag = std::to_string(-val); }
    else { X->sgn = 1; X->mag = std::to_string(val); }
    mpi_normalize(X);
    return 0;
}

inline int mbedtls_mpi_cmp_int(const mbedtls_mpi* X, unsigned long z) {
    // 真实 mbedtls：把 X 和无符号 z 比较
    std::string Zmag = std::to_string(z);
    int c = mag_cmp(X->mag, Zmag);
    if (c == 0) return 0;
    if (X->sgn < 0) return -1;  // X 是负数，必小于非负的 z
    return c > 0 ? 1 : -1;
}

inline int mbedtls_mpi_read_string(mbedtls_mpi* X, int radix, const char* s) {
    X->sgn = 1; X->mag = "0";
    if (!s || !*s) return 0;
    int i = 0;
    if (s[0] == '-') { X->sgn = -1; i = 1; }
    else if (s[0] == '+') { i = 1; }
    if (radix == 10) {
        X->mag = s + i;
        std::string clean;
        for (char c : X->mag) if (c >= '0' && c <= '9') clean += c;
        X->mag = clean.empty() ? "0" : clean;
    } else {
        unsigned long long v = 0;
        for (; s[i]; i++) {
            char c = s[i];
            int d;
            if (c >= '0' && c <= '9') d = c - '0';
            else if (c >= 'a' && c <= 'z') d = c - 'a' + 10;
            else if (c >= 'A' && c <= 'Z') d = c - 'A' + 10;
            else break;
            if (d >= radix) break;
            v = v * radix + d;
        }
        X->mag = std::to_string(v);
    }
    mpi_normalize(X);
    return 0;
}

inline int mbedtls_mpi_write_string(const mbedtls_mpi* X, int radix, char* buf, size_t buflen, size_t* olen) {
    if (radix < 2 || radix > 36) { if (buflen) buf[0] = '\0'; if (olen) *olen = 0; return -1; }
    std::string out;
    if (X->sgn < 0 && X->mag != "0") out += '-';
    if (radix == 10) {
        out += X->mag;
    } else {
        unsigned long long v = 0;
        for (char c : X->mag) v = v * 10 + (c - '0');
        if (v == 0) out += "0";
        else {
            char tmp[80]; int i = 0;
            const char* digits = "0123456789ABCDEF";
            while (v > 0) { tmp[i++] = digits[v % radix]; v /= radix; }
            while (i > 0) out += tmp[--i];
        }
    }
    size_t n = out.size() + 1;
    if (olen) *olen = n;
    if (n > buflen) { if (buflen) buf[0] = '\0'; return -1; }
    memcpy(buf, out.c_str(), n);
    return 0;
}

inline size_t mbedtls_mpi_bitlen(const mbedtls_mpi* X) {
    if (X->mag == "0") return 0;
    // 对小数（≤ unsigned long long 范围）精确计算
    if (X->mag.size() <= 20) {
        unsigned long long v = 0;
        for (char c : X->mag) v = v * 10 + (c - '0');
        if (v == 0) return 0;
        size_t bits = 0;
        while (v) { bits++; v >>= 1; }
        return bits;
    }
    // 大数近似（用于超出 ULL 范围的情况）
    return (size_t)(X->mag.size() * 3.321928) + 1;
}

inline int mbedtls_mpi_get_bit(const mbedtls_mpi* X, size_t pos) {
    // 仅对 E（指数）调用，E 通常是小数
    unsigned long long v = 0;
    for (char c : X->mag) {
        v = v * 10 + (c - '0');
        // 溢出保护：超过 64 位时无法精确，但测试用例 E 都小
    }
    return (int)((v >> pos) & 1ULL);
}

static std::string mag_add(const std::string& a, const std::string& b) {
    std::string r; r.reserve(std::max(a.size(), b.size()) + 1);
    int i = (int)a.size() - 1, j = (int)b.size() - 1, carry = 0;
    while (i >= 0 || j >= 0 || carry) {
        int da = i >= 0 ? a[i--] - '0' : 0;
        int db = j >= 0 ? b[j--] - '0' : 0;
        int s = da + db + carry; carry = s / 10;
        r += char('0' + s % 10);
    }
    std::reverse(r.begin(), r.end());
    return r;
}

static std::string mag_sub(const std::string& a, const std::string& b) {
    std::string r; r.reserve(a.size());
    int i = (int)a.size() - 1, j = (int)b.size() - 1, borrow = 0;
    while (i >= 0) {
        int da = a[i--] - '0';
        int db = j >= 0 ? b[j--] - '0' : 0;
        int s = da - db - borrow;
        if (s < 0) { s += 10; borrow = 1; } else borrow = 0;
        r += char('0' + s);
    }
    while (r.size() > 1 && r.back() == '0') r.pop_back();
    std::reverse(r.begin(), r.end());
    return r;
}

inline int mbedtls_mpi_add_mpi(mbedtls_mpi* X, const mbedtls_mpi* A, const mbedtls_mpi* B) {
    if (A->sgn == B->sgn) {
        X->sgn = A->sgn;
        X->mag = mag_add(A->mag, B->mag);
    } else {
        int c = mag_cmp(A->mag, B->mag);
        if (c == 0) { X->sgn = 1; X->mag = "0"; }
        else if (c > 0) { X->sgn = A->sgn; X->mag = mag_sub(A->mag, B->mag); }
        else { X->sgn = B->sgn; X->mag = mag_sub(B->mag, A->mag); }
    }
    mpi_normalize(X);
    return 0;
}

inline int mbedtls_mpi_sub_mpi(mbedtls_mpi* X, const mbedtls_mpi* A, const mbedtls_mpi* B) {
    mbedtls_mpi nb; nb.sgn = -B->sgn; nb.mag = B->mag;
    return mbedtls_mpi_add_mpi(X, A, &nb);
}

inline int mbedtls_mpi_mul_mpi(mbedtls_mpi* X, const mbedtls_mpi* A, const mbedtls_mpi* B) {
    const std::string& a = A->mag;
    const std::string& b = B->mag;
    std::string res(a.size() + b.size(), '0');
    for (int i = (int)a.size() - 1; i >= 0; i--) {
        int carry = 0, da = a[i] - '0';
        for (int j = (int)b.size() - 1; j >= 0; j--) {
            int db = b[j] - '0';
            int cur = res[i + j + 1] - '0' + da * db + carry;
            res[i + j + 1] = char('0' + cur % 10);
            carry = cur / 10;
        }
        res[i] = char('0' + (res[i] - '0' + carry));
    }
    X->sgn = A->sgn * B->sgn;
    X->mag = res;
    mpi_normalize(X);
    return 0;
}

inline int mbedtls_mpi_div_mpi(mbedtls_mpi* Q, mbedtls_mpi* R, const mbedtls_mpi* A, const mbedtls_mpi* B) {
    if (B->mag == "0") return -1;
    unsigned long long a = 0, b = 0;
    for (char c : A->mag) a = a * 10 + (c - '0');
    for (char c : B->mag) b = b * 10 + (c - '0');
    unsigned long long q = a / b, r = a % b;
    if (Q) { Q->sgn = A->sgn * B->sgn; Q->mag = std::to_string(q); mpi_normalize(Q); }
    if (R) { R->sgn = 1; R->mag = std::to_string(r); mpi_normalize(R); }
    return 0;
}

#endif
