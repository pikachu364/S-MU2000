# Round 72 — VBR vector #63 のROM default targetとwrapper return marker

調査日: 2026-12-13  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`  
対象: Round 70/71で特定した `0x000423E8`、5 callsite、VBR+0xFCの静的dispatch経路

## 1. 今回の目的と重複回避

Round 70で確認済みのROM全126 chunkに対するVBR write opcode監査、およびRound 70のcallback caller xref監査は再実行しない。Round 71で未解決のまま残った `[VBR+0xFC]` targetについて、ROM vector tableの初期値と、default targetへ進んだ場合の処理を局所的に追跡する。

## 2. ROM vector table entry

private-data listing:
- `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x000000-0x003FFF.txt`
- blob SHA-1: `d60a61c8102779c01b026102ebeaec78be3bf217`
- 確認範囲: `0x0000F0–0x00010E`

`0x0000FC` と `0x0000FE` の2 halfwordは `0004 0B18`。big-endian longwordとして読むと `long[0x000000FC] = 0x00040B18` となる。

従って、VBRが0の場合のvector offset `0xFC` のROM default entryは `0x00040B18`。これはROM table上の静的初期値であり、実機runtimeでVBRが0のまま維持されていることや、RAM vector slotが変更されていないことを単独では証明しない。

## 3. 0x000423E8 wrapperの実際の動作

private-data listing:
- `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`
- blob SHA-1: `7c5a4f43c8a279cf7466f9462821438d64b96034`
- 確認範囲: `0x000423E8–0x000423FE`

命令列:
- `0x000423EA MOV #-4,R0`
- `0x000423EE EXTU.B R0,R0` によりR0下位byteは `0xFC`
- `0x000423F2 STC VBR,R1`
- `0x000423F4 ADD R0,R1`
- `0x000423F6 MOV.L @R1,R1`
- `0x000423FA JMP @R1`
- delay slot `0x000423FC MOV.L @R15+,R1`
- `0x000423F8 MOV.W @(2,PC),R0` は `0x000423FE` のword `0xFEF1` を読み、SH-2の符号拡張によりR0=`0xFFFFFEF1` をtargetへ渡す。

このwrapperは `long[VBR+0xFC]` をtargetとしてjumpし、R4など他の引数registerをこの短いwrapper内で書き換えない。従って既知5 callsiteのR4=20は、少なくともwrapper entryからvector targetへ引き継がれる。

## 4. VBR=0時のdefault target 0x00040B18とhandler table

同じprivate-data chunkの `0x00040B18–0x00040BF0` を確認した。

- entry `0x00040B18` はregister contextを保存し、wrapperから渡されたR0をR8へ保持する。
- `0x000423E8` wrapper経由ではR8=`0xFFFFFEF1`。
- `0x00040B80–0x00040B8A` では、R8をNEGし、word `0xFEFF` と加算して4倍し、handler table `0x00040664` を引く。今回のR8ではindex 14となる。
- `long[0x00040664 + 14*4] = long[0x0004069C] = 0x000414F0`。従って、このmarker経路はhandler table entry 14の `0x000414F0` を `0x00040B8C JSR @R11` で呼び出す。
- この時点までR4は上書きされず、call target `0x000414F0` にR4=20が引き継がれる。
- handler `0x000414F0` はcontext `R12` の+4 wordをR10へ、context baseをR8へ読み、`word[R8+8]` のbit 0x10を検査する。bitがsetなら `0x00041BD0` をcallする。
- 続いて `0x0004153A–0x0004153E` で `0x00041984` をcallし、delay slotでR1=R4（この経路では20）を渡す。戻り値がzeroの場合に限り、`0x0004154C–0x00041554` で `word[R12+4]` とR4を比較し、不一致なら `0x0004139A` をcallする。一致なら `0xF7CA` を返す経路へ進む。戻り値nonzeroなら `0x00041558` へ進んで復帰する。
- handler `0x000414F0` 内のこの確認範囲では、`0x0010C4B0` への直接callはない。呼び出される `0x00041BD0`／`0x00041984`／`0x0004139A` の処理と、別のindirect pathの有無は別途追跡が必要。

**判定:** VBR=0のROM default targetは単純なerror returnではなく、wrapper markerからhandler table index 14を選び、`0x000414F0`を実行する。R4=20はvector offsetではなく、このhandler側へ引き継がれる引数であり、range helperへ渡される。しかしROM descriptorの上限値7を超えるため、default handlerは `0xF7CC` を返して復帰し、table entry選択処理へ進まない。従ってR4=20をC4B0のbyte inputと解釈する根拠はなく、ここからC4B0への接続は立証されない。

## 4.1 handler 0x000414F0の下位helper追跡

同じ `0x040000–0x043FFF` listingで、`0x000414F0` から今回確認できるhelper chainを追加追跡した。

- `0x00041BD0` はR2のfieldとR13基点の複数tableを使い、word／pointer fieldやbit mapを更新する。確認範囲内にfunction-pointer callはない。
- `0x00041984` はR1をR13+4のword範囲と比較し、範囲内ならR0=0、範囲外ならR0=`0xF7CC`を返すrange helper。default handlerではR13=`0x00040770`、ROM word `[R13+4]=word[0x00040774]=7`。従ってR1=R4=20は上限7を超え、`0xF7CC`を返す。
- `0x000414F0` は `0x00041984` の戻り値がnonzeroなら `0x00041558` から復帰する。したがって既知5 callsiteのR4=20ではcontext `word[R12+4]`比較、`0x0004139A→0x000412FC`、および20-byte table entry参照には進まない。
- `0x000412FC` のtable address計算は、range guardを通過する別の有効R4値に対して `long[R13+64] + (R4-1)*20`。ROM data `long[0x000407B0]=0xFFFFF1B4` なので、R4=20を仮に適用した算術上のaddressは `0xFFFFF330` だが、今回のR4=20 default pathではrange guardにより到達不能であり、実際に読み書きされるentryとは扱わない。
- `0x0004139A` は `BRA 0x000412FC` のstub。
- `0x000412FC` はrange guardを通過する別の有効R4値について、R4-1をindexとしてR13+64由来のrecord/tableを参照し、context／record fieldを更新する。条件に応じて `0x00042010` または `0x00042098` を直接callする。
- `0x000412FC` のtable address計算は `long[R13+64] + (R4-1)*20`。default handlerではR13=`0x00040770`、table base pointer=`long[0x000407B0]=0xFFFFF1B4`。R4=20を仮定した算術addressは `0xFFFFF330` だが、R4=20はrange guardで拒否されるため、このentryは今回の経路では参照されない。
- ROM data `0x000407A4` はlongword `0xFFFFF170` で、default handlerのR12 context baseに対応する。table RAM領域は既存snapshot範囲 `0x00420000–0x0045FFFF` 外。
- `0x00042010` はR2 object、R13+60由来table、R13+64由来recordを更新する。
- `0x00042098` はR2+12のpointerから+84のwordを検査・更新し、`0x0004216C` を直接callする。`0x0004216C` もR2/R3およびR13+64由来recordのword／longwordを更新する。
- この限定されたcode chainでは、`0x414F0`からのoptional `0x41BD0` callと `0x41984` range checkを確認した。`0x4139A→0x412FC→0x42010/0x42098→0x4216C` はrange guard通過時のconditional pathであり、R4=20のdefault pathでは実行されない。確認したcode chainにC4B0へのdirect callおよびfunction-pointer callはない。

これは今回読んだhandlerとhelperの局所範囲についての結果であり、別の上位caller、RAM callback、別vector target、未追跡の隣接routineを含む不存在証明ではない。

## 5. 既知5 callsiteとC4B0の評価

Round 70で確認済みの5 callsite:
- `0x001248AC`
- `0x0012490E`
- `0x00124998`
- `0x001249E4`
- `0x00124A30`

各callsiteはR8=`0x000423E8`をtargetとし、delay slotでR4=20を設定する。Round 72で確認したVBR=0 default pathでは、R4=20はhandler `0x000414F0`へ引き継がれ、`0x00041984`へのcall時にR1へ渡され、さらにcontext fieldとの比較に使われる。

この経路でC4B0への直接callは今回確認した範囲にない。ただし `0x00041BD0`／`0x00041984`／`0x0004139A` の全処理や、別のindirect routeまで調査済みではない。従って「default pathからC4B0へ接続しない」とまでは断定せず、接続未立証として扱う。実機VBRが0以外なら別targetが選ばれる可能性も残る。

## 6. Round 72判定

| 項目 | 判定 |
|---|---|
| ROM vector table `long[0xFC]` | `0x00040B18` を確認 |
| `0x000423E8` vector offset | `VBR+0xFC` を読むことを再確認 |
| wrapperからtargetへのR0 | `0xFFFFFEF1` markerを渡す |
| VBR=0 default target path | `0x00040B18` がmarkerからhandler table index 14を選び、`0x000414F0`をcall。R4=20はmax=7のrange guardで拒否され `0xF7CC` return |
| default pathのhandler table entry | index 14=`0x000414F0`。C4B0への直接callは確認範囲内にない |
| 5 callsiteのR4 | R4=20をwrapperが変更せずtargetへ引き継ぐ |
| runtime VBR／vector target | 未確認 |
| runtime targetがC4B0か | 未確認。VBR=0 default pathをC4B0 callerとは扱わない |

## 7. 次に必要な証拠

1. 実機のVBR register値と、同時点の `long[VBR+0xFC]` をcaptureする。VBR=0ならROM default pathとの照合を行う。
2. VBRが0以外の場合は、そのvector targetの命令列を局所追跡し、R4=20の引き継ぎとC4B0への到達を確認する。
3. VBR=0 default pathではR4=20がmax=7のrange guardで拒否され、`0x000412FC` table mutation pathへ進まないことを確認。必要なら他のR4値でのtable data構造を調べるが、今回の5 callsiteのC4B0接続は未立証のまま保持する。
4. setter `0x0015251C` のcaller／R4生成元、RAM slot `0x01079CF0` のruntime値は別問題として保持する。今回のVBR調査からRAM slot登録値を推定しない。
5. ROM全域VBR opcode監査・Round 70全域xref監査は再実行しない。

## 8. 変更範囲と根拠

- source analysis baseline: `4032712f56184d795e8d739036dd6b4915d524ab`
- private-data branch: `data/split-rom-dump-0x4000`
- public source / feature branch: 変更なし
- firmware source code: 変更なし
- PR／merge: 実施なし
- docs branchのみ調査記録を追加・更新

参照資料:
- [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md) §8–9
- [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md)
- [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)
