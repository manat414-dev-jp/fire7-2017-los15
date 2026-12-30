---
description: Project hard rules for Fire 7 2017 (austin) LineageOS 15.1 bring-up.
---

# プロジェクトルール (`fire7-2017-los15`)

## 1. プロプライエタリバイナリのネット取得禁止（絶対遵守）
- **何があっても、プロプライエタリバイナリ（`.so`, `.bin`, `.fw`, `.img`, `.ko`, ファームウェア, HALバイナリ等）や `proprietary_vendor_*` リポジトリをインターネットから絶対にダウンロード・クローン・取得しないこと。**
- すべてのプロプライエタリファイルは、ローカルにある公式ファームウェア（`update-kindle-Fire_7_7th_Gen-55.6.5.9_user_659664620.bin`）またはユーザーの実機からのみ `extract-files.sh` で抽出すること。
- `vendor/` や抽出したバイナリ・公式ファーム展開物（`extracted/`）は絶対に Git にコミットしないこと。

## 2. ビルド・デバイス固有ルール
- `austin` (MT8127) のカーネルビルドには **GCC 4.8 (`arm-eabi-4.8`)** を使用すること（GCC 4.9 以降は起動初期にリセットする）。
- `amonet` アンロック済み実機へは生 `boot.img` を `dd` / `fastboot` で書き込まず、**必ず TWRP 経由**で zip を焼くこと。
- `boot.img` は MTK 512 B ヘッダなしの標準 `ANDROID!` v0 形式を維持すること。
- ビルド・`repo sync` は必ず WSL2 の ext4 上（例：`~/los15`）で行い、`/mnt/c/` の NTFS 上では行わないこと。
