# Round 71 — callback setter R4追跡とVBR dispatch分離

調査日: 2026-12-13  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
調査文書ブランチ: `docs/ai-readable-meter-docs`  
ROM listing ref: `data/split-rom-dump-0x4000`

## 目的と重複回避

Round 70の全126 ROM chunkに対する `0x0015251C` xref監査、`0x0010C4B0` caller監査、既知VBR opcode監査は再実施しない。既存結果を前提に、setter chain内のR4保持、setter近傍で誤認されやすいliteral、VBR dispatchとRAM callback slotの役割を個別に照合する。

## 1. Setter chainとR4 dataflow

根拠listing:  
`ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x150000-0x153FFF.txt`  
Git blob SHA-1: `99afc4e07ad787999596bf345ce297ba8a32107d`

確認した命令:
- `0x0015251C`: PC-relative literal `0x00153AEA` をR3へloadし、`JMP @R3`。
- `0x00153AEA`: PC-relative literal `0x001540BA` をR3へloadし、`JMP @R3`。
- `0x001540BA`: `0x01079CF0` をR2へload。
- `0x001540BC`: `RTS`。delay slot `0x001540BE` で `MOV.L R4,@R2` が実行される。

このchainではR4を定義・変換する命令がない。したがって、slotへ保存される値はsetter entry時点のR4と同一である。setterのR4はcallback target候補のlongwordであり、後段invokerがcallback実行時にR4へ渡すinput byteとは別の値・別の時点である。

### 1.1 setter entryの上位caller

Round 70で実施済みのROM全126 chunk監査では、setter entry `0x0015251C` を指すabsolute literal、隣接halfword pair、direct BSR targetは検出されていない。本Roundでは同じxref scanを再実行していない。

今回、setter直前・直後の命令列とliteral poolを限定確認した。特に `0x0015234A` のPC-relative loadは `0x0015251C` のアドレスを得るものではなく、その位置にある命令word `0xD32C432B` をR8へ読み込む。これは `0x0015251C` をfunction pointerとして渡す証拠ではない。

**判定:** setter chain内のR4保持は確認済み。setter caller、entry R4の生成元、R4の実値は未確認。外部/API境界、register-computed dispatch、runtime registrationのいずれかを特定する証拠は今回得られていない。

## 2. RAM callback slotとVBR dispatchの区別

### 2.1 RAM callback slot

静的に確認済みの経路:
```text
setter entry R4
  -> 0x0015251C
  -> 0x00153AEA
  -> 0x001540BA
  -> [0x01079CF0] = R4

invoker:
  [0x01079CF0] -> R3
  input buffer byte -> R4
  JSR @R3
```

slot `0x01079CF0` はRAM上のlongwordで、setterがcallback targetを保存し、invokerがそれを読み出して間接callする。slotの実行時値は、既存RAM snapshotのcapture範囲外であり未取得。

### 2.2 VBR+0xFC dispatch

根拠listing:
`ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x124000-0x127FFF.txt`  
Git blob SHA-1: `2f73da78ffbce8b5f27c35e7b145422f8960be9c`

既存Round 70で確認済み:
- `0x000423E8` はVBRを読み、offset `0xFC` を加算して `long[VBR+0xFC]` をloadし、その値へindirect jumpする。
- `0x001247E8` は `0x000423E8` をR8へloadする。
- 同routine内の5 callsite `0x001248AC`／`0x0012490E`／`0x00124998`／`0x001249E4`／`0x00124A30` は、delay slotでR4=20を設定してVBR dispatcherを呼ぶ。

VBR dispatcherの実targetは `long[VBR+0xFC]` に依存する。VBR runtime値とvector slot値は未確認であり、`0x0010C4B0` との一致は立証されていない。

### 2.3 両機構の比較

| 観点 | RAM callback slot | VBR dispatch |
|---|---|---|
| target source | `long[0x01079CF0]` | `long[VBR+0xFC]` |
| target load／transfer | slotをR3へloadし `JSR @R3` | VBR+0xFCをloadし `JMP @R1` |
| 登録／設定元 | setter chainは確認、callerと値は未確認 | VBR設定元・runtime値は未確認 |
| R4の役割 | invokerがinput buffer byteを渡す。setter時R4はslotに保存されるtarget値 | 呼び出し側がR4=20を設定 |
| `0x0010C4B0`との接続 | slot値がC4B0か未確認 | vector targetがC4B0か未確認 |

この2つは別のindirection sourceであり、同じcallback登録機構として扱わない。VBR+0xFC dispatchの存在はRAM slot `0x01079CF0` の登録値を示さず、RAM slot setterの存在もVBR vector targetを示さない。

## 3. 0x0010C4B0への接続評価

既存Round 69／70資料で確認済みのC4B0側の静的処理は、R4 byteの7-bit化、状態gate、条件成立時の `0x0043E1D0` Storeである。既知reader `0x00113244` はこのglobalを読むが、C4B0の実callerと実行順序は未確定。

今回の照合で確認できたこと:
- setter chainはentry R4をそのままRAM slotへ保存する。
- RAM slot invokerはslot targetをR3、input byteをR4としてcallする。
- VBR dispatch側の5 callsiteはR4=20でdispatcherへ入る。
- いずれの経路でも、実targetが `0x0010C4B0` であることを示すruntime値またはdataflow証拠は得られていない。

R4=20はC4B0のbyte引数として形式上渡せる値だが、引数形の互換性だけではtarget identityや実行を証明しない。従ってVBR callsite群はC4B0 callerとして確定せず、RAM slotについてもC4B0登録済みとは判定しない。

## 4. Round 71の結論

| 調査項目 | 判定 |
|---|---|
| setter chain内のR4 | R4は変更されず、entry値が `0x01079CF0` に保存されることを確認 |
| setter caller | 未確認。Round 70の全126 chunk xref結果を引き継ぐ |
| setter entry R4生成元／実値 | 未確認 |
| `0x0015234A` の `0x0015251C` 参照候補 | function pointerではなく、setter先頭の命令word `0xD32C432B` の読出し |
| RAM callback slot runtime値 | 未取得。既存snapshot範囲外 |
| VBR+0xFC target | VBR vector経由のindirect jumpを確認。runtime targetは未確認 |
| C4B0との直接／間接接続 | 未立証。R4=20の形式的互換性のみ |
| RAM slotとVBR dispatch | 別々のtarget source／indirectionとして区別 |

## 5. 次の調査

1. setter callerを確定するには、`0x01079CF0` を含む実機RAM capture、またはsetterを呼ぶ外部/API境界の一次資料が必要。根拠なしにAPI名・登録targetを補わない。
2. C4B0接続を確定するには、setter後の `[0x01079CF0]`、または実機VBR値と `[VBR+0xFC]` のcaptureが必要。
3. 実targetがC4B0と確認された場合に限り、R4 input、C4B0 gate、E1D0 Store、13244 reader、E195 selectorの実行順序を追う。
4. 既存Round 70のROM全域xref結果は再利用し、同一のliteral／direct-branch監査を繰り返さない。

## 6. 根拠と参照

| 資料 | 用途 |
|---|---|
| private-data `0x150000-0x153FFF.txt`, SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d` | setter `0x0015251C`、trampoline、slot store、`0x0015234A` literal load |
| private-data `0x124000-0x127FFF.txt`, SHA-1 `2f73da78ffbce8b5f27c35e7b145422f8960be9c` | `0x000423E8` VBR dispatcher、5 callsiteのR4 |
| [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md) | Round 70の既存callback／VBR根拠と履歴 |
| [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) | C4B0 caller監査の既存結果 |
| [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md) | indirect callback／VBR関連の既存調査 |
