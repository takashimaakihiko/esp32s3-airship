# esp32s3-airship

XIAO ESP32S3 2枚 + DRV8833 2枚で4つのモーターを無線（ESP-NOW）制御するためのプロジェクトです。

## 構成

- `airship01.ino` : ドローン側。ESP-NOW受信後、DRV8833経由で4モーター駆動
- `espnow_sender/espnow_sender.ino` : PC側の中継XIAO。USBシリアル → ESP-NOW
- `controller.py` : Windows PC用 GUI。4本の垂直レバーで各モーターの正転/逆転/速度を操作

![システム構成図](images/SystemOverview.png)

## 必要なもの

- XIAO ESP32S3 x 2
- DRV8833 モータードライバ x 2
- コアレス/ブラシモーター x 4
- LiPo バッテリー
- USBケーブル

## 配線

| モーター | IN1    | IN2    |
|---------|--------|--------|
| A       | GPIO1  | GPIO2  |
| B       | GPIO3  | GPIO4  |
| C       | GPIO43 | GPIO44 |
| D       | GPIO7  | GPIO8  |

- DRV8833 の `STBY` は 3.3V に接続
- モーター電源 / ロジック電源の GND は共通

## 使い方

1. PC側XIAOに `espnow_sender.ino` を書き込む
2. ドローン側XIAOに `airship01.ino` を書き込む
3. PCで以下を実行

```bash
pip install pyserial
python controller.py
```

4. COMポートを選択して Connect
5. レバーをドラッグしてモーターを制御
   - 中央 = 0 rpm
   - 上 = 正転
   - 下 = 逆転
6. **ALL STOP** ボタンで全モーター即停止

## 通信フォーマット

PC → 中継XIAO → ESP-NOW → ドローン側

パケット： `0xAA` + 4つの `int16` (リトルエンディアン)

各 `int16` は -255 ～ 255 の目標回転速度を表します。

## 注意点

- 600mAh 等の小型 LiPo では急激な電流上昇に追いつかずモーターが止まることがあるため、`airship01.ino` 内の `RAMP_STEP` / `RAMP_DELAY` で PWM 変化を緩やかに調整してください。
- 現状はブロードキャスト送信。ペアリング不要。

## 動作デモ

![飛行船実験の様子](images/WIN_20260827_15_37_14_Pro.gif)

## ハード写真 / 3D プリント部品

- `images/` : 実機のハード写真
- `3Dprint/` : 3Dプリント用のケース STL データ

## 実行ファイル

Windows 用のスタンドアロン GUI 実行ファイルもあります。

- `dist\airship_controller.exe`

Python なしで起動できます。
