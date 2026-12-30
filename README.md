# Fire 7 (7th Gen, 2017 / `austin`) — LineageOS 15.1 Bring-up (WIP)

Amazon Fire 7 7th Gen (2017, codename `austin`, MediaTek MT8127 32-bit) 向けの LineageOS 15.1 (Android 8.1) 移植作業リポジトリ（現時点のスナップショット）。

> **注意**: 本リポジトリには公式ファームウェアから抽出したプロプライエタリバイナリや `.bin` / `.img` / `.so` は一切含まれていません。プロプライエタリファイルはユーザー自身がローカルの公式ファームウェア（`55.6.5.9`）から `extract-files.sh` で抽出する前提です。

## 構成

- `device/amazon/mt8127-common/` — MT8127 32-bit 非Treble 共通デバイスツリー（LOS 15.1 向け）
- `device/amazon/austin/` — Fire 7 2017 (`austin`) デバイスツリー（LOS 15.1 向け）
- `kernel_out/` — `Yanny57/kernel_amazon_mt8127-common` (`lineage-18.1`, Linux `3.10.108+`) 向けパッチ4本、`lineage_austin_defconfig`、および AOSP `arm-eabi-4.8`（GCC 4.8）でビルドした `zImage`（`3,931,768` B）
- `analysis/` — 公式ファーム `55.6.5.9` 解析レポート・既存ツリー調査・カーネルビルド記録・デバイスツリー変更点
  - `stock_report.md` / `stock_blobs.txt`
  - `upstream_report.md`
  - `kernel_build.md`
  - `dt_delta.md`

## ステータス

- カーネル単体: `zImage` ビルド成功（エラー 0、Mali API 401 / LCM 6種 / タッチ `goodix_967` / カメラ 4種 / `MT6627` 一致）
- デバイスツリー: XML / シェルスクリプト / `proprietary-files.txt`（160件全件一致）/ `libshims` 構文チェック済み
- 未検証（フルの LineageOS 15.1 ソースツリーでのビルド・実機テスト待ち）:
  - `sepolicy/` の `neverallow` コンパイル
  - `libshims/` と LOS 15.1 側の厳密なシンボル/ABI 一致
  - `wifi_hal/`・`wpa_supplicant_8_lib/` のヘッダ差分
  - `/system` (1200 MiB) 収容サイズ
  - 実機での HWC1→HWC2 / ColorFade・`audio@2.0`・カメラ HAL1・OMX エンコーダ・keymaster/gatekeeper・NVRAM 初期化

## ローカルからの blob 抽出方法

LineageOS 15.1 ソースツリーに `device/amazon/mt8127-common` と `device/amazon/austin` を配置後、ローカルの公式ファーム `.bin` を指定して実行してください。

```bash
./device/amazon/mt8127-common/extract-files.sh /path/to/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin
./device/amazon/austin/extract-files.sh /path/to/update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin
```

## 書き込み時の注意

`amonet` アンロック済み Fire 7 では、生 `boot.img` を `dd` / `fastboot` で書き込まず、必ず **TWRP 経由**で zip を焼いてください。
