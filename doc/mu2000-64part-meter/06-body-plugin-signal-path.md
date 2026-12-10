# 本体・プラグインボード間の信号経路 — 現行要約

## 位置づけ

MU2000本体とPLGボード間の制御通信、演奏MIDI、音声ストリームを分離して扱う。詳細図・根拠ファイル・調査時の補足は [06-body-plugin-signal-path-history.md](06-body-plugin-signal-path-history.md) に保存している。

## 1. 確認済みの3経路

1. **制御・設定通信**：SH7043のSCI4を使うMIDI形式SysEx。ボード識別、パラメーター問い合わせ、設定変更など。
2. **演奏MIDI**：MIDI IN A等からボードへ届くノート／CCと、本体が生成して送る演奏データ。SCI4のSysEx制御経路とは別に扱う。
3. **音声**：SWP30スレーブのMELO出力からPLGへ送り、PLGの音声出力をSWP30スレーブのMELI入力へ戻す経路。MAMEのMU2000接続定義でスロット対応を確認できる。

SCI4の送受信ログだけではPLG音声入出力は観測できない。PartAssignに基づくFirmware表示値の経路は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) を参照し、音声ストリームそのものと混同しない。

## 2. 根拠の性質

本資料はサービスマニュアル由来の既存メモ、MAME機器接続定義、S-MU2000実装を照合した論理経路図であり、実機基板の全ネットを実測した回路図ではない。

## 3. 現在の未確認事項

- 実機基板上のPLG音声信号の電気的形式・クロック・ピン単位の波形。
- PLGコネクター出力の左右／モノラル扱いの実信号仕様。
- MELI入力からSWP30の各MEG／DACまでの全ルーティング係数・分岐。
- PLGのMELI音声振幅そのものが本体FirmwareのLCD meterへ反映されるか。PartAssign由来イベント値の経路があることは、音声波形の直接測定を意味しない。
- PLG音声入力レベルをCPUが直接取得する検波・ADC・状態レジスタの有無。

## 4. 詳細履歴

旧文書の全体構成図、各経路の照合、参照ファイル一覧、追加確認は [06-body-plugin-signal-path-history.md](06-body-plugin-signal-path-history.md) を参照。
