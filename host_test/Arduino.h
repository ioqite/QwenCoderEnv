// host 端 Arduino mock：尽可能贴近 ESP32 Arduino 真实行为
// 关键点：String 没有 String(count, char) 构造函数，String(1, c) 会被解释为
//        String(int value, unsigned char base=c)，c>'$'(36) 时 base 非法 → utoa 返回空
#ifndef ARDUINO_H_MOCK
#define ARDUINO_H_MOCK

#include <string>
#include <cstdint>
#include <cmath>
#include <cstdio>
#include <cstdarg>
#include <cstdlib>
#include <vector>
#include <algorithm>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#define DEG_TO_RAD (M_PI / 180.0)
#define RAD_TO_DEG (180.0 / M_PI)

// ----------- itoa/utoa 模拟（关键：base 非法返回空字符串）-----------
inline void mock_utoa(unsigned long val, char* buf, int base) {
    if (base < 2 || base > 36) { buf[0] = '\0'; return; }  // 模拟 Arduino 未定义行为
    static const char* digits = "0123456789ABCDEF";
    char tmp[40]; int i = 0;
    if (val == 0) tmp[i++] = '0';
    while (val > 0) { tmp[i++] = digits[val % base]; val /= base; }
    int j = 0; while (i > 0) buf[j++] = tmp[--i];
    buf[j] = '\0';
}
inline void mock_itoa(long val, char* buf, int base) {
    if (base < 2 || base > 36) { buf[0] = '\0'; return; }
    if (val < 0) { buf[0] = '-'; mock_utoa((unsigned long)(-val), buf + 1, base); }
    else mock_utoa((unsigned long)val, buf, base);
}

// ----------- Arduino String -----------
class String {
public:
    String() {}
    String(const char* s) : str_(s ? s : "") {}
    String(const char* s, size_t len) : str_(s ? std::string(s, len) : "") {}
    String(const std::string& s) : str_(s) {}
    String(char c) : str_(1, c) {}
    String(unsigned char c) : str_(1, (char)c) {}

    // *** 关键：模拟 Arduino String(int value, unsigned char base=10) ***
    // 当 base > 36 时（如 base='+'=43），调用 mock_itoa 会得到空字符串
    String(int value, unsigned char base = 10) {
        char buf[40]; mock_itoa(value, buf, base); str_ = buf;
    }
    String(unsigned int value, unsigned char base = 10) {
        char buf[40]; mock_utoa(value, buf, base); str_ = buf;
    }
    String(long value, unsigned char base = 10) {
        char buf[40]; mock_itoa(value, buf, base); str_ = buf;
    }
    String(unsigned long value, unsigned char base = 10) {
        char buf[40]; mock_utoa(value, buf, base); str_ = buf;
    }
    String(float value, unsigned char decimalPlaces = 2) {
        char buf[40]; snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, value); str_ = buf;
    }
    String(double value, unsigned char decimalPlaces = 2) {
        char buf[40]; snprintf(buf, sizeof(buf), "%.*f", decimalPlaces, value); str_ = buf;
    }

    // 让 for(char c : str) 可用
    std::string::const_iterator begin() const { return str_.begin(); }
    std::string::const_iterator end() const { return str_.end(); }
    std::string::iterator begin() { return str_.begin(); }
    std::string::iterator end() { return str_.end(); }

    int length() const { return (int)str_.length(); }
    int indexOf(const String& s) const {
        size_t pos = str_.find(s.str_);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int indexOf(char c) const {
        size_t pos = str_.find(c);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    int lastIndexOf(char c) const {
        size_t pos = str_.rfind(c);
        return pos == std::string::npos ? -1 : (int)pos;
    }
    String substring(int start) const {
        if (start < 0) start = 0;
        if (start >= (int)str_.length()) return String("");
        return str_.substr(start);
    }
    String substring(int start, int end) const {
        if (start < 0) start = 0;
        if (end > (int)str_.length()) end = str_.length();
        if (end <= start) return String("");
        return str_.substr(start, end - start);
    }
    bool startsWith(const String& s) const {
        return str_.size() >= s.str_.size() && str_.compare(0, s.str_.size(), s.str_) == 0;
    }
    bool endsWith(const String& s) const {
        if (s.str_.size() > str_.size()) return false;
        return str_.compare(str_.size() - s.str_.size(), s.str_.size(), s.str_) == 0;
    }
    bool isEmpty() const { return str_.empty(); }
    void toLowerCase() { for (auto& c : str_) c = (char)tolower((unsigned char)c); }
    void toUpperCase() { for (auto& c : str_) c = (char)toupper((unsigned char)c); }
    const char* c_str() const { return str_.c_str(); }
    double toDouble() const {
        if (str_.empty()) return 0.0;
        try { return std::stod(str_); } catch (...) { return 0.0; }
    }
    long toLong() const {
        if (str_.empty()) return 0;
        try { return std::stol(str_); } catch (...) { return 0; }
    }
    int toInt() const { return (int)toLong(); }
    char charAt(int i) const { return str_[i]; }
    void concat(const String& s) { str_ += s.str_; }

    char operator[](int i) const { return str_[i]; }
    char& operator[](int i) { return str_[i]; }
    String operator+(const String& rhs) const { return String(str_ + rhs.str_); }
    String operator+(const char* rhs) const { return String(str_ + (rhs ? rhs : "")); }
    String operator+(char c) const { return String(str_ + std::string(1, c)); }
    String& operator+=(const String& rhs) { str_ += rhs.str_; return *this; }
    String& operator+=(const char* rhs) { str_ += (rhs ? rhs : ""); return *this; }
    String& operator+=(char c) { str_ += c; return *this; }
    bool operator==(const String& rhs) const { return str_ == rhs.str_; }
    bool operator==(const char* rhs) const { return str_ == (rhs ? rhs : ""); }
    bool operator!=(const String& rhs) const { return str_ != rhs.str_; }
    bool operator!=(const char* rhs) const { return str_ != (rhs ? rhs : ""); }
    String& operator=(const String& rhs) { str_ = rhs.str_; return *this; }
    String& operator=(const char* rhs) { str_ = (rhs ? rhs : ""); return *this; }
    String& operator=(char c) { str_ = std::string(1, c); return *this; }

private:
    std::string str_;
};

inline String operator+(const char* lhs, const String& rhs) {
    return String(std::string(lhs ? lhs : "") + std::string(rhs.c_str()));
}
inline String operator+(char lhs, const String& rhs) {
    return String(std::string(1, lhs) + std::string(rhs.c_str()));
}

// ----------- Serial -----------
class SerialClass {
public:
    void begin(int /*baud*/) {}
    void println(const String& s) { printf("%s\n", s.c_str()); }
    void println(const char* s) { printf("%s\n", s ? s : ""); }
    void println(const std::string& s) { printf("%s\n", s.c_str()); }
    void println() { printf("\n"); }
    void print(const String& s) { printf("%s", s.c_str()); }
    void print(const char* s) { printf("%s", s ? s : ""); }
};
extern SerialClass Serial;

// ----------- Arduino 宏/常量 -----------
#define HEX 16
#define BIN 2
#define OCT 8
#define DEC 10

// Arduino 的 isdigit/isalpha/isspace 在 esp32 上其实就是 ctype.h
#include <cctype>
using std::isdigit;
using std::isalpha;
using std::isspace;
// esp32 上 isinf/isnan 也是全局可见
using std::isinf;
using std::isnan;
using std::floor;
using std::pow;
using std::log;
using std::log2;
using std::log10;
using std::sin;
using std::cos;
using std::tan;
using std::asin;
using std::acos;
using std::atan;
using std::sqrt;
using std::fabs;

// FreeRTOS stub
inline void vTaskDelete(void*) {}

#endif
