# Magnetmeter_dev_sample

ESP32 + BMM350 地磁気センサを使用した方位角測定とキャリブレーション

## 機能
- **リアルタイムキャリブレーション**: min/max 法でハードアイアン・ソフトアイアン補正
- **方位角測定**: 補正後のデータから北からの角度を計算（0-360°）
- **シリアルコマンド**: `c`=開始, `s`=確定, `r`=リセット
- **実行中補正**: センサデータに基づいた動的キャリブレーション
- **テストスイート**: 角度計算関数の完全なユニットテスト（12テスト、全合格）

## ハードウェア
- **マイコン**: ESP32 DevKit
- **センサ**: DFRobot BMM350 地磁気センサ
- **インターフェース**: I2C (SDA=GPIO21, SCL=GPIO22)
- **I2C アドレス**: 0x14
- **ODR**: 100Hz (400Hz 設定可能)

## セットアップ

### 必要な環境
- PlatformIO IDE / VS Code
- Python 3.7+
- git

### インストール
```bash
git clone https://github.com/NOKOLat/Magnetmeter_dev_sample.git
cd Magnetmeter_dev_sample
pio run -t upload -e esp32dev
```

## 使用方法

### 基本的な動作確認
```
1. ビルド＆アップロード
   pio run -t upload

2. シリアルモニタを開く（115200 baud）
   pio monitor -e esp32dev

3. リアルタイムキャリブレーション
   - シリアルで 'c' を送信
   - 端末を全方向に 10-20秒かけてゆっくり回転
   - 's' を送信して確定
   - 以降、補正後の方位角が出力される
```

### シリアルコマンド
| コマンド | 動作 |
|--------|------|
| `c` | キャリブレーション開始 |
| `s` | キャリブレーション停止＆係数確定 |
| `r` | キャリブレーションリセット |

### 出力形式
```
mag x = 28.00 uT
mag y = 69.00 uT
mag z = 22.00 uT
the angle between the pointing direction and north (counterclockwise) is: 22.00 deg
```

## テスト実行

### ユニットテスト（角度計算関数）
```bash
pio test -e esp32dev
```

テスト内容:
- 8方向の角度計算（北、東、南、西、北東、南東、南西、北西）
- エッジケース（ゼロベクトル、微小値、大きな値）
- 全12テストケース

結果: **12/12 合格** ✅

## キャリブレーション詳細

### 実装方式
- **min/max 法**（リアルタイム）
  - ハードアイアン補正: オフセット計算
  - ソフトアイアン補正: 対角スケール補正
  - 定数の soft_iron 3x3行列と併用可能

### キャリブレーション精度
- 地磁気ノルムが地域磁場強度（25-65 μT）付近で安定
- 方位角の変動が ±5° 以内を目安

## ファイル構成
```
Magnetmeter_dev_sample/
├── src/
│   ├── main.cpp                 # メインコード（リアルタイムキャリブ含む）
│   └── main.h
├── lib/
│   └── DFRobot_BMM350-master/   # DFRobot BMM350 ライブラリ
├── test/
│   ├── test_compass.cpp         # ユニットテスト
│   └── getGeomagneticDataforArudino.cpp
├── platformio.ini
├── README.md
└── .gitignore
```

## 技術仕様

### センサー設定
- **動作モード**: Normal（連続測定）
- **プリセット**: HighAccuracy（高精度）
- **データレート**: 100Hz（デフォルト）
- **測定軸**: X, Y, Z（すべて有効）

### 補正アルゴリズム
```
raw data → ハードアイアン補正 → ソフトアイアン補正 → 方位角計算
           (offset除去)        (スケール調整)        (atan2)
```

## トラブルシューティング

### センサが認識されない
```
- I2C アドレス確認: 0x14
- Wire.begin(21, 22) の SDA/SCL ピン確認
- ドライバ再インストール（CH340/CP210x）
```

### 方位角がズレている
```
- キャリブレーションを再実行: 'c' → 回転 → 's'
- 周辺の金属・磁性体を遠ざける
- ODR を下げる（25Hz に変更）
```

### シリアル送信できない
```
- シリアルモニタを閉じて再度開く
- ポート番号を確認: COM3 or COM5
- platformio.ini の upload_port/monitor_port を確認
```

## ライセンス
MIT License

## 作者
NOKOLat

## 参考資料
- [DFRobot BMM350 ライブラリ](https://github.com/DFRobot/DFRobot_BMM350)
- [Bosch BMM350 データシート](https://www.bosch-sensortec.com/)
- [PlatformIO ドキュメント](https://docs.platformio.org/)

## 更新履歴
- 2024-11-02: 初版リリース（リアルタイムキャリブ+テスト完成）
