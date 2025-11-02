#include <unity.h>
#include <Arduino.h>
#include <math.h>

// テスト対象の関数
float getCompassDegree(float x, float y)
{
    float compass = 0.0;
    compass = atan2(x, y);
    if (compass < 0) {
        compass += 2 * PI;
    }
    if (compass > 2 * PI) {
        compass -= 2 * PI;
    }
    return compass * 180 / M_PI;
}

void setUp(void) {
    // テスト前の初期化
}

void tearDown(void) {
    // テスト後のクリーンアップ
}

// テスト1: 北向き（y軸正方向）
void test_compass_north(void) {
    float deg = getCompassDegree(0, 1);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 0.0, deg);
}

// テスト2: 東向き（x軸正方向）
void test_compass_east(void) {
    float deg = getCompassDegree(1, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 90.0, deg);
}

// テスト3: 南向き（y軸負方向）
void test_compass_south(void) {
    float deg = getCompassDegree(0, -1);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 180.0, deg);
}

// テスト4: 西向き（x軸負方向）
void test_compass_west(void) {
    float deg = getCompassDegree(-1, 0);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 270.0, deg);
}

// テスト5: 北東向き（45度）
void test_compass_northeast(void) {
    float deg = getCompassDegree(1, 1);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 45.0, deg);
}

// テスト6: 南東向き（135度）
void test_compass_southeast(void) {
    float deg = getCompassDegree(1, -1);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 135.0, deg);
}

// テスト7: 南西向き（225度）
void test_compass_southwest(void) {
    float deg = getCompassDegree(-1, -1);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 225.0, deg);
}

// テスト8: 北西向き（315度）
void test_compass_northwest(void) {
    float deg = getCompassDegree(-1, 1);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 315.0, deg);
}

// テスト9: 原点（ゼロベクトル）
void test_compass_zero(void) {
    float deg = getCompassDegree(0, 0);
    TEST_ASSERT_TRUE(isnan(deg) || deg == 0.0);
}

// テスト10: 大きな値
void test_compass_large_values(void) {
    float deg = getCompassDegree(1000, 1000);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 45.0, deg);
}

// テスト11: 負の大きな値
void test_compass_large_negative_values(void) {
    float deg = getCompassDegree(-1000, -1000);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 225.0, deg);
}

// テスト12: 微小値
void test_compass_small_values(void) {
    float deg = getCompassDegree(0.001, 0.001);
    TEST_ASSERT_FLOAT_WITHIN(0.1, 45.0, deg);
}

void setup() {
    UNITY_BEGIN();
    
    RUN_TEST(test_compass_north);
    RUN_TEST(test_compass_east);
    RUN_TEST(test_compass_south);
    RUN_TEST(test_compass_west);
    RUN_TEST(test_compass_northeast);
    RUN_TEST(test_compass_southeast);
    RUN_TEST(test_compass_southwest);
    RUN_TEST(test_compass_northwest);
    RUN_TEST(test_compass_zero);
    RUN_TEST(test_compass_large_values);
    RUN_TEST(test_compass_large_negative_values);
    RUN_TEST(test_compass_small_values);
    
    UNITY_END();
}

void loop() {
    // テスト実行後は何もしない
}