#pragma once
#include <string>
#include <iostream>
#include <cmath>
#include <cctype>
#include <algorithm>
#include <vector>

// Arduino 进制常量
#define HEX 16
#define BIN 2
#define OCT 8

// Arduino String 类模拟
class String {
public:
    std::string str;
    
    String() : str("") {}
    String(const char* s) : str(s ? s : "") {}
    String(const std::string& s) : str(s) {}
    String(char c) : str(1, c) {}
    String(double d, int precision = 6) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%.*g", precision, d);
        str = buf;
    }
    String(long l) { str = std::to_string(l); }
    String(unsigned long ul) { str = std::to_string(ul); }
    String(int i) { str = std::to_string(i); }
    
    const char* c_str() const { return str.c_str(); }
    size_t length() const { return str.length(); }
    bool isEmpty() const { return str.empty(); }
    
    String substring(size_t start, size_t end) const {
        if (start >= str.length()) return "";
        if (end > str.length()) end = str.length();
        return str.substr(start, end - start);
    }
    String substring(size_t start) const {
        if (start >= str.length()) return "";
        return str.substr(start);
    }
    
    int indexOf(char c) const {
        size_t pos = str.find(c);
        return (pos == std::string::npos) ? -1 : (int)pos;
    }
    int indexOf(const String& s) const {
        size_t pos = str.find(s.str);
        return (pos == std::string::npos) ? -1 : (int)pos;
    }
    
    bool startsWith(const String& prefix) const {
        return str.rfind(prefix.str, 0) == 0;
    }
    bool endsWith(const String& suffix) const {
        if (suffix.str.length() > str.length()) return false;
        return str.compare(str.length() - suffix.str.length(), suffix.str.length(), suffix.str) == 0;
    }
    
    double toDouble() const {
        try {
            return std::stod(str);
        } catch (...) {
            return 0.0;
        }
    }
    
    long toLong() const {
        try {
            return std::stol(str);
        } catch (...) {
            return 0;
        }
    }
    
    void toLowerCase() {
        std::transform(str.begin(), str.end(), str.begin(), ::tolower);
    }
    
    void toUpperCase() {
        std::transform(str.begin(), str.end(), str.begin(), ::toupper);
    }
    
    String& operator+=(const String& other) {
        str += other.str;
        return *this;
    }
    String& operator+=(char c) {
        str += c;
        return *this;
    }
    String& operator+=(const char* s) {
        str += s;
        return *this;
    }
    String& operator+=(double d) {
        char buf[64];
        snprintf(buf, sizeof(buf), "%g", d);
        str += buf;
        return *this;
    }
    
    String operator+(const String& other) const {
        return String(str + other.str);
    }
    String operator+(char c) const {
        return String(str + c);
    }
    String operator+(const char* s) const {
        return String(str + s);
    }
    String operator+(double d) const {
        char buf[64];
        snprintf(buf, sizeof(buf), "%g", d);
        return String(str + buf);
    }
    
    bool operator==(const String& other) const {
        return str == other.str;
    }
    bool operator!=(const String& other) const {
        return str != other.str;
    }
    bool operator<(const String& other) const {
        return str < other.str;
    }
    bool operator>(const String& other) const {
        return str > other.str;
    }
    bool operator<=(const String& other) const {
        return str <= other.str;
    }
    bool operator>=(const String& other) const {
        return str >= other.str;
    }
    
    char operator[](size_t index) const {
        if (index >= str.length()) return '\0';
        return str[index];
    }
    
    // 支持 begin()/end() 用于范围 for 循环
    typedef std::string::iterator iterator;
    typedef std::string::const_iterator const_iterator;
    iterator begin() { return str.begin(); }
    iterator end() { return str.end(); }
    const_iterator begin() const { return str.begin(); }
    const_iterator end() const { return str.end(); }
    const_iterator cbegin() const { return str.cbegin(); }
    const_iterator cend() const { return str.cend(); }
    
    // 进制转换构造函数 (使用 explicit 避免隐式转换歧义)
    explicit String(unsigned long value, int base) {
        if (base == 10) {
            str = std::to_string(value);
        } else if (base == 16) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%lx", value);
            str = buf;
        } else if (base == 2) {
            str = "";
            unsigned long v = value;
            if (v == 0) str = "0";
            while (v > 0) {
                str = ((v & 1) ? '1' : '0') + str;
                v >>= 1;
            }
        } else if (base == 8) {
            char buf[32];
            snprintf(buf, sizeof(buf), "%lo", value);
            str = buf;
        }
    }
    
    // 显式的单字符重复构造，避免 String(1, 'x') 歧义
    String(size_t n, char c) : str(n, c) {}
};

// 全局运算符重载 (inline 避免多重定义)
inline String operator+(const char* s, const String& str) {
    return String(std::string(s) + str.str);
}
inline String operator+(char c, const String& str) {
    return String(std::string(1, c) + str.str);
}

// Arduino Serial 模拟
class SerialClass {
public:
    void begin(unsigned long baud) { (void)baud; }
    void println(const String& s) { std::cout << s.str << std::endl; }
    void print(const String& s) { std::cout << s.str; }
};

inline SerialClass Serial;

// Arduino 数学常量与宏
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif
#ifndef DEG_TO_RAD
#define DEG_TO_RAD (M_PI / 180.0)
#endif
#ifndef RAD_TO_DEG
#define RAD_TO_DEG (180.0 / M_PI)
#endif

// isspace, isdigit, isalpha 等使用标准库
using std::isspace;
using std::isdigit;
using std::isalpha;

// floor, sin, cos, tan, asin, acos, atan, sqrt, log, log2, log10, pow, fabs, isinf, isnan
using std::floor;
using std::sin;
using std::cos;
using std::tan;
using std::asin;
using std::acos;
using std::atan;
using std::sqrt;
using std::log;
using std::log2;
using std::log10;
using std::pow;
using std::fabs;
using std::isinf;
using std::isnan;

// vTaskDelete 模拟 (inline 避免多重定义)
inline void vTaskDelete(void* task) { (void)task; }
