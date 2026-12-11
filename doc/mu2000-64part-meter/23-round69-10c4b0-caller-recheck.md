# Round 69 — 0x0010C4B0 caller再照合メモ

調査日: 2026-12-12  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
ROM listing ref: `data/split-rom-dump-0x4000`

## 目的

既存のRound 69調査（[22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.21）を重複実施しないよう、caller監査の既存範囲と今回再照合したentry境界を整理する。

## 既存調査との重複確認

既存§10.21.1～10.21.5で、次を確認済み。

- ROM listing `[0x000000,0x1F6000)` のabsolute 32-bit literal、隣接halfword pointer候補、direct BSR/BRA targetから `0x0010C4B0` へのedgeは未検出。
- 低位側BRAF tableをdecodeし、`0x0010C4B0` へ到達するentryは未検出。
- BSRF/BRAFの固定relative-offset候補照合でもcaller edgeは確認されていない。ただし高位側はchunkをまたぐtable照合が限定的。
- 保存RAM snapshot 11点ではabsolute pointer `00 10 C4 B0`、候補offset `C4 B0`／`04 B0`／`B0 C4` の一致なし。
- register-indirect `JSR/JMP @Rn`、実コードBSRFのRn def-use、runtime RAM callback slotは未完了。

## 今回のlisting再照合

対象:
- private-data: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x10C000-0x10FFFF.txt`
- blob SHA-1: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`

確認内容:

1. `0x0010C49A` は `RTS`。直前routineから `0x0010C4B0` へ通常のfall-throughで入る構造ではない。
2. `0x0010C4B0` は独立entryとしてprologueを開始する。
3. entry内で確認できるJSRは `0x0010C4E4` → `0x00137524`。これはhelper呼出であり、`0x0010C4B0` 自身のcallerではない。
4. 近傍 `0x0010C730` のBRAF table（base `0x0010C738`）は別dispatch。既存§10.21.1でdecode済みのbranch先は `0x0010C7D4`～`0x0010C9B8` であり、`0x0010C4B0` へのedgeはない。

## 判定

今回、新しい上位callerは発見していない。既存のnegative xref結果を越えてcaller不存在と結論してはならない。

`0x0010C4B0` のR4はbyte入力（下位7 bitをindex化）であり、caller側で生成される値である。上位caller、R4 byte生成元、dispatch sourceは未確定。

## 次の作業

- 実コードの `JSR @Rn`／`JMP @Rn`／`BSRF Rn` siteを対象に、target registerのdef-useをtable readerまで逆追跡する。
- table／callback slotのwriter・登録元を特定し、runtime値またはsnapshotで照合する。
- caller edgeが接続するまでR4の生成元や製品上のevent意味を推定しない。
- `0x00113244` wrapperとの実行時順序は別課題として扱い、同一イベントと仮定しない。

## 参照

- [ACTIVE-TASK.md](ACTIVE-TASK.md)
- [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)
- [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.20–10.21
- private-data listing SHA-1: `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`
