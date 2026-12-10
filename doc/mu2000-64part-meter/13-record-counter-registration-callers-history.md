# 13-record-counter-registration-callers.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [13-record-counter-registration-callers.md](./13-record-counter-registration-callers.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# record +0xD7/+0xD6 counter registrationのcaller

調査日: 2026-12-10  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
製品ソース変更: **なし**

## 結論

`0x0012F634` の呼び出し元をROM listing上で3箇所確認した。3箇所ともnodeを初期化・構成した後に `0x0012F634` へtail-jumpし、node pointerをR4で渡す。

- `0x00132538` のnode構成処理末尾 `0x00132584`。
- `0x00132DBC` のnode構成処理末尾 `0x00132E0C`。
- `0x00133B68` のnode構成処理末尾 `0x00133BA8`。

3 callsiteとも呼び出し直前にnodeの各fieldを設定し、共通の `0x0012F634` に登録処理を委譲する。従って `+0xD7` は単なる静的part設定値ではなく、part recordを参照するnodeを登録するときに増加し、node解除時に減少するcounterであることが強く裏付けられた。

ただし `+0xD6` も同時にincrementされ、別のnode flag `+0x07` と対になっている。両counterの役割差、および各node種別の正確な製品上の意味は未確定。 `+0xD7` が何を数えるかを「発音中note数」などと断定しない。

## 1. 共通registration routine: 0x0012F634

対象listing: `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`  
Git blob SHA-1: `12a0f92143a025d22c5ceae5f0bbbebe332a106e`

routine入口のR4はnode pointer。routineは `long[node + 0x20]` をpart record pointerとしてR14に読み込む。

処理:

1. `byte[record + 0xD6]` がzeroならhelper `0x000539E4` を呼ぶ。helperにはrecord `+0xEC` のbyteを渡す。これは `+0xD6` がzeroからnonzeroへ移る最初のregistrationでのみ実行される。
2. global word `0x0042DBC4` をincrement。
3. record `+0xD6` をincrement。
4. record `+0xD7` をincrement。
5. node `+0x07` とnode `+0x06` をそれぞれ1にする。

したがってrecord `+0xD6` と `+0xD7` は、node `+0x07`／`+0x06` flagsに対応する2つのcounterであり、registration時に両方増加する。de-registration側の `0x0012F5FC`／`0x0012F61C` はそれぞれ対応flagが立っている場合にcounterを減らし、flagをclearする。

## 2. callsite A: 0x00132584

対象listing: `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`  
Git blob SHA-1: `573aa057fa790cb2969a2e49d59309809ef535b1`

- node構成routineは `0x00132538`。
- `0x00132538` はR5をnode pointerとしてR14に保持し、node fields `+0x80)、`+0x81)、`+0x82)、`+0x85)、`+0xED)等を設定する。
- helper `0x0012F29C` をnode pointerで呼ぶ。
- 最後に `0x0012F634` のaddressをliteral pool `0x00132624` からロードし、`0x0013258C` でtail-jumpする。R4にはnode pointer R14が渡る。

このcallerはnodeのfield setup後にcounter registrationを行う直接例である。呼び出し元の上位routineは `0x001322CC` から始まる処理系列であり、複数のnode構成・voice関連処理を含む。個別fieldの意味は未確定。

## 3. callsite B: 0x00132E0C

- node構成routineは `0x00132DBC`。
- node pointerはR5からR14へ保持される。
- `0x0013383E` を呼び、node fields `+0x80)、`+0x81)、`+0x82)、`+0x85)、`+0x88)等を設定する。
- `0x0012F34C` をnode pointerで呼ぶ。
- literal pool `0x00132E30` の `0x0012F634` へ `0x00132E16` でtail-jumpする。R4にはnode pointer R14が渡る。

このcallsiteもnode field setup後のregistrationである。callerが扱うsource objectとnode fieldの製品上の意味は未確定。

## 4. callsite C: 0x00133BA8

- node構成routineは `0x00133B68)。
- 上位の `0x001339E4` routine内で複数nodeを構成するloopから呼ばれる。
- `0x00133B68` は `0x0013383E` helperを呼び、node fields `+0x80)、`+0x81)、`+0x82)、`+0x85)等を設定する。
- `0x0012F34C` をnode pointerで呼ぶ。
- literal pool `0x00133C64` の `0x0012F634` へ `0x00133BB2` でtail-jumpする。R4にはnode pointer R14が渡る。

このcallerは複数nodeを作成するloop内からregistration routineを呼ぶ例である。

## 5. de-registrationとの対

`0x0012F634` registrationは次の対を形成する。

| registration | node flag | record counter | de-registration |
|---|---|---|---|
| `0x0012F634` | node `+0x07 = 1` | record `+0xD6 += 1` | `0x0012F5FC` |
| `0x0012F634` | node `+0x06 = 1` | record `+0xD7 += 1` | `0x0012F61C` |

`0x0012ED88` はこの2つのde-registration routineを続けて呼び、その後node unlink処理へ進む。別のnode cleanup pathにも同じcounter decrement routineが現れる。

`0x0012924A` はrecord `+0xD7` をmeter source `+0x131` のgateとして使う。従ってmeter sourceは、少なくともこのwriterにおいて、`+0x06` flagに対応するregistration countがゼロでないときだけ再計算される。

## 6. xref scan範囲と限界

ROM listing chunksを対象に、`0x0012F634` の直接参照をscanした。今回3 direct callsiteを確認した範囲:

- `0x00100000-0x00147FFF` 内の該当chunk群。
- node subsystem本体 `0x0012C000-0x0012FFFF)。
- `0x00130000-0x0013FFFF)。
- `0x00100000-0x00117FFF)、`0x00118000-0x0012BFFF)、`0x00140000-0x00147FFF) の該当chunk群では追加の直接参照を検出しなかった。

これはROM全域の完全なxrefs databaseではない。未scan領域、indirect call、function pointer table経由の参照が残る可能性がある。従って「ROM内にcallerは3箇所だけ」とは結論しない。

## 7. 次の調査

1. `0x00132538`、`0x00132DBC`、`0x00133B68` の上位callerと入力objectを追い、node種別とpart record pointerの由来を特定する。
2. `0x0012F634` が `+0xD6` zero時に呼ぶ `0x000539E4` とglobal word `0x0042DBC4` の役割を調べる。
3. `+0xD6` と `+0xD7` の役割差を、全registration/de-registration pathと実演奏中traceで検証する。
4. 実演奏中に `+0xD7` が増加し、`+0x131` が更新されるかを観測する。
5. mapping table `0x001F528C` のraw bytes取得を継続する。

製品ソースは変更しない。
