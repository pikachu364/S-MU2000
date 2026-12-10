# 14-counter-reset-and-first-registration.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [14-counter-reset-and-first-registration.md](./14-counter-reset-and-first-registration.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# record counter resetとfirst-registration helper

調査日: 2026-12-10  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
製品ソース変更: **なし**

## 結論

`+0xD6` と `+0xD7` のcounter lifecycleをもう一段整理できた。

- `0x0012F634` はnode registrationごとにglobal word `0x0042DBC4)、record `+0xD6)、record `+0xD7` をそれぞれincrementする。
- `0x0012F5FC` はnode `+0x07` がsetされている場合、global word `0x0042DBC4) とrecord `+0xD6` をdecrementし、node flagをclearする。
- 従って `0x0042DBC4` はrecord `+0xD6` の全part合計を表すglobal countと整合する。これはincrement/decrement対からの結論であり、実機traceでの整合性は未検証。
- `0x0012F634` はrecord `+0xD6` がzeroの時だけ `0x000539E4` を呼び、その後にcounterをincrementする。つまりこのhelperは少なくともper-record `+0xD6` のzero→nonzero transitionで呼ばれる。
- `0x000539E4` は `0x00048974` を呼び、同じrecord `+0xEC` byteを引き継いで `0x00048094` へtail-jumpする。helper chainの副作用の正確な意味は未確定。
- initializer `0x00132950` は64 recordと128 node poolを初期化し、global word `0x0042DBC4` をzeroにする。
- 6 RAM snapshotではglobal word、record `+0xD6/+0xD7)、node `+0x06/+0x07` はすべてzero。

## 1. registration/de-registrationとglobal count

`0x0012F634`:

1. record pointer = `long[node + 0x20]`。
2. record `+0xD6` をread。
3. `+0xD6 == 0` の場合のみhelper `0x000539E4` を呼ぶ。引数はrecord `+0xEC` byte。
4. global word `0x0042DBC4` をincrement。
5. record `+0xD6)をincrement。
6. record `+0xD7)をincrement。
7. node `+0x07)と`+0x06)を1にする。

`0x0012F5FC`:

1. node `+0x07` がzeroならreturn。
2. node `+0x20`からrecord pointerを取得。
3. global word `0x0042DBC4`をdecrement。
4. record `+0xD6`をdecrement。
5. node `+0x07`をzeroにする。

従ってglobal wordと各record `+0xD6`は、同じregistration/de-registration eventで増減する。global wordは各record `+0xD6`のaggregate counterとして動作する設計と整合する。global counterがoverflowしないことや、他writerが存在しないことは別途確認が必要。

`0x0012F61C`はnode `+0x06`を条件にrecord `+0xD7`をdecrementし、node flagをclearする。`+0xD7`にはglobal aggregateの対応処理が見つかっていない。

## 2. first-registration helper chain

`0x0012F634`は `+0xD6)がzeroの場合にだけ `0x000539E4` を呼ぶ。helperへ渡される値は `byte[record + 0xEC]`。

`0x000539E4`（listing `0x050000-0x053FFF`）の命令列:

- `0x000539E8`: `0x00048974` を呼ぶ。
- `0x000539EA`でR4をstackへ保存し、`0x000539EE`でhelper callのdelay slotにR4を復元。
- `0x000539F0`でもR4を復元し、`0x000539F4`で `0x00048094` をload。
- `0x000539F6`で `0x00048094` へtail-jump。

これは2段のhelper sequenceを示す。呼び出し先 `0x00048974` と `0x00048094` は別途part／voice stateを参照する処理を含むが、ここでは製品上の効果を断定しない。record `+0xEC`がpart indexそのものかどうかも、field semanticsの追加照合が必要。

## 3. initializer: 0x00132950

対象listing: `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`  
Git blob SHA-1: `573aa057fa790cb2969a2e49d59309809ef535b1`

`0x00132950`は初期化routineで、次のloopを実行する。

1. `0x00428D64`をbase、stride `0x0134`として64 recordを走査し、各recordに対して `0x001319EC` を呼ぶ。
2. `0x00424364`をbase、stride `0x0094`として128 nodeを走査し、各nodeに対して `0x001329BA` を呼ぶ。
3. global word `0x0042DBC4`へzeroをstoreする。

`0x001329BA`はnode fieldを初期化し、node `+0x07)／`+0x06`をzeroにする。`0x001319EC`はrecord初期化処理であるが、ここで示した命令範囲だけでは`+0xD6/+0xD7`を直接clearするstoreを確認できていない。6 RAM snapshotでのzero値とは整合するものの、record initializer内の間接helperも含む完全なfield writer監査は未完了。

## 4. 6 RAM snapshot

各snapshotはRAM base `0x00400000)、size `0x40000)。global word `0x0042DBC4`はsnapshot offset `0x2DBC4`。record 0の`+0xD6/+0xD7`はoffset `0x28D64+0xD6/+0xD7)。node 0の`+0x06/+0x07`はoffset `0x24364+6/+7`。

| Snapshot | global `0x0042DBC4` | record 0 `+D6/+D7` | node 0 `+6/+7` |
|---|---:|---|---|
| `baseline-before-part-00.bin` | `0x0000` | `00 / 00` | `00 / 00` |
| `after-part-plus-16.bin` | `0x0000` | `00 / 00` | `00 / 00` |
| `after-part-plus-32.bin` | `0x0000` | `00 / 00` | `00 / 00` |
| `after-part-plus-48.bin` | `0x0000` | `00 / 00` | `00 / 00` |
| `after-part-plus-64.bin` | `0x0000` | `00 / 00` | `00 / 00` |
| `after-part-plus-65.bin` | `0x0000` | `00 / 00` | `00 / 00` |

加えて、既存の全64 record／全128 node走査では、6 snapshotすべてでrecord `+0xD6/+0xD7`とnode `+0x06/+0x07`のnonzero数がzeroだった。これらはPART+後の静止snapshotであり、演奏中の短時間counter値を否定しない。

## 5. 次の調査

1. `0x00048974`／`0x00048094` の上位処理とデータ構造を追い、first-registration helperの効果を特定する。
2. `0x001319EC`とそのhelperがrecord `+0xD6/+0xD7`をどう初期化するか確認する。
3. global word `0x0042DBC4`の全writer/readerを調べ、`sum(record[0..63].+0xD6)`との関係を確認する。
4. 実演奏中traceでglobal count、record `+0xD6/+0xD7`、node flagsを同時取得する。
5. `0x001F528C` mapping table raw bytesの取得を継続する。

製品ソースは変更しない。
