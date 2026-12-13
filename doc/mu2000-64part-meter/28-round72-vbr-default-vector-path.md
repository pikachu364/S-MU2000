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

同じprivate-data chunkの `0x00040B18–0x00040BF0` とhandler table `0x00040664` を確認した。

- entry `0x00040B18` はregister contextを保存し、wrapperから渡されたR0をR8へ保持する。
- `0x000423E8` wrapper経由ではR8=`0xFFFFFEF1`。
- `0x00040B80–0x00040B8A` では、R8をNEGし、word `0xFEFF` と加算して4倍し、handler table `0x00040664` を引く。今回のR8ではbyte offset `14*4=0x38` となる。
- longword `long[0x00040664+0x38] = long[0x0004069C]` は、listing `0x0004069C:0004`／`0x0004069E:18A0` より `0x000418A0`。
- よってVBR=0時のdefault pathは `0x00040B18 → 0x000418A0`。R4=20はwrapperで変更されず、handler entryへ引き継がれる。
- dispatcher `0x00040B18` はcallerのR13をstackへ保存するが、handler dispatch前の `0x00040B4E` でliteral `0x00040C10` の値 `0x00040770` をR13へ明示loadする。従ってcaller側（例: `0x001247E8` のstack-local R13=`R15+88`）はhandler内へ引き継がれず、handlerはdescriptor base `0x00040770` を使う。R4はこの範囲で上書きされない。

**table indexの訂正:** `0x00040698` に始まるentry 13は `0x000414F0`。今回のentry 14はその次の `0x0004069C` で、targetは `0x000418A0`。以前の読み違いを訂正し、`0x000414F0` をVBR default targetとして扱わない。

## 4.1 handler 0x000418A0の処理

- `0x000418A0` はPRを保存し、`0x00041A44` をcallする。`0x00041A44` は `long[R13+88]` が `0xFFFFFFFF` かを検査し、一致なら `0xF9ED`、それ以外は0を返す。
- dispatcherはR13=`0x00040770`を設定する。ROM descriptorから `long[0x000407A4]=0xFFFFF170`（R12 context）、`long[0x000407B0]=0xFFFFF1B4`（record table base）、`long[0x000407C8]=0xFFFFF27C`（list/state pointer）を読む。これらの指すRAM内容は既存snapshot範囲外。
- R4は `0x000418AE CMP/GT R4,R0` で `-1` と比較される。R4=20はこのguardを通過する。
- 続いてcontext `R12` と `long[R12]` が読み出され、`word[context+8]` の下位nibbleを検査する。下位nibbleがnonzeroならそのwordを1減算し、R0=0で復帰する。
- 下位nibbleがzeroの場合、R4=0なら `0xF2AB` を返す別path。R4=20ではbit 0x10を検査し、setなら `0x00041BD0` をR1=context+4、R2=contextとしてcallする。
- R4=20はR4=-1ではないため、status wordのbitを更新し、`0x000420B8` をR1=context+4、R2=context、R3=R4（20）でcallする（このcallは下位nibbleがzeroの分岐に限る）。
- `0x000420B8` はR3=20をR7へ保持し、`word[0xFFFFF27C]` とrecord table base `0xFFFFF1B4` 由来の20-byte recordを参照する。record+16の値とR7=20を比較し、条件に応じて減算・record field更新を行う。内部の主要callはdirect BSR `0x00042124`。実データはsnapshot範囲外。
- `0x000418A0` はhelper復帰後、context statusのbit 0x20を検査する。bitがsetなら `long[long[context+12]]` をR0へloadして返し、そうでなければR0=0で復帰する。ここではloadした値をindirect callしていない。
- `0x000418A0` の `JSR @R11` targetはPC-relative ROM literalから解決できる固定helper `0x00041A44`／`0x00041BD0`／`0x000420B8`。`0x000420B8` の主要callはdirect BSR `0x00042124`。このchainでcall targetが `0x0010C4B0` になる箇所や、RAM上callback pointerをcallする箇所は確認していない。

## 4.2 隣接routineとの分離

`0x00041538` はhandler table entry 1（longword at `0x00040668`）のroutine。entry 13は `0x000414F0`（longword at `0x00040698`）、entry 14は `0x000418A0`（longword at `0x0004069C`）。今回のmarkerが選ぶのはentry 14のみ。従ってentry 1 routine `0x00041538` の `0x00041984`／`0x0004139A→0x000412FC` range/table pathを `0x000418A0` の処理へ結び付けない。

**判定:** VBR=0のROM default pathは `0x00040B18 → 0x000418A0`。このhandlerはR4=20を状態更新helper `0x000420B8` へR3として渡し、table／recordを処理する。確認したcall chain内にC4B0へのdirect／function-pointer callはない。実機VBR runtime値、別target、別の上位接続は未確認。

## 4.3 handler return dispatcher 0x00041D24とcallback gate

`0x00040B18` はhandler `0x000418A0` の復帰後、R0を `long[long[R12]+12]` へstoreし、`0x00041D24` へjumpする。return dispatcherには別のindirect callback gateがあるため、その条件とtargetを確認した。

- `0x00041D24` は `byte[R12+10]` を検査する。値が1の場合、`long[R13+100]` をR11へloadし、`JSR @R11`（または別分岐で `JMP @R11`）する。値が1でない分岐ではsaved register contextをrestoreする。
- default descriptorではR13=`0x00040770)。ROM data `long[0x000407D4]`（R13+100）は `0xFFFFFFFF` sentinelで、C4B0 addressではない。
- startup path `0x00040C5C` はR13=`0x00040770`、R12=`long[R13+52]=0xFFFFF170`を設定する。`0x00041E94` initializationは `byte[R12+10]=0` をstoreする。
- startupは続けて `0x00041E50` をcallする。同routineは `long[R13+108]`（`0x000407DC`）と `long[R13+104]`（`0x000407D8`）を検査し、どちらかが `0xFFFFFFFF` ならreturnする。ROM descriptorでは両方とも `0xFFFFFFFF` なので、`0x00041E88` の `byte[R12+10]=1` storeには到達しない。
- 同chunk内で確認した `byte[R12+10]` への直接storeは、`0x00041E88`（条件付き1）と `0x00041EA4`（初期化0）。default descriptorのsentinel条件ではflagは初期化値0のまま。
- 従って、確認できるdefault startup descriptorでは `0x00041D24` のindirect callback gateは有効化されず、callback target slot自体も `0xFFFFFFFF`。runtimeでR13/context flagが別設定される可能性までは、ROM listingだけで完全には否定しない。
- flagが1でない分岐の一つは、PC-relative literalで解決される固定routine `0x00042204` へjumpする。`0x00042204` はcontext `0xFFFFF170` のword/byte/long fieldsを初期値へ戻し、`byte[context+8]` がnonzeroになるまでloopし、その後 `0x00041D24` へ戻る。これはRAM callback pointer callではない。

このreturn gateは、`0x000418A0` 内の固定ROM helper callとは別のindirectionである。現在のdefault descriptor値からC4B0への接続は確認できない。 また、このVBR return gateはRAM callback slot `[0x01079CF0]` とは別機構であり、今回追跡した `0x000418A0` handler chainから同slotへのaccessは確認していない。

## 5. 既知5 callsiteとC4B0の評価

Round 70で確認済みの5 callsite:
- `0x001248AC`
- `0x0012490E`
- `0x00124998`
- `0x001249E4`
- `0x00124A30`

各callsiteはR8=`0x000423E8`をtargetとし、delay slotでR4=20を設定する。Round 72で確認したVBR=0 default pathでは、R4=20はhandler `0x000418A0`へ引き継がれ、`0x000420B8`へR3として渡されてtable／record state処理に使われる。

`0x000418A0`／`0x00041BD0`／`0x000420B8`／`0x00042124` の確認範囲で、call targetがC4B0になる箇所やRAM callback pointer callは確認していない。R11経由のJSRはPC-relative ROM literalで解決できる固定helper call。ただし、別runtime targetや別caller経由の接続までは否定しない。実機VBRが0以外なら別targetが選ばれる可能性も残る。

## 6. Round 72判定

| 項目 | 判定 |
|---|---|
| ROM vector table `long[0xFC]` | `0x00040B18` を確認 |
| `0x000423E8` vector offset | `VBR+0xFC` を読むことを再確認 |
| wrapperからtargetへのR0 | `0xFFFFFEF1` markerを渡す |
| VBR=0 default target path | `0x00040B18` がmarkerからhandler table index 14を選び、`0x000418A0`をcall。R4=20は `0x000420B8` へR3として渡されtable／record stateを処理 |
| default pathのhandler table entry | index 14=`0x000418A0`。index 13=`0x000414F0`。C4B0への直接callは確認範囲内にない |
| 5 callsiteのR4 | R4=20をwrapperが変更せずtargetへ引き継ぐ |
| runtime VBR／vector target | 未確認 |
| runtime targetがC4B0か | 未確認。VBR=0 default pathをC4B0 callerとは扱わない |

## 7. 次に必要な証拠

1. 実機のVBR register値と、同時点の `long[VBR+0xFC]` をcaptureする。VBR=0ならROM default pathとの照合を行う。
2. VBRが0以外の場合は、そのvector targetの命令列を局所追跡し、R4=20の引き継ぎとC4B0への到達を確認する。
3. `0x000418A0` のcaller／runtime context stateを調べ、`0x000420B8` が参照するRAM table／recordのruntime値を確認する。`0x00041538` は別routineとして分離し、VBR default pathからのedgeは未確認。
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


## Round 74追補 — return gate flag byte[0xFFFFF17A]の分岐条件（2026-12-13）

Round 72 §4.3のcallback gateをlistingで再照合した。重要な分岐極性は **flag==1がcallback側、flag!=1がcallback skip／register-context restore側** である。

### address対応
- R12 = 0xFFFFF170。
- MOV.B @(10,R12),R0 が読むのは byte[0xFFFFF17A]。
- private-data listing: ram-dumps/0x00041D00-0x200.txt、blob SHA-1 fedbc72e9c1c7a4f5cdfce159b7de32bccb6a144。

### return dispatcher 0x00041D24
- 0x00041D28–0x00041D2C: byte[R12+8] がzeroなら0x00041DAE側へ分岐し、+10 flagの判定に到達しない。
- 0x00041D5E: byte[R12+10]を読む。
- 0x00041D60: CMP/EQ #1,R0。
- 0x00041D62: BT 0x00041D8E。したがってflag==1がcallback側。
- flag!=1は0x00041D64からsaved register contextをrestoreする。
- flag==1は0x00041D8E以降でcallback用の引数を準備し、0x00041DA4–0x00041DA8でlong[R13+100]をtargetとしてJSRする。callback後は0x00041D64へ戻る。

### 二つ目のgate 0x00041E30
0x00041E30でもbyte[R12+10]を読み、CMP/EQ #1で判定する。flag==1ならlong[R13+100]をcallback targetとしてcallし、delay slotでR1=4を渡した後、0x00042204へ進む。flag!=1ならcallbackをskipして0x00042204へjumpする。このgateは0x00041D5Eと同じflagを使うが、実行phaseとcallback引数が異なる。

### startup時のflag設定とdescriptor条件
- 0x00041E94 initializerは0x00041EA4でbyte[R12+10]=0をstoreする。
- 0x00041E50はdescriptor R13+108とR13+104を検査し、どちらかが0xFFFFFFFFならcallback setupを中断する。
- 両slotが有効な場合のみcallback構築処理を実行し、0x00041E88でbyte[R12+10]=1をstoreする。
- default descriptor R13=0x00040770ではlong[0x000407D8]とlong[0x000407DC]がともに0xFFFFFFFF。そのためdefault startupではflagは0のままで、long[R13+100] = long[0x000407D4]も0xFFFFFFFF sentinel。

### 判定と訂正
| 条件 | 0x00041D5E側 | 0x00041E30側 |
|---|---|---|
| byte[0xFFFFF17A] == 1 | callback long[R13+100]を実行 | callbackをR1=4で実行後reset path |
| byte[0xFFFFF17A] != 1 | register-context restore | callbackをskipしてreset path |

「flagが0以外ならcallbackを呼ばない」という一般化は誤り。判定は==1であり、1がcallback有効側である。default descriptorでcallbackが有効にならない理由は、startupがflagを0初期化し、descriptor callback setupがsentinel条件で中断されるため。runtime flag値とdefault descriptor以外の設定は依然未確認。

参照listing:
- ram-dumps/0x00041D00-0x200.txt — SHA-1 fedbc72e9c1c7a4f5cdfce159b7de32bccb6a144
- ram-dumps/0x00042200-0x200.txt — SHA-1 6565334ef64f84bb56a7c8bf7a97d504d6c1b17a

公開docsにはdump本体を複製せず、private-dataのpathとblob SHAのみを記録する。
