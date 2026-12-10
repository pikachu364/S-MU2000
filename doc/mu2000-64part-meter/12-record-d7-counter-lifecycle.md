# 64件part recordの+0xD7 counter lifecycle — 現行要約

## 位置づけ

record `+0xD7` とnode lifecycle、meter source `+0x131` gateの関係を整理する。詳細は [12-record-d7-counter-lifecycle-history.md](12-record-d7-counter-lifecycle-history.md)。

## 1. 確認済みの更新経路

- node poolは `0x00424364` 基点、128 slot、stride `0x94`。
- node `+0x20` はpart record pointerとして使われる。
- part recordは `0x00428D64` 基点、64件、stride `0x134`。
- `0x0012F634` はregistration時にrecord `+0xD6/+0xD7` をincrementし、node `+0x07/+0x06` をsetする。
- `0x0012F61C` はnode `+0x06` がnonzeroの場合にrecord `+0xD7` をdecrementし、node flagをclearする。
- 対応する `0x0012F5FC` はnode `+0x07` を条件にrecord `+0xD6` とglobal word `0x0042DBC4` をdecrementする。
- `0x0012924A` は `+0xD7` がzeroの場合に `+0x131` をclearし、nonzeroの場合に再計算する。

## 2. 解釈上の留保

`+0xD7` はnode lifecycleに対応するcount／reference-count-like fieldと判断できる。ただし何を数えるかという製品上の意味は未確定。6件のPART+ snapshotですべてzeroだったことは、実演奏中の短時間counter値を否定しない。

## 3. 現在の未解決事項

1. `+0xD7` が表す製品上の対象。
2. `0x0012F634`／`0x0012F61C` の全callerとhelper `0x000539E4` の副作用。
3. 実演奏中のnode flags、D6／D7、`+0x131` の時系列。
4. `+0xD7` の全writer／reader網羅性。

## 4. 詳細履歴

各routineの命令列、snapshot照合、当時の次の調査は [12-record-d7-counter-lifecycle-history.md](12-record-d7-counter-lifecycle-history.md) を参照。
