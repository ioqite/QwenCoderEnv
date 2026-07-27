// 全面测试 ArduinoCalc 计算器库
// 编译：g++ -std=c++11 -o test_calc test_calc.cpp ArduinoCalc.cpp -lmbedcrypto -I.

#include <iostream>
#include <string>
#include <cmath>
#include <cassert>
#include <vector>
#include <iomanip>

// 模拟 Arduino String 类用于 PC 测试
class String {
public:
    std::string data;
    
    String() : data("") {}
    String(const char* s) : data(s ? s : "") {}
    String(const std::string& s) : data(s) {}
    String(double d) { 
        char buf[64]; 
        snprintf(buf, sizeof(buf), "%.15g", d); 
        data = buf; 
    }
    String(int i) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%d", i);
        data = buf;
    }
    String(char c) : data(1, c) {}
    String(int count, char c) : data(count, c) {}
    
    const char* c_str() const { return data.c_str(); }
    size_t length() const { return data.length(); }
    
    char operator[](size_t i) const { return i < data.length() ? data[i] : '\0'; }
    
    String substring(size_t pos, size_t len = std::string::npos) const {
        if (pos >= data.length()) return String("");
        return String(data.substr(pos, len));
    }
    
    String& operator+=(const String& other) {
        data += other.data;
        return *this;
    }
    
    String& operator+=(char c) {
        data += c;
        return *this;
    }
    
    String operator+(const String& other) const {
        return String(data + other.data);
    }
    
    String operator+(const char* s) const {
        return String(data + s);
    }
    
    bool startsWith(const String& prefix) const {
        if (prefix.data.length() > data.length()) return false;
        return data.substr(0, prefix.data.length()) == prefix.data;
    }
    
    int indexOf(char c) const {
        size_t pos = data.find(c);
        return (pos == std::string::npos) ? -1 : (int)pos;
    }
    
    double toDouble() const { return std::stod(data.empty() ? "0" : data); }
    
    void toLowerCase() {
        for (char& c : data) c = tolower(c);
    }
    
    void toUpperCase() {
        for (char& c : data) c = toupper(c);
    }
    
    bool operator==(const String& other) const { return data == other.data; }
    bool operator!=(const String& other) const { return data != other.data; }
    
    // 静态方法
    static String fromHex(unsigned long v) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%lX", v);
        return String(buf);
    }
    static String fromBin(unsigned long v) {
        std::string s;
        if (v == 0) s = "0";
        else {
            while (v > 0) {
                s = (char)('0' + (v & 1)) + s;
                v >>= 1;
            }
        }
        return String(s.c_str());
    }
    static String fromOct(unsigned long v) {
        char buf[32];
        snprintf(buf, sizeof(buf), "%lo", v);
        return String(buf);
    }
};

// String 运算符重载 (全局)
inline String operator+(const char* s, const String& str) {
    return String(std::string(s) + str.data);
}
inline String operator+(const String& str, const char* s) {
    return String(str.data + s);
}
inline String operator+(const String& a, const String& b) {
    return String(a.data + b.data);
}

// 模拟 Arduino 宏 (移除与 std::冲突的宏定义)
#define isspace(c) ((c) == ' ' || (c) == '\t' || (c) == '\n' || (c) == '\r')
#define isdigit(c) ((c) >= '0' && (c) <= '9')
#define isalpha(c) (((c) >= 'a' && (c) <= 'z') || ((c) >= 'A' && (c) <= 'Z'))
#define floor(x) std::floor(x)
#define isinf(x) std::isinf(x)
#define isnan(x) std::isnan(x)
#define fabs(x) std::fabs(x)
// 不使用宏定义 sin/cos/tan/log 等，避免与 std::命名空间冲突

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#ifndef DEG_TO_RAD
#define DEG_TO_RAD (M_PI / 180.0)
#endif
#ifndef RAD_TO_DEG
#define RAD_TO_DEG (180.0 / M_PI)
#endif

// 模拟 Arduino.h 头文件
#ifndef ARDUINO_H
#define ARDUINO_H

#include <string>
#include <cctype>
#include <cmath>
#include <cstdlib>

#endif

// 包含 mbedtls 头文件
extern "C" {
#include <mbedtls/bignum.h>
}

// 现在包含实际的实现文件
#include "ArduinoCalc.hpp"
#include "ArduinoCalc.cpp"

// 测试框架
class TestRunner {
private:
    int passed = 0;
    int failed = 0;
    std::vector<std::string> failures;
    
public:
    void test(const std::string& name, bool condition, const std::string& detail = "") {
        if (condition) {
            passed++;
            std::cout << "[PASS] " << name << std::endl;
        } else {
            failed++;
            std::string msg = name + (detail.empty() ? "" : " - " + detail);
            failures.push_back(msg);
            std::cout << "[FAIL] " << msg << std::endl;
        }
    }
    
    void printSummary() {
        std::cout << "\n========================================" << std::endl;
        std::cout << "测试结果: " << passed << " 通过, " << failed << " 失败" << std::endl;
        if (failed > 0) {
            std::cout << "\n失败详情:" << std::endl;
            for (const auto& f : failures) {
                std::cout << "  - " << f << std::endl;
            }
        }
        std::cout << "========================================" << std::endl;
    }
};

TestRunner runner;

// 辅助函数：执行计算并返回结果
bool runCalc(ArduinoCalc& calc, const std::string& input, double& result, String& outStr, String& errMsg) {
    String inStr(input.c_str());
    double res;
    String err, out;
    bool ok = calc.calculate(inStr, res, err, out);
    result = res;
    outStr = out;
    errMsg = err;
    return ok;
}

// ==================== 测试用例 ====================

void testBasicArithmetic() {
    std::cout << "\n--- 基础算术运算测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 加法
    runCalc(calc, "1+2", result, outStr, errMsg);
    runner.test("加法: 1+2", result == 3.0, "got: " + outStr.data);
    
    // 减法
    runCalc(calc, "5-3", result, outStr, errMsg);
    runner.test("减法: 5-3", result == 2.0, "got: " + outStr.data);
    
    // 乘法
    runCalc(calc, "4*5", result, outStr, errMsg);
    runner.test("乘法: 4*5", result == 20.0, "got: " + outStr.data);
    
    // 除法
    runCalc(calc, "10/2", result, outStr, errMsg);
    runner.test("除法: 10/2", result == 5.0, "got: " + outStr.data);
    
    // 混合运算
    runCalc(calc, "2+3*4", result, outStr, errMsg);
    runner.test("混合运算: 2+3*4", result == 14.0, "got: " + outStr.data);
    
    // 带括号的运算
    runCalc(calc, "(2+3)*4", result, outStr, errMsg);
    runner.test("括号: (2+3)*4", result == 20.0, "got: " + outStr.data);
}

void testPowerOperator() {
    std::cout << "\n--- 乘方运算测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 基本乘方
    runCalc(calc, "2^3", result, outStr, errMsg);
    runner.test("乘方: 2^3", result == 8.0, "got: " + outStr.data);
    
    // 乘方优先级
    runCalc(calc, "2^3+1", result, outStr, errMsg);
    runner.test("乘方优先级: 2^3+1", result == 9.0, "got: " + outStr.data);
    
    // 负指数
    runCalc(calc, "2^-1", result, outStr, errMsg);
    runner.test("负指数: 2^-1", std::abs(result - 0.5) < 0.0001, "got: " + outStr.data);
}

void testParentheses() {
    std::cout << "\n--- 括号测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 嵌套括号
    runCalc(calc, "((2+3)*4)", result, outStr, errMsg);
    runner.test("嵌套括号: ((2+3)*4)", result == 20.0, "got: " + outStr.data);
    
    // 多层嵌套
    runCalc(calc, "(((1+2)*(3+4)))", result, outStr, errMsg);
    runner.test("多层嵌套: (((1+2)*(3+4)))", result == 21.0, "got: " + outStr.data);
}

void testNegativeNumbers() {
    std::cout << "\n--- 负数测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 负数开头
    runCalc(calc, "-5+3", result, outStr, errMsg);
    runner.test("负数开头: -5+3", result == -2.0, "got: " + outStr.data);
    
    // 负数在括号内
    runCalc(calc, "(-5)+3", result, outStr, errMsg);
    runner.test("括号内负数: (-5)+3", result == -2.0, "got: " + outStr.data);
    
    // 减去负数
    runCalc(calc, "5-(-3)", result, outStr, errMsg);
    runner.test("减去负数: 5-(-3)", result == 8.0, "got: " + outStr.data);
}

void testDecimals() {
    std::cout << "\n--- 小数测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 基本小数
    runCalc(calc, "1.5+2.5", result, outStr, errMsg);
    runner.test("小数加法: 1.5+2.5", result == 4.0, "got: " + outStr.data);
    
    // 纯小数省略0 (.5 形式)
    runCalc(calc, ".5+.5", result, outStr, errMsg);
    runner.test("纯小数省略0: .5+.5", result == 1.0, "got: " + outStr.data);
    
    // 复杂小数运算
    runCalc(calc, "0.1*0.2", result, outStr, errMsg);
    runner.test("小数乘法: 0.1*0.2", std::abs(result - 0.02) < 0.0001, "got: " + outStr.data);
}

void testEqualsSign() {
    std::cout << "\n--- 等号截取测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 带等号的表达式
    runCalc(calc, "1+2=3", result, outStr, errMsg);
    runner.test("等号截取: 1+2=3", result == 3.0, "got: " + outStr.data);
    
    // 复杂表达式带等号
    runCalc(calc, "(2+3)*4=x", result, outStr, errMsg);
    runner.test("等号截取复杂: (2+3)*4=x", result == 20.0, "got: " + outStr.data);
}

void testMultiBaseOutput() {
    std::cout << "\n--- 多进制输出测试 (|前缀) ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 十进制多进制输出
    runCalc(calc, "|10", result, outStr, errMsg);
    bool hasDec = outStr.data.find("10") != std::string::npos;
    bool hasHex = outStr.data.find("0xA") != std::string::npos;
    bool hasBin = outStr.data.find("0b1010") != std::string::npos;
    bool hasOct = outStr.data.find("0o12") != std::string::npos;
    runner.test("多进制输出: |10", hasDec && hasHex && hasBin && hasOct, "got: " + outStr.data);
    
    // 十六进制输入 (0x)
    runCalc(calc, "|0xFF", result, outStr, errMsg);
    // 应该输出 255 的多种进制表示
    runner.test("十六进制输入: |0xFF", outStr.data.find("255") != std::string::npos, "got: " + outStr.data);
    
    // 二进制输入 (0b)
    runCalc(calc, "|0b1010", result, outStr, errMsg);
    runner.test("二进制输入: |0b1010", result == 10.0, "got: " + outStr.data);
    
    // 八进制输入 (0o)
    runCalc(calc, "|0o10", result, outStr, errMsg);
    runner.test("八进制输入: |0o10", result == 8.0, "got: " + outStr.data);
}

void testAbsFunction() {
    std::cout << "\n--- abs() 绝对值函数测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    runCalc(calc, "abs(-5)", result, outStr, errMsg);
    runner.test("abs(-5)", result == 5.0, "got: " + outStr.data);
    
    runCalc(calc, "abs(5)", result, outStr, errMsg);
    runner.test("abs(5)", result == 5.0, "got: " + outStr.data);
    
    runCalc(calc, "abs(-3.14)", result, outStr, errMsg);
    runner.test("abs(-3.14)", std::abs(result - 3.14) < 0.0001, "got: " + outStr.data);
}

void testLogFunctions() {
    std::cout << "\n--- 对数函数测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // log (自然对数 ln)
    runCalc(calc, "log(2.718281828)", result, outStr, errMsg);
    runner.test("log(e)≈1", std::abs(result - 1.0) < 0.0001, "got: " + outStr.data);
    
    // log2
    runCalc(calc, "log2(8)", result, outStr, errMsg);
    runner.test("log2(8)=3", result == 3.0, "got: " + outStr.data);
    
    // log10
    runCalc(calc, "log10(100)", result, outStr, errMsg);
    runner.test("log10(100)=2", result == 2.0, "got: " + outStr.data);
    
    // log_ (任意底)
    runCalc(calc, "log_(8,2)", result, outStr, errMsg);
    runner.test("log_(8,2)=3", result == 3.0, "got: " + outStr.data);
    
    runCalc(calc, "log_(100,10)", result, outStr, errMsg);
    runner.test("log_(100,10)=2", result == 2.0, "got: " + outStr.data);
}

void testSqrtFunction() {
    std::cout << "\n--- sqrt() 平方根函数测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    runCalc(calc, "sqrt(16)", result, outStr, errMsg);
    runner.test("sqrt(16)=4", result == 4.0, "got: " + outStr.data);
    
    runCalc(calc, "sqrt(2)", result, outStr, errMsg);
    runner.test("sqrt(2)≈1.414", std::abs(result - 1.41421356) < 0.0001, "got: " + outStr.data);
}

void testTrigFunctionsDegrees() {
    std::cout << "\n--- 三角函数 (角度制) 测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // sin (角度制)
    runCalc(calc, "sin(30)", result, outStr, errMsg);
    runner.test("sin(30°)=0.5", std::abs(result - 0.5) < 0.0001, "got: " + outStr.data);
    
    // cos (角度制)
    runCalc(calc, "cos(60)", result, outStr, errMsg);
    runner.test("cos(60°)=0.5", std::abs(result - 0.5) < 0.0001, "got: " + outStr.data);
    
    // tan (角度制)
    runCalc(calc, "tan(45)", result, outStr, errMsg);
    runner.test("tan(45°)=1", std::abs(result - 1.0) < 0.0001, "got: " + outStr.data);
}

void testTrigFunctionsRadians() {
    std::cout << "\n--- 三角函数 (弧度制) 测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // sinr (弧度制)
    runCalc(calc, "sinr(1.5707963267948966)", result, outStr, errMsg); // π/2
    runner.test("sinr(π/2)≈1", std::abs(result - 1.0) < 0.0001, "got: " + outStr.data);
    
    // cosr (弧度制)
    runCalc(calc, "cosr(0)", result, outStr, errMsg);
    runner.test("cosr(0)=1", std::abs(result - 1.0) < 0.0001, "got: " + outStr.data);
    
    // tanr (弧度制)
    runCalc(calc, "tanr(0.7853981633974483)", result, outStr, errMsg); // π/4
    runner.test("tanr(π/4)≈1", std::abs(result - 1.0) < 0.0001, "got: " + outStr.data);
}

void testInverseTrigFunctions() {
    std::cout << "\n--- 反三角函数测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // asin (角度制输出)
    runCalc(calc, "asin(0.5)", result, outStr, errMsg);
    runner.test("asin(0.5)=30°", std::abs(result - 30.0) < 0.0001, "got: " + outStr.data);
    
    // acos (角度制输出)
    runCalc(calc, "acos(0.5)", result, outStr, errMsg);
    runner.test("acos(0.5)=60°", std::abs(result - 60.0) < 0.0001, "got: " + outStr.data);
    
    // atan (角度制输出)
    runCalc(calc, "atan(1)", result, outStr, errMsg);
    runner.test("atan(1)=45°", std::abs(result - 45.0) < 0.0001, "got: " + outStr.data);
    
    // asinr (弧度制输出)
    runCalc(calc, "asinr(1)", result, outStr, errMsg);
    runner.test("asinr(1)=π/2", std::abs(result - M_PI/2) < 0.0001, "got: " + outStr.data);
    
    // acosr (弧度制输出)
    runCalc(calc, "acosr(0)", result, outStr, errMsg);
    runner.test("acosr(0)=π/2", std::abs(result - M_PI/2) < 0.0001, "got: " + outStr.data);
    
    // atanr (弧度制输出)
    runCalc(calc, "atanr(1)", result, outStr, errMsg);
    runner.test("atanr(1)=π/4", std::abs(result - M_PI/4) < 0.0001, "got: " + outStr.data);
}

void testCustomFunction() {
    std::cout << "\n--- 自定义函数注册测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 注册自定义函数
    double (*myFunc)(const String& arg) = [](const String& arg) -> double { return arg.toDouble() * 2; };
    
    bool registered = calc.registerFunction("myfunc", myFunc);
    runner.test("注册自定义函数", registered, "");
    
    if (registered) {
        runCalc(calc, "myfunc(5)", result, outStr, errMsg);
        runner.test("调用自定义函数: myfunc(5)=10", result == 10.0, "got: " + outStr.data);
    }
}

void testBigNumber() {
    std::cout << "\n--- 大数运算测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 大整数加法
    runCalc(calc, "99999999999999999999+1", result, outStr, errMsg);
    runner.test("大数加法: 99...99+1", outStr.data.find("100000000000000000000") != std::string::npos, "got: " + outStr.data);
    
    // 大整数乘法
    runCalc(calc, "12345678901234567890*2", result, outStr, errMsg);
    runner.test("大数乘法: 123...90*2", outStr.data.find("24691357802469135780") != std::string::npos, "got: " + outStr.data);
    
    // 大数幂运算
    runCalc(calc, "2^100", result, outStr, errMsg);
    // 2^100 = 1267650600228229401496703205376
    runner.test("大数幂: 2^100", outStr.data.find("1267650600228229401496703205376") != std::string::npos, "got: " + outStr.data);
}

void testInvalidCharacter() {
    std::cout << "\n--- 无效字符与 UTF-8 测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // UTF-8 中文字符
    runCalc(calc, "1+2+你好", result, outStr, errMsg);
    runner.test("UTF-8 无效字符检测", errMsg.data.find("无效字符") != std::string::npos || errMsg.data.find("错误") != std::string::npos, "got: " + errMsg.data);
    
    // 特殊符号
    runCalc(calc, "1+2@3", result, outStr, errMsg);
    runner.test("特殊符号检测", !runCalc(calc, "1+2@3", result, outStr, errMsg) || errMsg.data.find("错误") != std::string::npos, "got: " + errMsg.data);
}

void testErrorHandling() {
    std::cout << "\n--- 错误处理测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 除零错误
    runCalc(calc, "1/0", result, outStr, errMsg);
    runner.test("除零错误检测", errMsg.data.find("零") != std::string::npos || errMsg.data.find("错误") != std::string::npos, "got: " + errMsg.data);
    
    // 括号不匹配
    runCalc(calc, "(1+2", result, outStr, errMsg);
    runner.test("括号不匹配检测", errMsg.data.find("括号") != std::string::npos || errMsg.data.find("错误") != std::string::npos, "got: " + errMsg.data);
    
    // 未知函数
    runCalc(calc, "unknown(1)", result, outStr, errMsg);
    runner.test("未知函数检测", errMsg.data.find("未知函数") != std::string::npos || errMsg.data.find("错误") != std::string::npos, "got: " + errMsg.data);
    
    // 对数域错误
    runCalc(calc, "log(-1)", result, outStr, errMsg);
    runner.test("对数域错误检测", errMsg.data.find("错误") != std::string::npos, "got: " + errMsg.data);
}

void testComplexExpressions() {
    std::cout << "\n--- 复杂表达式测试 ---" << std::endl;
    ArduinoCalc calc;
    double result;
    String outStr, errMsg;
    
    // 混合函数和运算符
    runCalc(calc, "sqrt(abs(-16))+log10(100)", result, outStr, errMsg);
    runner.test("混合函数: sqrt(abs(-16))+log10(100)", std::abs(result - 6.0) < 0.0001, "got: " + outStr.data);
    
    // 嵌套函数
    runCalc(calc, "sin(acos(0.5))", result, outStr, errMsg);
    // acos(0.5) = 60°, sin(60°) = √3/2 ≈ 0.866
    runner.test("嵌套函数: sin(acos(0.5))", std::abs(result - 0.8660254) < 0.0001, "got: " + outStr.data);
    
    // 复杂括号和运算符
    runCalc(calc, "((1+2)*(3+4))/(5-2)", result, outStr, errMsg);
    runner.test("复杂括号: ((1+2)*(3+4))/(5-2)", result == 7.0, "got: " + outStr.data);
}

int main() {
    std::cout << "========================================" << std::endl;
    std::cout << "ArduinoCalc 计算器库全面测试" << std::endl;
    std::cout << "========================================" << std::endl;
    
    testBasicArithmetic();
    testPowerOperator();
    testParentheses();
    testNegativeNumbers();
    testDecimals();
    testEqualsSign();
    testMultiBaseOutput();
    testAbsFunction();
    testLogFunctions();
    testSqrtFunction();
    testTrigFunctionsDegrees();
    testTrigFunctionsRadians();
    testInverseTrigFunctions();
    testCustomFunction();
    testBigNumber();
    testInvalidCharacter();
    testErrorHandling();
    testComplexExpressions();
    
    runner.printSummary();
    
    return (runner.failed == 0) ? 0 : 1;
}
