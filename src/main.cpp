/*!
  * @file  getAllState.ino
  * @brief Get all the config status, self test status; the sensor turns to sleep mode from normal mode after reset
  * @n Experimental phenomenon: serial print the sensor config information and the self-test information
  * @copyright   Copyright (c) 2010 DFRobot Co.Ltd (http://www.dfrobot.com)
  * @license     The MIT License (MIT)
  * @author      [GDuang](yonglei.ren@dfrobot.com)
  * @version     V1.0.0
  * @date        2024-05-06
  * @url         https://github.com/dfrobot/DFRobot_BMM350
  */
#include "DFRobot_BMM350.h"
#include <Wire.h>
#include <Arduino.h>
#include <limits.h>

DFRobot_BMM350_I2C bmm350(&Wire, 0x14);

const float hard_iron[3] = { -13.45, -28.95, 12.69 };
//soft iron calibration parameters
const float soft_iron[3][3] = {
  { 0.992, -0.006, -0.007 },
  { -0.006, 0.990, -0.004 },
  { -0.007, -0.004, 1.019 }
};

// 実行時キャリブ（min/max）
struct RuntimeCal {
  bool collecting = false;
  int32_t minX = INT32_MAX, maxX = INT32_MIN;
  int32_t minY = INT32_MAX, maxY = INT32_MIN;
  int32_t minZ = INT32_MAX, maxZ = INT32_MIN;
  float offX = 0, offY = 0, offZ = 0;  // オフセット（ハードアイアン）
  float sclX = 1, sclY = 1, sclZ = 1;  // 対角スケール（ソフトアイアン簡易）

  void start() {
    collecting = true;
    minX = minY = minZ = INT32_MAX;
    maxX = maxY = maxZ = INT32_MIN;
  }
  void update(float x, float y, float z) {
    if (!collecting) return;
    if (x < minX) minX = (int32_t)x; if (x > maxX) maxX = (int32_t)x;
    if (y < minY) minY = (int32_t)y; if (y > maxY) maxY = (int32_t)y;
    if (z < minZ) minZ = (int32_t)z; if (z > maxZ) maxZ = (int32_t)z;
  }
  void finish() {
    collecting = false;
    offX = (maxX + minX) * 0.5f;
    offY = (maxY + minY) * 0.5f;
    offZ = (maxZ + minZ) * 0.5f;
    float rx = (maxX - minX) * 0.5f;
    float ry = (maxY - minY) * 0.5f;
    float rz = (maxZ - minZ) * 0.5f;
    float rAvg = (rx + ry + rz) / 3.0f;
    sclX = rAvg / (rx > 0 ? rx : 1.0f);
    sclY = rAvg / (ry > 0 ? ry : 1.0f);
    sclZ = rAvg / (rz > 0 ? rz : 1.0f);
  }
} gCal;

// ===== 関数宣言（先行宣言） =====
float getCompassDegree(sBmm350MagData_t magData);

void setup() 
{
  Serial.begin(115200);
  while(!Serial);
  // Ensure I2C uses the expected pins on ESP32 and fast clock
  Wire.begin(21, 22);  // SDA=21, SCL=22 for esp32dev boards
  Wire.setClock(100000);

  // Quick I2C scan to help diagnose address/pin issues

  // Probe chip-id at 0x14 before library init (should be 0x33)
  uint8_t chip_id = 0x00;
  Wire.beginTransmission(0x14);
  Wire.write(0x00); // CHIP_ID register
  if (Wire.endTransmission(false) == 0 && Wire.requestFrom((uint8_t)0x14, (uint8_t)1) == 1) {
    chip_id = Wire.read();
  }
  Serial.print("Chip ID read: 0x");
  if (chip_id < 16) Serial.print('0');
  Serial.println(chip_id, HEX);
  while(bmm350.begin()){
    Serial.println("bmm350 init failed, Please try again!");
    delay(1000);
  } Serial.println("bmm350 init success!");

  /**!
   * Sensor self-test, returns a string indicating the result of the self-test.
   */
  Serial.println(bmm350.selfTest());

  /**!
   * Setting the sensor operating mode
   * opMode:
   *   BMM350_SUSPEND_MODE      // suspend mode: Suspend mode is the default power mode of BMM350 after the chip is powered, Current consumption in suspend mode is minimal, 
   *                               so, this mode is useful for periods when data conversion is not needed. Read and write of all registers is possible.
   *   BMM350_NORMAL_MODE       // normal mode  Get geomagnetic data normally.
   *   BMM350_FORCED_MODE       // forced mode  Single measurement, the sensor restores to suspend mode when the measurement is done.
   *   BMM350_FORCED_MODE_FAST  // To reach ODR = 200Hz is only possible by using FM_ FAST.
   */
  bmm350.setOperationMode(eBmm350NormalMode);

  /**!
   * Setting the preset mode allows the user to easily configure the sensor to acquire geomagnetic data (the default rate for acquiring geomagnetic data is 12.5 Hz).
   * presetMode:
   *   BMM350_PRESETMODE_LOWPOWER      // Low power mode, get a fraction of data and take the mean value.
   *   BMM350_PRESETMODE_REGULAR       // Regular mode, get a number of data and take the mean value.
   *   BMM350_PRESETMODE_ENHANCED      // Enhanced mode, get a plenty of data and take the mean value.
   *   BMM350_PRESETMODE_HIGHACCURACY  // High accuracy mode, get a huge number of take and draw the mean value.
   */
  bmm350.setPresetMode(BMM350_PRESETMODE_HIGHACCURACY,eBmm350DataRates_t::BMM350_DATA_RATE_400HZ);

  /**!
   * Set the rate at which geomagnetic data is acquired, the higher the rate, the faster the speed (no delay function)
   * rate:
   *   BMM350_DATA_RATE_1_5625HZ
   *   BMM350_DATA_RATE_3_125HZ
   *   BMM350_DATA_RATE_6_25HZ
   *   BMM350_DATA_RATE_12_5HZ   (default rate)
   *   BMM350_DATA_RATE_25HZ
   *   BMM350_DATA_RATE_50HZ
   *   BMM350_DATA_RATE_100HZ
   *   BMM350_DATA_RATE_200HZ
   *   BMM350_DATA_RATE_400HZ
   */
  bmm350.setRate(BMM350_DATA_RATE_100HZ);

  /**!
   * Enable x-, y-, and z-axis measurements, enabled by default, no configuration required, when disabled geomagnetic data for x, y, and z-axis will be inaccurate.
   * To configure more parameters, see the setMeasurementXYZ() function in the .h file.
   */
  bmm350.setMeasurementXYZ();

  /**!
   * Get configuration data rate. Unit: Hz
   */
  float rate = bmm350.getRate();
  Serial.print("rate is "); Serial.print(rate); Serial.println(" HZ");  // 確認

  /**!
   * Gets the measurement status of the x-, y-, and z-axes and returns the measurement status as a string.
   */
  Serial.println(bmm350.getMeasurementStateXYZ());
  
  /**!
   * Get the sensor operation mode and return the sensor operation status as a string
   */
  Serial.println(bmm350.getOperationMode());

  /**!
   * After a software reset, enter suspend mode.
   */
  //bmm350.softReset();
  Serial.println("Cal: 'c'=start, 's'=stop&solve, 'r'=reset, 補正を自動適用します。");
}

void loop() 
{ 
  // --- シリアル操作: c開始 / s終了(係数算出) / rリセット ---
  if (Serial.available()) {
    char ch = Serial.read();
    if (ch=='c' || ch=='C') { gCal.start(); Serial.println("Cal開始: 端末を全方向に回転させてください(10-20s)"); }
    if (ch=='s' || ch=='S') { gCal.finish();
      Serial.print("off(uT)="); Serial.print(gCal.offX); Serial.print(',');
      Serial.print(gCal.offY); Serial.print(','); Serial.println(gCal.offZ);
      Serial.print("scl="); Serial.print(gCal.sclX,4); Serial.print(',');
      Serial.print(gCal.sclY,4); Serial.print(','); Serial.println(gCal.sclZ,4);
    }
    if (ch=='r' || ch=='R') { gCal = RuntimeCal(); Serial.println("Calリセット"); }
  }

  // --- センサ読み取り ---
  sBmm350MagData_t magData = bmm350.getGeomagneticData();

  // floatが0埋めの場合はintをフォールバック
  float rx = (magData.float_x || magData.float_y || magData.float_z)
             ? magData.float_x : (float)magData.x;
  float ry = (magData.float_x || magData.float_y || magData.float_z)
             ? magData.float_y : (float)magData.y;
  float rz = (magData.float_x || magData.float_y || magData.float_z)
             ? magData.float_z : (float)magData.z;

  // 収集中は min/max 更新
  gCal.update(rx, ry, rz);

  // --- 実行時キャリブ適用（ハードアイアン＋対角スケール） ---
  float cx = (rx - gCal.offX) * gCal.sclX;
  float cy = (ry - gCal.offY) * gCal.sclY;
  float cz = (rz - gCal.offZ) * gCal.sclZ;

  // 既存の 3x3 soft_iron を併用したい場合（安全な行列適用）
  {
    const float v0 = cx, v1 = cy, v2 = cz;
    cx = soft_iron[0][0]*v0 + soft_iron[0][1]*v1 + soft_iron[0][2]*v2;
    cy = soft_iron[1][0]*v0 + soft_iron[1][1]*v1 + soft_iron[1][2]*v2;
    cz = soft_iron[2][0]*v0 + soft_iron[2][1]*v1 + soft_iron[2][2]*v2;
  }

  // 結果を magData へ反映
  magData.x = cx; magData.y = cy; magData.z = cz;
  magData.float_x = cx; magData.float_y = cy; magData.float_z = cz;

  // --- 出力（既存の表示をそのまま利用） ---
  Serial.print("Raw:"); Serial.print(0); Serial.print(','); Serial.print(0); Serial.print(',');
  Serial.print(0); Serial.print(','); Serial.print(0); Serial.print(','); Serial.print(0); Serial.print(',');
  Serial.print(0); Serial.print(','); Serial.print(magData.x*10); Serial.print(',');
  Serial.print(magData.y*10); Serial.print(','); Serial.print(magData.z*10); Serial.println();

  Serial.print("mag x = "); Serial.print(magData.x); Serial.println(" uT");
  Serial.print("mag y = "); Serial.print(magData.y); Serial.println(" uT");
  Serial.print("mag z = "); Serial.print(magData.z); Serial.println(" uT");

  // ここを修正: 補正後のデータから角度を計算
  float compassDegree = getCompassDegree(magData);
  Serial.print("the angle between the pointing direction and north (counterclockwise) is: ");
  Serial.print(compassDegree, 2);  // 小数点第2位まで
  Serial.println(" deg");
  
  Serial.println("--------------------------------");
  Serial.println(bmm350.getOperationMode());
  delay(500);
}

// ===== 関数定義 =====
float getCompassDegree(sBmm350MagData_t magData)
{
    float compass = 0.0;
    compass = atan2(magData.x, magData.y);
    if (compass < 0) {
        compass += 2 * PI;
    }
    if (compass > 2 * PI) {
        compass -= 2 * PI;
    }
    return compass * 180 / M_PI;
}
