# 17-d7-d6-cleanup-selection.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [17-d7-d6-cleanup-selection.md](./17-d7-d6-cleanup-selection.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# D7>D6判定からnode cleanupへ進む経路

調査日: 2026-12-10  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
製品ソース変更: **なし**

## 結論

`0x0012F0EE`のD7/D6比較は、counterの単純な参照ではなく、recordに残るnodeを選び、node cleanupへ接続するmaintenance pathの入口である。

- 64 recordをindex 63→0で走査し、各recordの`+0xD7`と`+0xD6`を比較する。
- `D7 > D6`の場合、`0x0012EFB8`へrecord indexを渡す。
- `0x0012EFB8`は対象recordの`+0xF0` node listを走査し、nodeの`+0x8F`、`+0x06`、`+0x07`等を条件に候補を選ぶ。内部で`0x0012EF4E`を呼ぶ。
- `0x0012F0EE`の結果がnonnegativeなら、caller `0x0012EECC`は`0x0012EEEA`へ渡す。`0x0012EEEA`はnode poolをたどり、`0x0012F452`とfull cleanup `0x0012ED88`を呼ぶ。
- `0x0012ED88`は残存するD6/D7 flagをそれぞれ解除し、nodeをrecord listからunlinkする。

これは、partial cleanupでD6だけが先に解除され、D7/node lifetimeが残る状態を後続のcleanup処理が回収する構造と整合する。したがって「D6は短いphase、D7はnode lifetime」というRound 54の解釈を強く補強する。ただし、D6/D7を製品上のkey-down／voice／release-tail等へ対応付ける根拠にはまだならない。

## 1. D7/D6比較: 0x0012F0EE

対象listing: `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`

- `0x0012F0EE`はR14を63から開始し、record base `0x0042D930`（64件配列の末尾record）からstride `0x134`で逆走査する。
- record `+0xD7`を読み、続けて`+0xD6`を読む。
- `0x0012F118`の比較はD7がD6より大きい場合に`0x0012EFB8`を呼ぶ条件となる。
- `0x0012EFB8`の戻り値を候補として比較し、走査後に選択結果を返す。選択順・tie-breakの製品上の意味は未確定。

## 2. record node listからの候補選択: 0x0012EFB8

`0x0012EFB8`は引数record indexから`0x00428D64 + index*0x134`を計算する。

1. record `+0xF0`をheadとするnode listを走査し、各nodeの`+0x8F`をzero clearする。
2. 同じrecord node listを再走査する。
3. node `+0x8F`、`+0x06`、`+0x07`を条件判定し、対象候補について`0x0012EF4E`を呼ぶ。
4. `0x0012EF4E`はnode `+0x83`／`+0x84`を使ってnode pool内の関連entryをたどり、`+0x8F`をmarkしながら`+0x73`を参照する。

`+0x73`等の製品上の意味、候補選択の優先順位、`+0x8F`の意味は未確定。ここでは「cleanup候補の選択・mark処理」とだけ扱う。

## 3. cleanup caller: 0x0012EECC / 0x0012EEEA

- `0x0012EECC`は`0x0012F0EE`の戻り値を検査し、nonnegativeの場合に`0x0012EEEA`を呼ぶ。
- `0x0012EEEA`はnode pool base `0x00424364`、stride `0x94`を使ってnode entryをたどる。
- nodeの`+0x83`等を使うloop内で`0x0012F452`を呼び、その後`0x0012ED88`でfull cleanupする。
- `0x0012ED88`は`0x0012F5FC`→`0x0012F61C`を呼び、node `+0x07/+0x06`が残っていればD6/global counterとD7をdecrementしてからunlinkする。

`0x0012F452`の戻り値とnode-chain traversalの完全な製品上の意味は未確定。上記は命令列上のcall sequenceと参照fieldに限定した記述である。

## 4. D6/D7 lifecycleへの含意

Round 54で確認したpartial cleanup `0x00132150`は、`0x0012F5FC`でD6/node+7を解除し、`0x0012F61C`を通らずに`0x0012F452`へ進む。一方、今回のD7>D6 sweepは、record node listから候補を選んでfull cleanup `0x0012ED88`へ接続する。

したがって、D7>D6は「D6 phaseが減った後もD7 lifetimeが残っているrecord」をcleanup対象として扱う条件である可能性が高い。D7が残っている間は`0x0012924A`の`+0x131` writer gateもnonzeroのままになり得る。

ただし、D7>D6が発生する実演奏中の時系列はまだ取得していない。6 RAM snapshotは全counter zeroの保存状態であり、このmaintenance branchの実動作を示すものではない。

## 5. 未解決事項

1. `0x0012EFB8`／`0x0012EF4E`の候補選択条件と戻り値の厳密な意味。
2. node `+0x73`、`+0x83`、`+0x84)、`+0x8F`の構造的・製品上の意味。
3. D7>D6が発生する実演奏中のrecord／node状態と、cleanup sweepの実行頻度。
4. sweep後にD7がzeroへ移る時点と、record `+0x131`のclear timing。
5. record `+0xD6/+0xD7`の初期化元、およびROM全域でのcounter writer/reader網羅。

製品ソースは変更しない。
