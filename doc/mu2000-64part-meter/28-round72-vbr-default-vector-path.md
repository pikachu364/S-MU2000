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

## 4. VBR=0時のdefault target 0x00040B18

同じprivate-data chunkの `0x00040B18–0x00040BF0` を確認した。

- entry `0x00040B18` はR0をstackへ保存し、context `0x00040770` からSR等を取得した後、汎用register contextを保存する。
- `0x00040B48` でwrapperから渡されたR0をR8へ移す。今回の `0x000423E8` wrapper経由ならR8は `0xFFFFFEF1`。
- R8が負値であるため `0x00040B70 CMP/PL R8` のpositive側には入らない。
- 続く `0x00040B74–0x00040B7E` のunsigned range checkでは、`0xFEFF`／`0xFED9` と比較し、`0xFFFFFEF1` は上限外として `0x00040BBC` へ進む。
- `0x00040BBC` はword `0xF9EC` をR0へloadし、`0x00040B90` に合流する。`0x00040B90–0x00040B94` はcontext内のresult fieldへR0をstoreし、SRを復元して `0x00041D24` へjumpする。
- このwrapper marker `0xFFFFFEF1` の経路では、`0x00040B80` の `0x00040664` handler table lookup／`JSR @R11` pathには入らない。

したがって、**VBR=0のROM default vector targetにこのwrapper markerで入る静的経路は、handler table callbackを選択せず、`0xF9EC` resultをcontextへ書いて共通復帰処理へ進む**。これはdefault vector pathについての静的結論であり、runtime VBR変更後のtargetには適用できない。

## 5. 既知5 callsiteとC4B0の評価

Round 70で確認済みの5 callsite:
- `0x001248AC`
- `0x0012490E`
- `0x00124998`
- `0x001249E4`
- `0x00124A30`

各callsiteはR8=`0x000423E8` をtargetとし、delay slotでR4=20を設定する。Round 72で確認したwrapperはVBR+0xFCを読むが、VBR=0のdefault targetは `0x00040B18` であり、そのwrapper marker経路はhandler table callbackを呼ばずerror/result pathへ進む。

よって、**VBRが0のままであれば、この5 callsiteを `0x0010C4B0` のcallerとする根拠はない**。ただし、実機VBR runtime値、`[VBR+0xFC]` の実値、別targetへのruntime patch／VBR変更は未取得である。従って5 callsiteが別runtime targetを経由してC4B0へ到達する可能性までは否定しない。

## 6. Round 72判定

| 項目 | 判定 |
|---|---|
| ROM vector table `long[0xFC]` | `0x00040B18` を確認 |
| `0x000423E8` vector offset | `VBR+0xFC` を読むことを再確認 |
| wrapperからtargetへのR0 | `0xFFFFFEF1` markerを渡す |
| VBR=0 default target path | `0x00040B18` のrange checkから `0xF9EC` result pathへ進む |
| default pathのhandler table callback | このmarker経路では実行されない |
| 5 callsiteのR4 | R4=20をwrapperが変更せずtargetへ引き継ぐ |
| runtime VBR／vector target | 未確認 |
| runtime targetがC4B0か | 未確認。VBR=0 default pathをC4B0 callerとは扱わない |

## 7. 次に必要な証拠

1. 実機のVBR register値と、同時点の `long[VBR+0xFC]` をcaptureする。VBR=0ならROM default pathとの照合を行う。
2. VBRが0以外の場合は、そのvector targetの命令列を局所追跡し、R4=20の引き継ぎとC4B0への到達を確認する。
3. setter `0x0015251C` のcaller／R4生成元、RAM slot `0x01079CF0` のruntime値は別問題として保持する。今回のVBR調査からRAM slot登録値を推定しない。
4. ROM全域VBR opcode監査・Round 70全域xref監査は再実行しない。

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
