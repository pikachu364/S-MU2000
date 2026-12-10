# B側Native音量経路 — 現行要約

## 位置づけ

固定ソースcommit `4032712f56184d795e8d739036dd6b4915d524ab` におけるB側Native／Firmware fallback meterの境界を整理する。詳細は [10-native-b-side-meter-path-history.md](10-native-b-side-meter-path-history.md)。

## 1. 確認済みの原因

通常割当でB入力が内部part index 16～31へ解決される場合、Native発音経路とFirmware fallback経路の両方でmeter値の保持・集計が16要素に制限される。

- Native受理Note OnはNative event queueへ進み、後段の `fill_meter(dst, 16)` がpart 16以上を集計対象から除外する。
- Firmware fallbackでは `m_fw_meter[part]` 更新条件が `part < 16`。
- `m_meter_lv[16]`、`m_meter_smooth[16]` と `draw_meter()` の参照範囲も0～15。
- 従って集計条件だけを64へ広げても、保持・平滑化・描画の各境界が残る。

B入力という名称だけで内部indexを断定せず、実行時receive-channel assignmentと `rcv_part()` の戻り値を確認する。

## 2. 変更範囲の検討事項（未実装）

Native集計、Firmware fallback保持、平滑化配列、論理part indexからLCD cellへの写像を一体で設計する必要がある。製品ソースはこの調査では変更していない。

## 3. 現在の未解決事項

- 実機RAM上のreceive-channel assignmentとテスト時のpart index。
- 32／64 modeでの論理part→LCD cell mappingとFirmware描画所有権。
- ROM側表示値とC++ Native meter値を接続するか、C++側で独自描画するか。
- B/C/D各入力のNative受理・Firmware fallbackを含む実機照合。

## 4. 詳細履歴

固定blob、関数位置、集計・平滑化・描画の根拠は [10-native-b-side-meter-path-history.md](10-native-b-side-meter-path-history.md) を参照。
