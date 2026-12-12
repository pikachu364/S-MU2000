# Round 69 — 0x120000–0x127FFF indirect callback audit

調査日: 2026-12-12  
ROM listing ref: `data/split-rom-dump-0x4000`  
目的: `0x0010C4B0` のregister-indirect callerとR4生成元を優先して追跡する。既存調査との重複を避け、既知のBC descriptor／B8 object callback経路は既存資料を参照する。

## 1. 0x120000–0x123FFF chunk

- listing: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x120000-0x123FFF.txt`
- blob SHA-1: `f9c51cd63af4948af7ddd6336447f55b6af6b9e0`
- `JSR @Rn`／`JMP @Rn`: 173箇所。
- 単純な100行後方def-use候補では、151箇所がPC-relative literal由来、19箇所がmemory-derived／record-derived候補、3箇所が未解決となった。
- 151 PC-relative literal候補のtargetに `0x0010C4B0` はない。

### 1.1 memory-derived候補と既存資料の重複

次のsiteを抽出した。

| callsite | target取得形 | R4 |
|---|---|---|
| `0x0012113A` | record fieldからdouble dereference後に `JMP @R2` | record/base pointer |
| `0x001211AC` | helper return pointerをdereferenceして `JMP @R3` | base pointer |
| `0x0012132C` | `long[base+0xC4]` → `JMP @R3` | base pointer |
| `0x00121398` | `long[base+0xB4]` のdescriptor+4を `JSR @R13` | delay slotでR14=base |
| `0x00121568` | `long[base+0xE1-0x1D]` を `JSR @R2` | delay slotでR14=base |
| `0x00121A8A` | `long[base+0xBC]` のdescriptor+4を `JSR @R3` | delay slotでR14=base |
| `0x00121B12` | 同BC descriptor+4 callback | delay slotでR14=base |
| `0x00121BB2` | 同BC descriptor+4 callback | delay slotでR14=base |
| `0x00121C1E` | 同BC descriptor+4 callback | delay slotでR14=base |
| `0x00121F90` | callerからstack経由で渡されたR5 callback | delay slotでR14=base |
| `0x00122034` | callerからstack経由で渡されたR6 callback | delay slotでR14=base |
| `0x001220DE` | record/descriptor pointerの二重dereference | base context |
| `0x001220F4` | `long[base+0xBC]` descriptor由来pointer | base context |
| `0x0012230C` | `long[base+0xB8]` object+4 callback | base context |

このうちBC descriptor chain、B8 object callback、`0x00121A6C`／`0x00121F68`の実行選択、`0x00121E48`のregistrationは既存の [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) に記録済み。既存解析を重複してやり直さない。

今回の一覧で確認したmemory-derived callbackは、呼出し時のR4がrecord/base context pointerである経路が中心。C4B0のscalar byte index入力と異なる。ただし、target equalityや別の実行pathを調べずに、すべてのcallback slotからC4B0が絶対に呼ばれないと一般化しない。

## 2. 0x124000–0x127FFF chunk

- listing: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x124000-0x127FFF.txt`
- blob SHA-1: `2f73da78ffbce8b5f27c35e7b145422f8960be9c`
- `JSR @Rn`／`JMP @Rn`: 210箇所。
- 202 PC-relative literal候補、2 memory/compare依存候補、6箇所は100行以内の単純な後方探索で定義を特定できなかった。
- PC-relative literal targetに `0x0010C4B0` はない。

### 2.1 R8 callsitesの修正・解決

R8 callsitesは当初6箇所と数えたが、再抽出で9箇所と訂正した。

- `0x00124490`: R8 = `0x00134FA8`
- このR8値を使うcallsite: `0x00124506`、`0x0012454E`、`0x00124596`、`0x00124620`
- これらのdelay slotではR4にstack argument（主に `@(16,R15)`）をloadする。R8 targetは固定 `0x00134FA8` でありC4B0ではない。

後半ではR8が再設定される。

- `0x001247E8`: R8 = `0x000423E8`
- これを使うcallsite: `0x001248AC`、`0x0012490E`、`0x00124998`、`0x001249E4`、`0x00124A30`
- 5箇所すべてのdelay slotでR4 = 20。

### 2.2 0x000423E8の実体 — VBR+0xFC indirect dispatch

private ROM listing `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt` で確認。

```asm
000423E8  STC.L   SR,@-R15
000423EA  MOV     #-4,R0
000423EC  STS.L   PR,@-R15
000423EE  EXTU.B  R0,R0
000423F0  MOV.L   R1,@-R15
000423F2  STC     VBR,R1
000423F4  ADD     R0,R1
000423F6  MOV.L   @R1,R1
000423F8  MOV.W   @(2,PC),R0
000423FA  JMP     @R1
000423FC  MOV.L   @R15+,R1
```

したがって `0x000423E8` の実際のjump targetは `long[VBR+0xFC]`。targetはROM listing上の固定literalではなく、CPUのVBR値とその直前wordに依存する。

5 callsitesはR4=20をVBR経由targetへ渡す。よって、VBR+0xFCのruntime値が `0x0010C4B0` ならC4B0への間接caller経路が成立する可能性がある。現時点ではVBR+0xFCの実値を取得していないため、**有力な未検証仮説**として扱う。

### 2.3 既知のB8 object+8 callbackとの区別

- `0x00124FEA` と `0x0012515C` は `long[base+0xB8]` のobject+8を読み、sentinel `0x00121252` を除外してから `JSR @R13` する。
- delay slotはR4=R14（base pointer）。
- これは既存08 historyのB8+8 callback反復と同じ機構であり、新規のC4B0 callerとは扱わない。

## 3. VBR追跡の現在地

- `0x000423E8` がVBR+0xFCを読むことは命令列で確認済み。
- 今回確認した低位ROM listing範囲 `0x000000–0x03FFFF` では、`LDC Rn,VBR`／`LDC.L ... VBR` の表記を検出しなかった。
- これは低位ROM範囲の文字列／listing走査に限る。ROM全域でVBR writeがないとは結論しない。
- VBR初期化元、VBR+0xFCの実アドレス、VBR+0xFCに保存されたpointer値、実行時に値が変わるかは未解決。

## 4. 判定

**確認済み**
- 0x120000 chunkの大部分のmemory-derived callback候補は既存08 historyのBC/B8 descriptor機構と重複。
- 0x124000 chunkのR8=0x00134FA8 callsは固定target。
- 後半5つのR8 callsは0x000423E8を経由し、R4=20でVBR+0xFC pointerへdispatchする。
- 0x124FEA／0x12515Cは既知B8+8 callback機構。

**未確認**
- VBR+0xFCに格納された実pointer。
- VBRの初期化元と更新元。
- `0x000423E8`経由targetが `0x0010C4B0` となる実行条件の有無。
- C4B0 callerが見つかった場合のR4=20以外の供給経路、およびR4 scalarの生成元。

## 5. 次の優先作業

1. ROM全域でVBR write（`LDC Rn,VBR`等）を確認し、boot／exception初期化routineまで追う。
2. VBRの実値が分かればVBR+0xFCのpointerを解決する。RAM snapshotにVBR値が含まれない場合は、既知のメモリマップ・初期化コード・runtime captureのいずれかで補う。
3. VBR+0xFC targetがC4B0でなければ、このvector routeを除外し、別のregister-indirect callerへ戻る。
4. C4B0 targetが成立した場合は、`0x001248AC`等のcaller conditionとR4=20の由来を同一pathで確認する。


## 訂正 — vector offsetの符号化

`0x000423E8`／`0x00042240`等の命令列は `MOV #-4,R0` の後に `EXTU.B R0,R0` を実行するため、R0は `0xFFFFFFFC` ではなく `0x000000FC`。従って参照先は `long[VBR+0xFC]`。`0x00042384`の `MOV #-8,R0` → `EXTU.B` は `long[VBR+0xF8]`。本書内のVBR offset表記はこの訂正に従う。
