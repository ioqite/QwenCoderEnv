// host 端测试 main：直接复用原 test_new_calc.cpp 的 setup()
#include <cstdio>

extern void setup();
extern void loop();

int main() {
    setup();
    // loop() 内会 vTaskDelete 自杀，host 上不调用
    return 0;
}
