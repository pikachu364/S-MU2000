# D7>D6判定からnode cleanupへ進む経路 — 現行要約

## 位置づけ

D7／D6比較を起点とするrecord候補選択とnode cleanup経路を整理する。詳細なfield参照・命令列・snapshot上の留保は [17-d7-d6-cleanup-selection-history.md](17-d7-d6-cleanup-selection-history.md)。

## 1. 確認済みの処理構造

- `0x0012F0EE` は64件recordをindex 63から0へ走査し、D7とD6を比較する。
- D7>D6の場合、`0x0012EFB8` へrecord indexを渡す。
- `0x0012EFB8` は対象recordの `+0xF0` node listを走査し、node fieldを条件にcleanup候補を選ぶ。内部で `0x0012EF4E` を呼ぶ。
- `0x0012F0EE` の結果を受けた `0x0012EECC` は、条件成立時に `0x0012EEEA` へ渡す。
- `0x0012EEEA` はnode poolをたどり、`0x0012F452` とfull cleanup `0x0012ED88` を呼ぶ。
- full cleanupは残存するD6／D7 flagに対応するcounterを解除し、nodeをrecord listからunlinkする。

## 2. 解釈上の留保

このsweepは、partial cleanup後にD7／node lifetimeが残るrecordを後続cleanup対象として扱う構造と整合する。ただし、D7>D6が発生する実演奏中の時系列は未取得。6 snapshotは保存時点ですべてcounter zeroであり、maintenance branchの実動作を示すものではない。

## 3. 現在の未解決事項

1. `0x0012EFB8`／`0x0012EF4E` の候補選択条件、戻り値、tie-breakの意味。
2. node `+0x73`、`+0x83`、`+0x84`、`+0x8F` の構造的・製品上の意味。
3. D7>D6が発生する実演奏中のrecord／node状態とsweep実行頻度。
4. sweep後にD7がzeroになる時点とrecord `+0x131` のclear timing。
5. D6／D7の初期化元とROM全域でのwriter／reader網羅性。

## 4. 詳細履歴

候補選択、cleanup caller、fieldの追跡、snapshotの限界、当時の次の調査は [17-d7-d6-cleanup-selection-history.md](17-d7-d6-cleanup-selection-history.md) を参照。
