
#include <Arduino.h>
#include <unity.h>
#include "core/shuntingYard.h"

void run_shuntingYard_test(const std::string & expected, const std::string & actual) {
    TEST_ASSERT_EQUAL_STRING(expected.c_str(), emsesp::compute(actual).c_str());
}

void shuntingYard_test1() {
    run_shuntingYard_test("locale is en", "\"locale is \"system/settings/locale");
}

void shuntingYard_test2() {
    run_shuntingYard_test("rssi is -23", "\"rssi is \"0+system/network/rssi");
}

void shuntingYard_test3() {
    run_shuntingYard_test("rssi is -23 dBm", "\"rssi is \"(system/network/rssi)\" dBm\"");
}

void shuntingYard_test4() {
    run_shuntingYard_test("14", "(custom/test_seltemp/value)");
}

void shuntingYard_test5() {
    run_shuntingYard_test("seltemp=14", "\"seltemp=\"(custom/test_seltemp/value)");
}

void shuntingYard_test6() {
    run_shuntingYard_test("14", "custom/test_seltemp");
}

void shuntingYard_test7() {
    run_shuntingYard_test("40", "boiler/flowtempoffset");
}

void shuntingYard_test8() {
    run_shuntingYard_test("40", "(boiler/flowtempoffset/value)");
}

void shuntingYard_test9() {
    run_shuntingYard_test("53.8", "(boiler/storagetemp1/value)");
}

void shuntingYard_test10() {
    run_shuntingYard_test("-67.8", "(custom/test_seltemp - boiler/flowtempoffset) * 2.8 + 5");
}

void shuntingYard_test11() {
    run_shuntingYard_test("4", "1 > 2 ? 3 : 4");
}

void shuntingYard_test12() {
    run_shuntingYard_test("3", "1 < 2 ? 3 : 4");
}

void shuntingYard_test13() {
    run_shuntingYard_test("5", "1<2?(3<4?5:6):7");
}

void shuntingYard_test14() {
    run_shuntingYard_test("7", "1>2?(3<4?5:6):7");
}

void shuntingYard_test15() {
    run_shuntingYard_test("6", "1<2?(3>4?5:6):7");
}

void shuntingYard_test16() {
    run_shuntingYard_test("3", "1<2?3:(4<5?6:7)");
}

void shuntingYard_test17() {
    run_shuntingYard_test("6", "1>2?3:(4<5?6:7)");
}

void shuntingYard_test18() {
    run_shuntingYard_test("7", "1>2?3:(4>5?6:7)");
}

void shuntingYard_test19() {
    run_shuntingYard_test("44", "(1>2?3:4)+(10>20?30:40)");
}

void shuntingYard_test20() {
    run_shuntingYard_test("8", "1<2 ? 3>4 ? 5 : 6<7 ? 8 : 9 : 10");
}

void shuntingYard_test21() {
    run_shuntingYard_test("", "boiler/storagetemp2 == \"\"");
}

void shuntingYard_test22() {
    run_shuntingYard_test("0", "boiler/storagetemp2 == ''");
}

void shuntingYard_test23() {
    run_shuntingYard_test("9", "custom/test_ram");
}

void shuntingYard_test24() {
    run_shuntingYard_test("hello world!", "\"hello world!\"");
}

void shuntingYard_test25() {
    run_shuntingYard_test("hello world!", "'hello world!'");
}

// non-numeric operands must not crash. should return empty string
void shuntingYard_test26() {
    run_shuntingYard_test("", "info/x");
}

void shuntingYard_test27() {
    run_shuntingYard_test("", "info-x");
}

void shuntingYard_test28() {
    run_shuntingYard_test("", "-x");
}

// quoted text keeps its spaces and punctuation, unquoted text does not
void shuntingYard_test29() {
    run_shuntingYard_test("email test!", "\"email test!\"");
}

// a trailing '!' on unquoted text is read as a logical NOT and has no valid operand
void shuntingYard_test30() {
    run_shuntingYard_test("", "email test!");
}

// computing an already computed value is lossy - callers must run compute() only once
void shuntingYard_test31() {
    run_shuntingYard_test("", emsesp::compute("\"email test!\""));
}

// a '?' inside quotes is literal text, not a ternary
void shuntingYard_test32() {
    run_shuntingYard_test("Is it hot?", "\"Is it hot?\"");
}

// mixing quoted text with entity values keeps the punctuation of both parts
void shuntingYard_test33() {
    run_shuntingYard_test("temp is 40 C!", "\"temp is \" + boiler/flowtempoffset + \" C!\"");
}

// a minus sign or not in front of a function applies to the function's result
void shuntingYard_test34() {
    run_shuntingYard_test("-5", "-abs(-5)");
    run_shuntingYard_test("2", "3+-abs(1)");
    run_shuntingYard_test("0", "!abs(-5)");
}

// entity paths after ':' or '/' are still read, only ones inside a quoted URL are left alone
void shuntingYard_test35() {
    run_shuntingYard_test("40", "1?boiler/flowtempoffset:boiler/storagetemp1");
    run_shuntingYard_test("53.8", "0?boiler/flowtempoffset:boiler/storagetemp1");
    run_shuntingYard_test("5", "200/boiler/flowtempoffset");
    run_shuntingYard_test("http://host/api/boiler/flowtempoffset", "\"http://host/api/boiler/flowtempoffset\"");
    run_shuntingYard_test("http://host/api?t=40", "\"http://host/api?t=\"boiler/flowtempoffset");
    run_shuntingYard_test("http://host/api?t=40", "\"http://host/api?t=boiler/flowtempoffset\"");
}

void run_shuntingYard_tests() {
    RUN_TEST(shuntingYard_test1);
    RUN_TEST(shuntingYard_test2);
    RUN_TEST(shuntingYard_test3);
    RUN_TEST(shuntingYard_test4);
    RUN_TEST(shuntingYard_test5);
    RUN_TEST(shuntingYard_test6);
    RUN_TEST(shuntingYard_test7);
    RUN_TEST(shuntingYard_test8);
    RUN_TEST(shuntingYard_test9);
    RUN_TEST(shuntingYard_test10);
    RUN_TEST(shuntingYard_test11);
    RUN_TEST(shuntingYard_test12);
    RUN_TEST(shuntingYard_test13);
    RUN_TEST(shuntingYard_test14);
    RUN_TEST(shuntingYard_test15);
    RUN_TEST(shuntingYard_test16);
    RUN_TEST(shuntingYard_test17);
    RUN_TEST(shuntingYard_test18);
    RUN_TEST(shuntingYard_test19);
    RUN_TEST(shuntingYard_test20);
    RUN_TEST(shuntingYard_test21);
    RUN_TEST(shuntingYard_test22);
    RUN_TEST(shuntingYard_test23);
    RUN_TEST(shuntingYard_test24);
    RUN_TEST(shuntingYard_test25);
    RUN_TEST(shuntingYard_test26);
    RUN_TEST(shuntingYard_test27);
    RUN_TEST(shuntingYard_test28);
    RUN_TEST(shuntingYard_test29);
    RUN_TEST(shuntingYard_test30);
    RUN_TEST(shuntingYard_test31);
    RUN_TEST(shuntingYard_test32);
    RUN_TEST(shuntingYard_test33);
    RUN_TEST(shuntingYard_test34);
    RUN_TEST(shuntingYard_test35);
}
