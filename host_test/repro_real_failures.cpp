// 复现 ESP32 真机 6 个失败用例的 host 测试（自带 main）
#include "ArduinoCalc.hpp"

void setup() {
    Serial.begin(115200);
    Serial.println("\n========= 真机失败复现 =========\n");

    ArduinoCalc calc;
    double result;
    String outStr, errMsg;

    // 用例 1: |0xFF
    {
        ArduinoCalc c; double r; String o, e;
        bool ok = c.calculate("|0xFF", r, e, o);
        Serial.println("[CASE1] |0xFF");
        Serial.println("  ok=" + String(ok ? 1 : 0) + " result=" + String(r) + " errMsg=[" + e + "] outStr=[" + o + "]");
        Serial.println("  outStr.length=" + String(o.length()));
    }

    // 用例 2: |0b1010
    {
        ArduinoCalc c; double r; String o, e;
        bool ok = c.calculate("|0b1010", r, e, o);
        Serial.println("[CASE2] |0b1010");
        Serial.println("  ok=" + String(ok ? 1 : 0) + " result=" + String(r) + " errMsg=[" + e + "] outStr=[" + o + "]");
    }

    // 用例 3: |0o10
    {
        ArduinoCalc c; double r; String o, e;
        bool ok = c.calculate("|0o10", r, e, o);
        Serial.println("[CASE3] |0o10");
        Serial.println("  ok=" + String(ok ? 1 : 0) + " result=" + String(r) + " errMsg=[" + e + "] outStr=[" + o + "]");
    }

    // 用例 4: 大数加法
    {
        ArduinoCalc c; double r; String o, e;
        bool ok = c.calculate("99999999999999999999+1", r, e, o);
        Serial.println("[CASE4] 99...99+1");
        Serial.println("  ok=" + String(ok ? 1 : 0) + " result=" + String(r) + " errMsg=[" + e + "] outStr=[" + o + "]");
        Serial.println("  outStr.indexOf(\"100000000000000000000\")=" + String(o.indexOf("100000000000000000000")));
    }

    // 用例 5: 大数乘法
    {
        ArduinoCalc c; double r; String o, e;
        bool ok = c.calculate("12345678901234567890*2", r, e, o);
        Serial.println("[CASE5] 123...90*2");
        Serial.println("  ok=" + String(ok ? 1 : 0) + " result=" + String(r) + " errMsg=[" + e + "] outStr=[" + o + "]");
    }

    // 用例 6: 大数幂
    {
        ArduinoCalc c; double r; String o, e;
        bool ok = c.calculate("2^100", r, e, o);
        Serial.println("[CASE6] 2^100");
        Serial.println("  ok=" + String(ok ? 1 : 0) + " result=" + String(r) + " errMsg=[" + e + "] outStr=[" + o + "]");
        Serial.println("  outStr.indexOf(\"1267650600228229401496703205376\")=" + String(o.indexOf("1267650600228229401496703205376")));
    }

    // 顺序敏感性测试：模拟 testBigNumber() 中按顺序调用
    Serial.println("\n--- 顺序敏感测试 (模拟原 testBigNumber 顺序) ---");
    {
        ArduinoCalc c;
        double r;
        String o, e;

        c.calculate("99999999999999999999+1", r, e, o);
        Serial.println("SEQ1 outStr=[" + o + "]");

        c.calculate("12345678901234567890*2", r, e, o);
        Serial.println("SEQ2 outStr=[" + o + "]");

        c.calculate("2^100", r, e, o);
        Serial.println("SEQ3 outStr=[" + o + "]");
    }
}

void loop() { vTaskDelete(nullptr); }

int main() { setup(); return 0; }
