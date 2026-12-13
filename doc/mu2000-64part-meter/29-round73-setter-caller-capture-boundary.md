# Round 73 — callback setterの静的追跡境界とcapture coverage

調査日: 2026-12-13  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`  
調査文書ブランチ: `docs/ai-readable-meter-docs`  
ROM listing ref: `data/split-rom-dump-0x4000`

## 1. 目的

Round 71で未解決のまま残した `0x0015251C` setter caller、entry R4生成元、slot runtime valueについて、既存資料の重複範囲を確認し、現在のdumpで証明できる範囲と追加captureが必要な範囲を分ける。

Round 69/70のROM全域xref、`0x0015405A` append caller、slot clear／invoker調査は既存結果を再利用する。新しいcallerが見つかったとは扱わない。

## 2. 既存結果の再確認と重複範囲

Round 70資料で既に確認済み:
- setter chain: `0x0015251C → 0x00153AEA → 0x001540BA`。
- `0x001540BE` delay slotの `MOV.L R4,@R2` が `long[0x01079CF0]` へentry R4を保存する。
- clear writer `0x00152848` は `long[0x01079CF0]=0`。
- invoker `0x001540EE–0x00154122` はslotをreadし、nonzeroなら `JSR @R3`。delay slotでinput byteをR4へ渡す。
- `0x0015405A` の8 callsiteとappend/reset input-byte dataflowはRound 70 §11–12で追跡済み。
- ROM listing全126 chunkのsetter target literal／隣接halfword pair／direct branch監査で静的callerは未検出。

今回、`0x00100000–0x0017FFFF` の32個の `0x4000` listing chunkを再照合したが、setter addressを指す新たなreferenceは得られなかった。この照合はRound 70の既存調査範囲と重複する確認であり、新規のcaller証拠ではない。以後、同じxref scanは繰り返さない。

## 3. Dump coverageの確認

private-data:
- `ram-dumps/README.md`, blob SHA-1: `8a4b0323271b57c0491ca9d4df2c6eb3e45ee610`
- `ram-dumps/manifest.json`, blob SHA-1: `2c68af10c466a82b63a39e83f3b6fe85c18da437`

README／manifestで確認できる範囲:
- disassembly listingのchunk群は `[0x00000000, 0x00200000)` を覆う。
- `long[0x01079CF0]` はこのlisting上限 `0x00200000` より上位にあり、listingからslotの実値は読めない。
- binary snapshotは各262,144 bytes。READMEには一部snapshotのcapture条件・address windowが未記録と明記される。
- PART+ series snapshotは状態差分解析用であり、slot address `0x01079CF0` を含むcapture windowだと確認できる資料はない。
- Round 70で整理済みの既存RAM snapshot windowは `0x00420000–0x0045FFFF`。slot `0x01079CF0` はその範囲外。

従って、現在の保存済みsnapshotからslot runtime valueを確定することはできない。これはslotがzero／nonzeroのどちらかを示す証拠ではない。

## 4. 現在の判定

| 項目 | 判定 |
|---|---|
| setter内R4 dataflow | entry R4が変更されず `[0x01079CF0]` に保存される。Round 71/70で確認済み |
| setter caller | 未確認。既存ROM／RAM listingで通常の静的callerは未検出 |
| entry R4生成元・実値 | 未確認 |
| slot clear | `0x00152848` のzero store。Round 70で確認済み |
| slot invoker | `0x001540EE–0x00154122`。Round 70で確認済み |
| slot runtime value | 未取得。現在のsnapshot coverage外 |
| C4B0登録 | 未立証。slot target identityを示すruntime evidenceなし |

「外部APIから呼ばれる」「computed dispatchで呼ばれる」は残る可能性にすぎず、現時点で確定していない。

## 5. 次に必要な一次証拠

静的listingの追加xref scanではなく、次のいずれかが必要。

1. SH-2実行時に `0x0015251C` へbreakpointを置き、entry時のPC／PR／R4／stackと直前のbranch/call sourceを記録する。
2. setter実行後の `long[0x01079CF0]` をreadし、実際の登録targetを確認する。
3. 外部/API側がsetterを呼ぶ仕様・呼出し記録があれば、その一次資料でR4の受渡しを確認する。

runtime traceでは、setter entry時R4と保存後slot値が一致するかを照合する。slot targetが `0x0010C4B0` と確認されるまでは、C4B0 callerとは判定しない。

## 6. 参照

- [Round 70 callback登録・実行経路](25-round70-callback-registration-and-object-path.md) — slot lifecycle、append caller、既存xref結果
- [Round 71 setter R4追跡](27-round71-callback-setter-r4-vbr-separation.md) — setter chain内のR4保持
- [Round 72 VBR default path](28-round72-vbr-default-vector-path.md) — 別機構であるVBR dispatch
- private-data `0x150000–0x153FFF.txt`, SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`
- private-data `0x154000–0x157FFF.txt`, SHA-1 `94dc24d5e175f51374e9c481b0a7b628c461e7f4`
