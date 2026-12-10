# 16-d6-d7-distinct-lifetimes.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [16-d6-d7-distinct-lifetimes.md](./16-d6-d7-distinct-lifetimes.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# record +0xD6/+0xD7の異なるlifecycle

調査日: 2026-12-10  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
製品ソース変更: **なし**

## 結論

record `+0xD6` と `+0xD7` は、同じnode registrationで同時にincrementされるが、少なくとも一つのcleanup pathでは異なる時点でdecrementされる。従って単純な重複カウンターではなく、異なるlifecycle phaseを数えている可能性が高い。

- registration `0x0012F634): record `+0xD6/+0xD7`を両方increment、node `+0x07/+0x06`を両方set。
- partial cleanup `0x00132150): node listを走査し、node `+0x06`がnonzeroのentryで`0x0012F5FC`と`0x0012F452`を呼ぶ。`0x0012F5FC`はnode `+0x07`がsetされている場合にrecord `+0xD6`とglobal `0x0042DBC4`をdecrementし、node `+0x07`をclearする。`0x0012F452`はnodeの状態fieldをresetするが、見えている命令列ではnode `+0x06`をclearしない。
- このpartial cleanup pathは`0x0012F61C`を呼ばないため、record `+0xD7`とnode `+0x06`は残る。
- full cleanup `0x0012ED88): `0x0012F5FC`→`0x0012F61C`を順に呼び、残っている各flagに対応するcounterをdecrementしてからnode unlinkへ進む。
- `0x0012924A`のmeter source `+0x131` writerは`+0xD7)がnonzeroの場合だけ再計算する。従ってD7が残る間はmeter source更新条件も残る。

コード上の相対的なlifecycle差は確認できたが、D6/D7を製品上「key-down」「voice」「release-tail」「node allocation」などのどれに対応付けるかは未確定。以下では中立的に「短いphase counter」「node lifetime counter」と呼ぶ。

## 1. registration: 0x0012F634

`0x0012F634`はnode `+0x20`のpart record pointerを取得し、record `+0xD6`がzeroならfirst-registration helper `0x000539E4`を呼ぶ。その後、global word `0x0042DBC4`、record `+0xD6)、record `+0xD7)をincrementし、node `+0x07)と`+0x06)をsetする。

これにより、nodeが登録された時点では両lifecycle counterと両node flagが同時にactiveになる。

## 2. partial cleanup: 0x00132150

対象listing: `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`  
Git blob SHA-1: `573aa057fa790cb2969a2e49d59309809ef535b1`

`0x00132150`はrecord `+0xF0`のnode listを走査する。各nodeについてnode `+0x06`を検査し、nonzeroなら次を呼ぶ。

1. `0x0012F5FC`
2. `0x0012F452`

`0x0012F5FC`はnode `+0x07`がnonzeroのときだけrecord `+0xD6)とglobal `0x0042DBC4`をdecrementし、node `+0x07`をzeroにする。

`0x0012F452`はnode `+0x72`、`+0x0E)、`+0x89)、`+0x16)、`+0x14)等の状態をresetし、`0x0012C4E0`／`0x0012E314`を呼ぶ。確認した命令列ではnode `+0x06`をclearせず、`0x0012F61C`も呼ばない。

従ってこの経路は、node list上のentryを完全unlinkせずにD6側registrationを先に解除するpartial cleanupとして動作する構造と整合する。callerは`0x0012CF3A`（64 record loop）、`0x00130678`、`0x00130694`、`0x001321D8)、`0x00134420)、`0x001344B8)、`0x001344D0)。

## 3. full cleanup: 0x0012ED88

`0x0012ED88`は次の順で処理する。

1. `0x0012F5FC`を呼び、node `+0x07`が残っていればD6/global countをdecrement。
2. `0x0012F61C`を呼び、node `+0x06`が残っていればrecord `+0xD7)をdecrementし、node `+0x06`をclear。
3. `0x0012F5BC`でrecord `+0xF0` linked listからnodeをunlink。
4. `0x0012EC5C`など後続処理へ進む。

直接callerは、確認範囲内で次の4箇所。

- `0x0012EF2A`（`0x0012EEEA` node-list loop）
- `0x001325DA`（`0x00132590`）
- `0x00133D24`（`0x00133CDE`）
- `0x00133DCA`（`0x00133D7C`）

## 4. meter sourceとの接続

`0x0012924A`はrecord `+0xD7`をgateとしてreadする。

- D7=0ならrecord `+0x131`をzeroにする。
- D7 nonzeroならhelper、record `+0x12E)、`0x004226BE)、record `+0xF0` pointer先を使い`+0x131`を再計算する。

したがって、partial cleanupでD6だけがdecrementされD7が残る場合、meter sourceの更新gateも残る。これがrelease中のnodeや別種のnode状態を表す可能性はあるが、実演奏中traceなしに意味を断定しない。

## 5. 重要な未解決事項

1. D6 zero→nonzero時にだけ呼ばれる`0x000539E4`が何を開始／登録するか。
2. D6がzeroになった時にfirst-registration helperの対になるfinal-release helperがあるか。
3. `0x0012F452`がnode`+0x06`を間接的に変更する他helperがあるか（今回見た直接命令列では変更なし）。
4. D7 zero→nonzero／nonzero→zeroの境界で`+0x131`がどう変化するか。
5. 実演奏中のnode list、node flags、record D6/D7、global counter、record +0x131の時系列。

製品ソースは変更しない。
