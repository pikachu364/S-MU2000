# プラグインボードの音量情報取得経路 — 現行要約

## 位置づけ

実機PLGとの通信、S-MU2000内の仮想ボード音声ピーク、本体Firmwareのパート表示値を区別するための要約。詳細な調査ラウンド、逆アセンブル根拠、ソース参照、訂正履歴は [05-plugin-board-volume-path-history.md](05-plugin-board-volume-path-history.md) に保存している。

## 1. 混同してはいけない3つの経路

1. **実機PLGとの制御通信**：MU2000 FirmwareのSCI4を介したSysEx問い合わせ・応答。ボード識別やパラメーター値取得の経路。
2. **S-MU2000仮想マルチパートボードのGUIレベル**：仮想音源のレンダリング時にdry左右ゲイン適用後のチャンネルピークを計算し、GUIへ渡す経路。
3. **本体Firmwareのパート表示値**：PLG PartAssignに関連するイベント値をFirmwareが処理し、本体パート表示配列へ格納する経路。

実機PLGから音声波形の瞬時振幅・ピーク値そのものをSCI4経由で取得する専用通信は、確認できていない。PartAssignに基づくFirmware表示値の経路が存在することは、PLGのMELI音声波形をCPUが直接測定していることを意味しない。

## 2. 仮想マルチパートボードのピーク取得

- 仮想マルチパートボードでは、音声レンダリング中にチャンネルごとのdry出力ピークを更新する。
- `board_parts()` がピーク値をGUI向け状態へコピーし、読み出しごとに内部値を減衰させる。
- Master EditorのLevel表示はこのピーク値を使う。
- OverviewのVEL表示はノートオン時のvelocity活動を別途減衰表示するもので、音声ピークとは異なる。
- 1パート型仮想ボードに、マルチパート型と同じピーク取得経路があるとは確認されていない。

## 3. PLG PartAssignから本体表示配列へのFirmware経路

- Firmwareは有効なPLG slotのPartAssignと本体part indexを照合する。
- `0x000C0B96` は入力byteを2倍にし、条件に合うslot recordの `+0x0C` wordへ書き込む。
- `0x000C0C18` はPartAssignが一致する有効slotから `+0x0C` の最大値を選ぶ。
- `0x001294E8` がvoice record情報に応じた変換を行い、16／32／64表示処理の該当経路が表示用配列へ値を格納する。
- slot `+0x0C` は周期処理で減衰する。
- `0x00132AA8` 系handlerからwriterへ渡るR6はvelocity-likeなイベントbyteである可能性があるが、上位callerでの厳密な意味は確定していない。

## 4. 現行の関連結論

- 本体Firmwareの `+0x131` meter source、64件record、mapping table、LCD lookupは [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.5～§1.8 と [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) を参照。
- S-MU2000 C++ Native／Firmware fallback meterの16要素制限は [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md) を参照。
- 音声ストリームの物理・論理経路は [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) を参照。

## 5. 現在の未解決事項

1. `0x00132AA8` 系のR5／R6の厳密なイベント上の意味と上位caller。
2. descriptor `+0x132` の全writerと設定条件。
3. PLG PartAssignに基づくイベント値と実機PLGの音声出力との関係。波形ピークを直接測定している証拠は未確認。
4. 本体表示値の製品上の単位・意味、および実機での動的な値の対応。
5. 実機PLG音声の入力レベルをCPUが直接取得する検波・ADC・状態レジスタの有無。

## 6. 詳細履歴

旧文書の全調査ラウンド、命令列の根拠、node／descriptor追跡、Native meter調査、訂正履歴は [05-plugin-board-volume-path-history.md](05-plugin-board-volume-path-history.md) を参照している。履歴内の結論・未解決事項は調査当時の状態を示す。
