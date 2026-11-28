# v1.5.0 歩数計・スクロール 検証記録

2026-09-27。現在の作業フォルダー内 `stopwatch-utilities` が実装・ビルド対象。元の「ドル円リアルタイム」リポジトリは変更していない。天気・Paradise等の既存未コミット変更を含むソースをコピーし、今回の差分を `steps-v1.5.0.patch` に保存した。

- PlatformIO m5stack-stopwatch ビルド成功。RAM 53,184 bytes、Flash 1,751,809 bytes。既存の水槽描画に非推奨API警告が1件。
- steps / logic / motion / medaka_physics のホストテストがすべて成功（AddressSanitizer / UndefinedBehaviorSanitizer付き）。
- 歩数: 静止ノイズ、単発の揺れ、連続歩行、3軸の姿勢、振動、millis周回、不正値、上限、リセット、離れた短い歩行を確認。
- 一覧: 全表示位置のタップ座標、行間、画面外、末尾から先頭への選択、上下端スクロールを確認。
- 実歩行精度、歩数保存・再起動、タッチの実操作、電池持続時間は未検証。

元ソースの所在はローカル履歴でも確認した。provider: codex、ctx session: 2b77c2a0-6b67-79c1-a978-490e15d86856、event: 56c0084f-4fd9-72a7-9d9b-e43f55e98a68、provider session: 01a0bc92-affe-7643-bdae-394e78e6f819。現在の実ファイルを優先して実装。

## USB書き込み・起動確認

v1.5.0を `/dev/cu.usbmodem1301`（MAC 28:84:85:43:b2:dc）へ転送。全領域の `Hash of data verified` とPlatformIO SUCCESSを確認。転送後のUSB状態問い合わせで `version=1.5.0` の応答を6回取得。`screen=fx`、`steps=0 steps_saved=0`、為替API HTTP 200 / status 0を確認した。歩数画面の操作・実歩行の計数は未確認。

## v1.6.0 ポケット向け適応判定

[研究・詳細検証](steps-algorithm.md)を参照。ASan/UBSan付き歩数テストとPlatformIOビルド成功。RAM 53,200 bytes、Flash 1,753,169 bytes。既存水槽描画の非推奨API警告1件。上のUSB起動確認はv1.5.0の記録。

### v1.6.0 USB転送・起動確認

2026-09-27、USB /dev/cu.usbmodem1301（MAC 28:84:85:43:b2:dc）へ書き込み成功。全転送領域でハッシュ照合成功。起動後のUSB問い合わせで version=1.6.0、step_gate=0.035、step_sensitivity=1（NORMAL）の応答を複数回確認。為替APIも HTTP 200 / status 0。実歩行精度・感度変更と保存復元の実操作は未確認。
