# Round 70 — Callback登録元と実行経路の解明

調査日: 2026-12-12  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`  
ROM listing ref: `data/split-rom-dump-0x4000`

## 目的

`0x0010C4B0` の実caller候補を、callback slot `0x01079CF0` の登録元と実行経路から絞る。あわせて代替callback `0x00148724` のobject layoutを調べる。Round 69で実施済みのliteral xref／direct branch監査は繰り返さず、既存結果を前提として残りのdef-useとruntime値を区別する。

## 1. 既存調査との重複確認

既存資料:
- [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)
- [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md)
- [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.20–10.21
- [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md)

Round 69までに確認済み:
- `0x0015251C → 0x00153AEA → 0x001540BA` のsetter trampoline chainと、setter entry R4をslotへ保存する命令。
- slot初期化 `0x00152848`、reader `0x001540F0`、callback callsite `0x00154108`。
- `0x0015405A` append/reset routineからcallback input byteへ至る即時データ経路。
- `0x00148724` がobject+0x0Cのfunction pointerを呼び、input byteをR4へ渡すこと。
- 既知の `0x0043E604` descriptor familyは `0x001486EC` のobject layoutと型不一致。ユーザー指定に従い再調査対象から除外する。

Round 70では、setter caller／登録値、slotの取得可能性、代替objectのfield lifecycleを中心に確認する。

## 2. Callback slot 0x01079CF0

### 2.1 Setter chain

private-data listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x150000-0x153FFF.txt`
- blob SHA-1: `99afc4e07ad787999596bf345ce297ba8a32107d`

命令列:
- `0x0015251C`: PC-relative literalから `0x00153AEA` をR3へloadし、`JMP @R3`。
- `0x00153AEA`: PC-relative literalから `0x001540BA` をR3へloadし、`JMP @R3`。
- `0x001540BA`: slot address `0x01079CF0` をR2へload。
- `0x001540BC`: `RTS`。delay slot `0x001540BE` の `MOV.L R4,@R2` が実行され、callerから受けたR4を `[0x01079CF0]` へ保存する。

両trampolineはR4を変更しない。従って登録値は `0x0015251C` entry時のR4そのものである。

注意: `0x00153AE8` は直前routineの `RTS` delay slotであり、`0x00153AEA` からentryした場合には実行されない。setterのR4生成やobject+4 readとして解釈しない。

### 2.2 Setter callerと登録値

Round 69のROM listing全126 chunk監査では、`0x0015251C` を指すabsolute literal、隣接halfword pair `0015 251C`、direct BSR targetは検出されていない。したがって、ROM listing上の通常の静的callerは未特定である。

この結果は外部/API callerまたはruntime-computed dispatchの可能性を残すが、どちらかを証明するものではない。setter entry時R4の値も未確認であり、`0x0010C4B0` が登録されるとはまだ結論できない。

### 2.3 Slot lifecycle

| 段階 | 命令／routine | 確認内容 |
|---|---|---|
| 初期化 | `0x001526D0 → 0x00152836` | setup内でzeroを準備 |
| clear writer | `0x00152848` | `long[0x01079CF0] = 0` |
| register writer | `0x001540BE` | setter entry R4をslotへstore |
| read/null check | `0x001540F0–0x001540F4` | `long[0x01079CF0]` を読み、zeroならcallback loopをskip |
| invocation | `0x00154104–0x0015410A` | slot valueをR3へloadし、`JSR @R3`。delay slotでinput byteをR4へload |

`0x001514B4 → 0x001526D0 → 0x00152836` はclear setup側の静的経路。setterとの実行順序は未確認。今回確認したinvoker後処理 `0x00154114` はcount byte `0x01079CEF` をzeroにする処理であり、callback slot `0x01079CF0` を解除する命令ではない。clear以外のde-registration writerは未確認。

### 2.4 Callback input byteの生成

`0x00154108` callsite:
- R3 = `long[0x01079CF0]`
- R4 = `byte[@R14+]`。R14は `0x01079CCD` を指す。
- R5 = output cursor R13。初期値は `0x01079A25`。
- callback後、output cursorは20 byte進む。

即時producer `0x0015405A` はcount `byte[0x01079CEF]` を参照し、countが34未満でentry R4がnonzeroの場合、caller R5のbyteを `0x01079CCD + count` へappendしてcountを増やす。entry R4がzeroの経路はcount reset。従ってbyte dataflowは次の通り。

```text
external append caller R5
  → 0x0015405A
  → [0x01079CCD + count]
  → 0x00154108 callback R4
```

`0x0015405A` のstatic callsiteはRound 69で8箇所（6 literal-load＋2 direct BSR）、7 caller routineまで列挙済み。ただし各callerの上位callerおよびR5 byteの最終生成元は未確定。setter R4の生成経路とは別dataflowである。

### 2.5 RAM snapshotによるslot値確認の可否

保存済みsnapshot 11点は各262,144 byteで、既存解析上のcapture windowは `0x00420000–0x0045FFFF`。slot `0x01079CF0` はこの範囲外である。したがって、現存snapshotからslot実値を読み出すことはできない。

既存のsnapshot pointer scanで `0x0015251C`、`0x001540BA`、`0x0010C4B0` の値が0 hitだった結果も、このslot値を否定する証拠ではない。slot address自体がsnapshot windowに含まれないためである。

**判定:** slot lifecycleの静的writer／readerは確認済み。slot runtime valueと登録条件は未確認。現状の資料だけでは `0x0010C4B0` 登録の有無を確定できない。

## 3. 代替callback path: 0x001486EC / 0x00148724

private-data listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x148000-0x14BFFF.txt`
- blob SHA-1: `033624fd082949b345d76682c6e707db75da4270`

### 3.1 Object layoutとして読めるfield

`0x001486EC` はentry R6をobject pointerとしてR14へ移す。entry R4はinput pointerとしてR11へ、entry R5はlength／loop limitとしてR13へ保持する。

callback loop側で確認できるfield利用:
- `object+0x00`: state/mode。longwordが1かどうかで処理経路を選択。
- `object+0x04`: callback時にR5へ渡すpointer/context。C4B0がcallback targetの場合、R5は無視される。
- `object+0x08`: progress/current offset。callbackごとにincrement。
- `object+0x0C`: callback function pointer。longwordをR0へloadして `0x00148724 JSR @R0`。

### 3.2 +4 / +8 writerと+12 reader

`object+0x00 == 1` の経路ではhelper `0x00145AEC` をcallした後:
- `0x00148710`: `long[object+4] += entry R5` をstore。
- `0x00148718`: `long[object+8] += entry R5` をstore。

callback loop経路では:
- `0x00148720`: `long[object+0x0C]` をR0へload。
- `0x00148722`: `long[object+4]` をR5へload。
- `0x00148724`: `JSR @R0`。delay slot `0x00148726` で `byte[@R11+]` をR4へload。
- `0x0014872E–0x00148736`: object+8の値を更新し、loop countを進める。

この関数内でobject+4とobject+8へのStoreは確認できる。一方、object+0x0Cはこの関数ではread-onlyであり、同fieldのwriterは未特定。R6 objectの生成元も未特定である。

### 3.3 C4B0とのsignature照合

`0x00148724` のcall形はR4=input byte、R5=object+4 pointer、target=object+0x0C pointer。C4B0はR4の下位byteをindexとして使い、incoming R5を使用しないため、引数形は互換する。

ただし、object+0x0Cに実際に `0x0010C4B0` が設定される証拠はない。R6 object生成元、+0x0C writer、callback target runtime値は未解決。従ってこれはsignature-compatible candidateであり、確認済みcallerではない。

既存Round 69で除外済みの `0x0043E604–0x0043E85C` descriptor familyは、+4がscalar `0x98`、+8がbyte state、+12がflag-clear handler pointerであり、このobject layoutと型不一致。再調査しない。

## 4. C4B0とreader chainの接続状況

確認済みの静的依存:
- `0x0010C4B0` はR4 byteを7-bit化し、gate成立時に `0x0043E1D0` へStore。
- `0x00113244` は `long[0x0043E1D0]` をR4へloadし、`0x00137A38` をcall。
- `0x001124FC` selector tableのindex 28 callbackは `0x00113244`。

未確認:
- slot `0x01079CF0` またはobject+0x0CにC4B0が登録されるか。
- C4B0実行とselector E195=28のruntime ordering。
- C4B0のcaller側gateとinput byteの実際の値。
- `0x00113244` readerとC4B0 writerが同一イベント／同一処理phaseに属するか。

このため、C4B0→E1D0→13244の静的data dependencyは維持するが、実行時caller・因果関係・イベント同一性は確定扱いにしない。

## 5. Round 70判定

| 完了条件 | 判定 |
|---|---|
| C4B0直接／間接caller | 未確定。signature-compatibleなslot invoker経路とobject callback経路を特定 |
| Callback登録値 | 未確定。setterはcaller R4をslotへ保存するが、callerとR4値が不明 |
| 登録条件 | 未確定。clear setupは確認、clear後のsetter実行条件／順序は未確認 |
| R4 input byte生成 | 即時producer `0x0015405A` とbuffer経由を確認。外部append callerの最終byte生成元は未確定 |
| 代替object field | +4/+8の局所writer、+12のreaderを確認。+12 writerとR6 object creatorは未確定 |
| RAM capture | 既存snapshot範囲外のためslot値を確認できない |
| C4B0→E1D0→13244実行順序 | 未確認 |

## 6. 次の調査

1. setter `0x0015251C` の静的callerがない前提を維持し、外部/API境界またはruntime registrationの仕様・呼び出し元資料を探す。根拠なしに外部API名を推定しない。
2. 実機captureで `0x01079CF0` を含むmemory windowを取得できる場合、clear後／setter後／invoker直前のslot値を照合する。
3. `0x0015405A` の8 callsiteをcaller routine単位で整理し、R5 byteとR4 append/reset controlのreaching definitionを追う。
4. `0x001486EC` に渡されるR6 objectの上位生成元を探し、同じlayoutの+0x0C writerを追う。+4/+8の局所更新を外部initializerと混同しない。
5. 実callback targetがC4B0と確定した場合に限り、R4入力とC4B0 gate、E1D0 Store、13244 reader、E195 selector順序を一続きの実行経路として検証する。

## 7. 根拠ファイル

| private-data path | blob SHA-1 | 使用範囲 |
|---|---|---|
| `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x150000-0x153FFF.txt` | `99afc4e07ad787999596bf345ce297ba8a32107d` | 0x0015251C、0x00153AEA、0x0015405A、0x001540BA |
| `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x154000-0x157FFF.txt` | `94dc24d5e175f51374e9c481b0a7b628c461e7f4` | 0x001540BE、0x001540EE–0x00154114 |
| `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x148000-0x14BFFF.txt` | `033624fd082949b345d76682c6e707db75da4270` | 0x001486EC–0x00148736 |
| `ram-dumps/README.md` | — | snapshotサイズ、capture window、取得条件の制限 |


## 8. Round 70追補 — VBR dispatch callsitesとVBR設定命令の限定監査

調査追補日: 2026-12-12

### 8.1 0x000423E8 targetを保持するR8のdef-use

private-data listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x124000-0x127FFF.txt`
- blob SHA-1: `2f73da78ffbce8b5f27c35e7b145422f8960be9c`

`0x001247E8` でliteral `0x000423E8` をR8へloadする。その後の同routine内でR8を上書きする命令は今回の該当範囲では確認されず、R8をtargetとして以下の5 callsiteへ到達する。

| callsite | instruction | delay slot | R4 at dispatch |
|---|---|---|---|
| `0x001248AC` | `JSR @R8` | `MOV #20,R4` | 20 |
| `0x0012490E` | `JSR @R8` | `MOV #20,R4` | 20 |
| `0x00124998` | `JSR @R8` | `MOV #20,R4` | 20 |
| `0x001249E4` | `JSR @R8` | `MOV #20,R4` | 20 |
| `0x00124A30` | `JSR @R8` | `MOV #20,R4` | 20 |

この5 callsiteはRound 69記録のアドレスと一致する。R8のtargetはliteralで固定されるが、最終的な実行先は `0x000423E8` が読む `long[VBR+0xFC]` に依存する。

**重要な区別:** 同じfunction内には、上記5箇所より前に `JSR @R8` が4箇所ある（`0x00124506`、`0x0012454E`、`0x00124596`、`0x00124620`）。これらのdelay slotは `MOV.L @(16,R15),R4` であり、R4=20ではない。5つのR4=20 callsiteと混同しない。さらに同じchunk内の `0x00127768`、`0x00127854`、`0x00127BF8` にも `JSR @R8` があるが、別routineのR8定義・引数経路であり、この5 callsite groupに含めない。

### 8.2 VBR write命令のlower-ROM限定監査

既存Round 69記録では `0x000000–0x03FFFF` を対象に、`LDC Rn,VBR`／`LDC.L @Rm+,VBR` のdecoded listing表記が検出されていない。

Round 70追補では `0x040000–0x07FFFF` の各0x4000 chunkもlisting上で確認した。decoded instructionとしてのVBR writeは検出されなかった。従って、現時点のbounded resultは次のとおり。

- `0x000000–0x07FFFF` のROM listingでは、実行命令として確認できるVBR設定／更新命令は未検出。
- `0x040100` startup sequenceはSR設定後に初期化routine群をcallし、`0x04014C` から `0x00040C5C` へjumpする。確認した `0x00040C5C` entryは `0x00040770` context pointerを読むroutineで、VBR write命令ではない。
- raw word `0x48FA` が `0x0004F412` に現れるが、周辺は `0016 / opcode-like word` の反復を含むdata-like sequenceで、命令境界・control-flow reachabilityを確認できない。従ってVBR writeとして数えない。実行コードでないことも完全には証明していない。
- この監査はlower ROM `0x000000–0x07FFFF` に限定される。upper ROM、外部boot code、runtime patch、RAM-resident codeからのVBR writeは未確認。

### 8.3 現時点の判定

VBR+0xFC dispatchの命令列、R8 target load、R4=20の5 callsiteは静的に確認できた。一方、VBR設定命令とVBR runtime値は依然として未解決である。従って5 callsiteを `0x0010C4B0` のcallerと断定しない。

次に必要なのは、upper-ROM／RAM-resident codeでのVBR write候補探索、または実機でのVBR値および `[VBR+0xFC]` のcaptureである。targetが `0x0010C4B0` と確定した場合に限り、R4=20を入力とするC4B0 gate・E1D0 Store・reader/selector順序を検証する。


## 9. Round 70訂正 — SH-2 VBR write opcode再監査（2026-12-12）

### 9.1 opcode定義の訂正

Renesas SH-2 Software ManualのLDC instruction tableに基づき、VBR writeのopcodeは以下である。

- `LDC Rm,VBR`: `0100mmmm00101110` = `4n2E`
- `LDC.L @Rm+,VBR`: `0100mmmm00100111` = `4n27`

参照: [Renesas SH-2E Software Manual, LDC instruction](https://www.renesas.com/en/document/mas/sh-2e-software-manual#page=114)、[Renesas SH-1/SH-2/SH-DSP Software Manual, LDC instruction](https://www.renesas.com/en/document/mas/sh-1sh-2sh-dsp-software-manual#page=193)。

**訂正:** §8.2の前回監査で使用した `4nEA`／`4nFA` はVBR write opcodeではない。このため、前回の「lower ROMでVBR write未検出」という結論は無効。§8.2のopcode検索結果は本節で置き換える。§8.2に記したstartup周辺の個別コード観察は、VBR write不存在を示す根拠には使わない。

### 9.2 再検索範囲と方法

private-data branch `data/split-rom-dump-0x4000` のROM listing全126 chunkを対象に、word列 `4n2E`／`4n27` とdecoded mnemonic `LDC ... VBR`／`LDC.L ... VBR` を検索した。

- `0x000000–0x07FFFF`: 32 chunks
- `0x080000–0x0FFFFF`: 32 chunks
- `0x100000–0x17FFFF`: 32 chunks
- `0x180000–0x1F5FFF`: 30 chunks

合計126 chunks。対象はROM listingであり、RAM-resident code、external boot source、runtime patchは対象外。

### 9.3 opcode-shaped candidatesと分類

検索で得た候補は以下。**いずれも現段階で実行されたVBR writeとは認定しない。**

| address | word | listing / context | 判定 |
|---|---|---|---|
| `0x001550AA` | `412E` | `0x15508E–0x1550C8`の混在領域。直後にdata-like word列が続き、`0x1550C8`付近からprologue風列が始まる | code/data境界と到達性未確認。唯一、追加のcontrol-flow調査を要する候補 |
| `0x0015E8C4` | `4D2E` | `0x4553,0x545F,0x5458,...`等、ASCII textを構成するword列内 | data false positive |
| `0x0018D3FC` | `4A2E` | surrounding wordsが連続したdata-like／undecoded sequence | executableか未確認 |
| `0x0018EB28`, `0x0018EBD8` | `452E`, `412E` | `0x45xx`から`0x40xx`へ連続して変化するword列内 | table-like data。実行根拠なし |
| `0x0018FB62`, `0x0019068C`, `0x00193DE6`, `0x001C326A`, `0x001C330A` | `4527`, `4927`, `4827`, `4027`, `4027` | decoded mnemonicでなく`.word`表示 | LDC.L候補wordだがdata/code境界未確認 |
| `0x00192934`, `0x00193E36`, `0x001979F6` | `4A2E`, `4B2E`, `4A2E` | 隣接wordが連続的に増加するtable-like sequence | table-like data。実行根拠なし |
| `0x001B9682–0x001B96F2` | repeated `402E` | 16-byte strideで同じwordが反復するrecord-like structure | structured data false positive |
| `0x001B9868`, `0x001B98F0` | `402E` | surrounding fields repeat in data-like pattern | structured data false positive |
| `0x001D481C`, `0x001D482A`, `0x001D4B1A` | `4D2E` | `0x1D4B1A`周辺は"SendVar..."等のASCII text。前二者も同一data-like region | data false positive |
| `0x001DD004` | `4E2E` | `0x1DCFF0`付近のmixed dataの後、ゼロword列に続く | data-like; executable根拠なし |
| `0x001979F6` | `4A2E` | `0x49xx`から`0x4Axx`へ連続するword sequence | table-like data |

`0x001550AA`以外は、現時点で文字列・連続word table・反復record・ゼロ領域などのデータ文脈を確認した。これらのwordが偶然SH-2 opcodeと一致しても、control-flow reachabilityがなければVBR設定命令とは扱わない。

### 9.4 現時点の結論と次の作業

- 正しいopcodeでのROM全域検索は完了した。
- 実行可能なVBR write命令はまだ確定していない。
- `0x001550AA` は前後のcode/data boundary、entry point、branch target、literal xrefを調べる必要がある。
- `0x0015E8C4`／`0x001D4B1A`等はASCII data内の一致であり、VBR write候補から除外する。
- ROM listingにないRAM-resident code／external boot／runtime patchからのVBR更新は未確認。
- `[VBR+0xFC]` の実値は依然未確定。C4B0との一致を示す証拠はない。

次は `0x001550AA` の実行可能性をcontrol-flowから判定し、ROM外のVBR初期化経路はruntime captureまたはRAM code evidenceが得られた場合にのみ追跡する。


## 10. Round 70追補 — 0x001550AA candidateのlocal branch target監査

private-data listing `0x154000–0x157FFF`（blob SHA-1 `94dc24d5e175f51374e9c481b0a7b628c461e7f4`）で、direct `BRA`／`BSR` displacementからtargetを算出し、`0x001550AA`と`0x001550C8`を照合した。

- `0x001550AA`をtargetとするdirect `BRA`／`BSR`は、このchunk内で未検出。
- `0x001550C8`をtargetとするdirect `BSR`を11箇所確認: `0x15525A`, `0x155294`, `0x1552D0`, `0x15543A`, `0x15549C`, `0x1554AE`, `0x155540`, `0x1555F2`, `0x15564E`, `0x1556E0`, `0x155872`。
- `0x001550C8`はR14/R13/R12/R11/R10等をstackへ保存するprologue-like sequenceから始まる。
- `0x001550AA`はこのfunction-like entry `0x001550C8`より前に位置し、word pairの並びもdata-likeであるため、VBR opcode候補は**データ内のopcode-shaped wordである可能性が高い**。

これは同chunk内のdirect branchのみの結果である。indirect transfer、別entryからのfall-through、別chunkにある複雑なcontrol-flowは未否定。従って `0x001550AA`を「確実に非実行」とは断定せず、VBR write候補としての優先度を下げる。

現時点ではROM内に実行可能と確定したVBR writeはない。`[VBR+0xFC]`のruntime targetは引き続き未解決。


## 11. Round 70追補 — 0x0015405Aの8 callsiteとR4/R5 reaching definition

private-data evidence:
- `0x150000-0x153FFF.txt`, SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`
- `0x154000-0x157FFF.txt`, SHA-1 `94dc24d5e175f51374e9c481b0a7b628c461e7f4`

`0x0015405A` はentry R4がzeroならcount byte `0x01079CEF`をzeroへresetし、entry R4がnonzeroかつcount<34ならentry R5 byteを `0x01079CCD+count` へappendする。Round 69で数えた8 callsiteについて、今回call直前のR4/R5を再構成した。

| callsite | transfer | entry R4 reaching definition | entry R5 reaching definition | static conclusion |
|---|---|---|---|---|
| `0x001532CA` | `JSR @R3` | delay slot `MOV R5,R4`; preceding `R5=0` | `0` | count reset |
| `0x0015330E` | `JSR @R3` | `R12`; caller routine entry R4を `0x0015327A` で保存 | `6` | R12!=0ならbyte 6をappend、zeroならreset |
| `0x0015353C` | `JSR @R3` | delay slot `MOV R11,R4`; `R11=R10=0` initialized at `0x00153526/0x0015352A` | `R11=0` | count reset |
| `0x00154260` | direct `BSR` | delay slot `ADD #6,R4`; R4は `R13+6`、R13はcaller entry R4を `0x0015420E` で保存 | `0` if `word[R13+0x2C] != 3`; `2` if equal 3 | R4 nonzero時、record field gateでbyte 0/2を選択 |
| `0x00154380` | direct `BSR` | delay slot `ADD #6,R4`; R4は `R13+6` | `1` if `word[R13+0x2C] != 3`; `3` if equal 3 | R4 nonzero時、同じrecord field gateでbyte 1/3を選択 |
| `0x001546B6` | `JSR @R3` | delay slot `MOV R5,R4`; preceding `R5=0` | `0` | count reset |
| `0x00154D84` | `JSR @R1` | `0x0015EAD0` loaded to R4 at `0x00154D5C` | delay slot `MOV R2,R5`; R2=`4` | pointer nonzero; byte 4 append |
| `0x00154E38` | tail `JMP @R1` | `0x0015EAD4` loaded to R4 at `0x00154E08` | `5` set at `0x00154E06` | pointer nonzero; byte 5 append |

Notes:
- `0x00154260`／`0x00154380`は同じrecord word `[R13+0x2C]` の `==3` 判定でR5 byteを二択する。R13の元pointer生成元と、そのrecord fieldの製品上の意味は未確認。
- `0x0015330E` のR12はroutine entry R4の保存値であり、nonzero条件とbyte 6のappendは静的に分離できるが、entry R4の上位生成元は未確認。
- `0x00154D84`／`0x00154E38` はliteral pointer `0x0015EAD0`／`0x0015EAD4` をR4へ置き、byte 4／5をappendする経路。
- これらはcallback slot setterのentry R4とは別のdataflowである。append byteの値をsetter登録targetやC4B0 pointerと同一視しない。

**更新された理解:** callback input byte bufferは単一の外部byte streamではなく、reset callsiteと条件付き／定数byte append callsiteの集合から組み立てられる。今回、静的に確認できたappend候補byteは `0,1,2,3,4,5,6`。ただしbyte 0はappend経路のR5候補であり、同callsiteでR4=0なら実際にはreset動作となる。byte 0のappend実行は未確認。


## 12. Round 70追補 — byte-6 producer routineのlocal caller境界

`0x0015330E` callsiteを含むroutineは、`0x00153274`付近からR14/R13/R12/R11/R10を保存し、entry R4をR12へ保持する。今回、`0x00153274`をdirect `BRA`／`BSR` targetとする命令を、branch displacementの到達範囲を含むadjacent listing chunks `0x150000–0x153FFF` と `0x154000–0x157FFF` で調べたが検出しなかった。

`0x1519CC`／`0x1519CE` に隣接halfword `0015 3274` が見えるが、周辺は `0x1519CA BSR 0x15192E` に続くinstruction streamで、`0015` と`3274`はそれぞれ命令としてdecodeされる。従って `0x00153274` absolute pointerの証拠には数えない。

この範囲ではroutineのdirect callerは未特定。indirect dispatch／computed target／runtime callback、または別のentry pathは未監査。従って `0x0015330E` のR12 nonzero gateは確認できるが、R12の実値とその上位callerは未解決のままとする。


## 2026-12-12 追加調査 — 0x0015405Aのconditional byte producer上位経路

対象ROM listing:
- `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x154000-0x157FFF.txt`
- blob SHA-1: `94dc24d5e175f51374e9c481b0a7b628c461e7f4`

### A. record-field分岐の直接callerとR4 provenance

#### byte 0 / 2 branch

- `0x0015412E` routine内の `0x001541CC` が `BSR 0x00154204`。delay slot `0x001541CE` は `MOV R12,R5`。
- 直前 `0x001541BA` は `BSR 0x001543B0`、delay slot `MOV R14,R4`。return後の `0x001541BE MOV R0,R4` により、`0x00154204` entry R4は `0x001543B0` の戻り値。
- `0x00154204` はentry R4をR13へ保持し、`0x00154250` で `word[R13+0x2C]` を読む。値が3ならR5=2、そうでなければR5=0を設定し、`0x00154260` で `0x0015405A` をcall。delay slot `0x00154262` でR4=R13+6。
- `0x001541C0` のTST後、R4がzeroでない経路だけが `0x001541C8–0x001541CC` に進む。従ってこのappend callは `0x001543B0` return pointerがnonzeroの場合に限定される。

#### byte 1 / 3 branch

- `0x001542B0` routine内の `0x001542CA` が `BSR 0x00154304`、delay slot `0x001542CC` は `MOV R14,R4`。
- その直前 `0x001542B6` は `BSR 0x00154628`。return R0を `0x001542BA MOV R0,R14` で保持し、nonzero経路から `0x001542CA` に進む。従って `0x00154304` entry R4は `0x00154628` return pointer。
- `0x00154304` はentry R4をR13へ保持し、`0x00154370` で同じ `word[R13+0x2C]` を読む。値が3ならR5=3、そうでなければR5=1を設定し、`0x00154380` で `0x0015405A` をcall。delay slot `0x00154382` でR4=R13+6。
- `0x001542B0` は `0x001542B6` の `0x00154628` returnがnonzeroのときだけ `0x001542CA` に進む。

### B. record tableの構造について確認できた範囲

- `0x001543B0` はliteral `0x010787FE` をR13へloadし、byte fieldを46-byte strideで走査する。`0x001543D4–0x001543E8` では該当record近傍のbyte/word fieldを更新し、helper `0x00154434` をcallする。
- `0x00154628` も同じbase `0x010787FE` を使い、46-byte strideで最大50 entryを走査する。各entryについてhelper `0x00145610` を呼び、その戻り値がzeroのentryを選ぶ形でR0へrecord baseを返す。該当entryがなければzeroを返す。
- よって、上記2系統が使うR13は、同じ `0x010787FE` base／46-byte stride record table内のrecord pointerとして扱える。offset `+0x2C` はrecord内の16-bit fieldである。
- ただし `+0x2C == 3` の製品上の意味、recordが表す対象、helper `0x00145610` の選択条件の完全な意味は未確定。ここではbyte producerの分岐条件としてのみ記録する。

### C. indirect entry 0x0015412Eの呼び出し元

- `0x00154F00` routineはliteral `0x001542B0` をR9へ、`0x0015412E` を `0x00154FC4` でR3へloadする。
- `0x00154F1C JSR @R9` は `0x001542B0` へのindirect call。delay slot `0x00154F1E` はR4=R14。
- `0x00154FCC–0x00154FD0` はR2をstackへpushした後、`0x00154FC4` でloadしたR3（`0x0015412E`）へ `JSR @R3`。call直前の引数はR4=R11、R5=R12、R6=R10、R7=R13で、stackにも1 wordを渡す。
- これは `0x0015412E` のROM内indirect callerを特定した結果である。ただし `0x00154F00` 自体の上位callerと、このroutineに入る引数の起点は未確認。setter `0x0015251C` への接続もない。

### D. 更新した判定

- 8 callsiteのうち、record fieldでbyteを選ぶ2 direct BSRは、caller routineとrecord pointerの生成元まで一段追跡できた。
- byte 0/2は `0x001543B0` return、byte 1/3は `0x00154628` returnをrecord pointerとして受け取る。両方とも `0x010787FE`／46-byte stride tableのrecordを参照する。
- `word[record+0x2C] == 3` がbyte選択条件であることは確認済み。fieldの意味は未確定。
- これらは `0x0015405A` → `0x00154108` のinput-byte dataflowであり、callback setterの登録値R4とは別経路。C4B0登録の根拠にはならない。

次は `0x00154F00` の上位callerと、`0x001543B0`／`0x00154628` が使うrecord tableの初期化・field writerを必要範囲に限定して追う。setter caller／登録R4の未解決状態は維持する。


## 13. Round 70追補 — 代替objectの同一chunk内+0x0C writer限定確認

調査追補日: 2026-12-12

参照:
- private-data listing: `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x148000-0x14BFFF.txt`
- blob SHA-1: `033624fd082949b345d76682c6e707db75da4270`
- 確認対象: chunk全体の `MOV.L Rn,@(disp,Rm)` store表記、および `0x001486EC-0x00148736` のobject field access

### 確認結果

- `0x00148720` の `MOV.L @(12,R14),R0` はobject+0x0Cのread。
- 同chunk内でoffset `+0x0C` を持つ `MOV.L Rn,@(12,Rm)` のstore表記は4件確認したが、すべてbase registerがR15でありstack spillである（`0x001480F4`、`0x00148790`、`0x00148A32`、`0x00148B74`）。
- `0x001486EC` のobject base R14に対しては、既知の `0x00148710`（+4）／`0x00148718`（+8）／`0x00148736`（+8）のstoreを確認。+0x0Cへの同形式のstoreはこのchunk内で検出しなかった。
- 従って、少なくともこの16KB chunk内の単純なdisplacement storeとしては、callback pointer field `object+0x0C` のwriterは見つからない。

### 限界・判定

この限定検索は、`ADD #12,Rn` 等で実効addressを先に生成してから `MOV.L Rm,@Rn` する形、indexed store、別chunkのinitializer、RAM/runtime writerを網羅しない。したがって+0x0C writer不存在とは結論しない。

**更新:** 代替object pathの+0x0Cは、`0x001486EC-0x00148736` 内ではread-only。さらに同一chunkの単純な `@(12,Rn)` storeもstack spill以外に未検出。R6 object生成元と外部writerは引き続き未確認である。


## 14. Round 70追補 — slot clearの上位初期化経路

調査追補日: 2026-12-12

参照ROM listing:
- `0x14C000–0x14FFFF.txt`, blob SHA-1 `d99a09a92fe94e3c946ca4e1509cfb687c3a66a7`
- `0x150000–0x153FFF.txt`, blob SHA-1 `99afc4e07ad787999596bf345ce297ba8a32107d`

### A. 新たに確認した呼び出し鎖

```
0x0014F414
  JSR @R3 [R3 = 0x001514B4]
    0x001514B4
      JSR @R3 [R3 = 0x001526D0]
        0x001526D0
          BSR 0x00152836
            0x00152848: MOV.L R7,@R3
              [R3 = 0x01079CF0, R7 = 0]
```

根拠:
- `0x0014F416`: literal `0x001514B4`をR3へload。
- `0x0014F418`: `JSR @R3)。delay slotはNOP。
- `0x001514B6`: literal `0x001526D0`をR3へload。
- `0x001514B8`: `JSR @R3`。delay slotはNOP。
- `0x001526E2`: `BSR 0x00152836`。
- `0x00152838`: literal `0x01079CF0`をR3へload。
- `0x00152848`: R7（このroutine内でzero初期化）を `@R3` へstore。

### B. この経路の意味

これはslot `0x01079CF0` のclear／初期化経路を、`0x0014F414` まで一段上流へ延長した結果である。setter chain `0x0015251C→0x00153AEA→0x001540BA` の呼び出しを示すものではない。従って、clear実行は確認できても、登録値の生成・登録条件・setter callerの証拠にはならない。

`0x001514B4` は `0x001526D0` の戻り値をR4へ移すが、slot clear側 `0x00152836` はR7=0を書き込む。ここでのR4はslotに保存されない。

### C. caller境界

- `0x0014F414` へのdirect BRA/BSRまたはliteral pointerは、今回照合したlisting群では未検出。
- 照合範囲は `0x100000–0x147FFF` の各16KB chunk、`0x14C000–0x14FFFF`、既取得の `0x148000–0x14BFFF`、`0x150000–0x153FFF`、`0x154000–0x157FFF`、`0x158000–0x15FFFF`。全ROM・RAM・runtime computed dispatchを網羅した検索ではない。
- `0x001514B4` は `0x0014F414` からのindirect callであることを確認したが、`0x0014F414` 自身の上位callerは未確認。
- `0x0015251C` setter thunkのcallerも依然未確認。今回の初期化経路とsetter経路は分離して扱う。

### D. 更新判定

**確認済み:** `0x0014F414→0x001514B4→0x001526D0→0x00152836` がslot clearへ到達するROM内経路。

**未確認:** `0x0014F414` の上位caller、setter `0x0015251C` のcaller、setter entry R4の生成元・実値、slotへの非zero登録条件。C4B0との接続は未証明。


## 15. Round 70追補 — 0x100000–0x17FFFF全chunkの参照再走査とfalse xref除外

調査追補日: 2026-12-12

private-data branch `data/split-rom-dump-0x4000` の `0x100000–0x17FFFF` を16KB単位の64 listing chunkで照合した。対象はsetter chain各entry `0x0015251C`／`0x00153AEA`／`0x001540BA`、clear path `0x001514B4`／`0x001526D0`、および `0x0014F414`。

### A. 見つかった参照と除外

- `0x14F416` のliteral loadだけが `0x001514B4` を指し、`0x14F418 JSR @R3` で呼ぶ。これは§14で記録したclear path上位経路。
- `0x0014F414` を指すliteral pointer／direct BRA／BSRは、この64 chunk内で未検出。
- `0x0015251C` について、同アドレスを関数pointer値としてloadするxrefは未検出。
- `0x15234A D874` はPC-relativeで `0x15251C` の4 bytesを読み、値 `0xD32C432B` をR8へloadする命令である。これは `0x0015251C` というaddressをR8へloadする処理ではない。したがってsetter thunkへのfunction-pointer xrefとして数えない。
- `0x00153AEA`／`0x001540BA` への外部literal/direct branch referenceも、この範囲では未検出。

### B. 判定と検索限界

この結果により、`0x0014F414` の上位callerは `0x100000–0x17FFFF` 内では見つからず、setter thunk `0x0015251C` のcallerも同範囲では未特定である。これは当該範囲のlisting上のstatic xref結果であり、`0x000000–0x0FFFFF`、RAM-resident code、runtime-generated pointer、external entry、computed dispatchを否定しない。

**更新:** slot clearのROM内chainは確定したが、setter登録chainはまだcaller境界の外側にある。setter entry R4の生成元・登録値は未解決。C4B0への接続は未証明。


## 16. Lower ROM range independent xref check (0x000000–0x07FFFF)

Round 70追加検証。private-data branch `data/split-rom-dump-0x4000` の `ram-dumps/chunks-0x4000-0x00000000-0x00080000/` にある32 chunk（各0x4000 byte）を個別に取得し、setter／callback関連addressの参照を再走査した。

対象:
- setter trampoline: `0x0015251C`, `0x00153AEA`, `0x001540BA`
- clear helper: `0x001514B4`
- C4B0 candidate: `0x0010C4B0`

検索条件:
- listing上のaddress文字列（上記5 address）
- 32-bit absolute addressを構成し得る隣接halfword pair `0015 / 251C` および `0010 / C4B0`（前後行を含めて照合）
- 各chunk全行を対象。32 chunkすべてで一致なし。

**結果:** `0x000000–0x07FFFF` から上記setter／clear helper／C4B0への明示的なliteral参照またはlisting上のdirect target表記は検出されなかった。これは下位ROM範囲についての追加negative evidenceであり、既存の全ROM範囲監査を置き換えるものではない。

**制約:** computed address、register-indirect dispatch、runtime-built table、RAM-resident code、外部entryはこの文字列／隣接halfword走査では捕捉できない。従ってsetter caller不在やC4B0非登録を証明しない。setter entry R4およびslot runtime valueは引き続き未確認。

データ出典: `S-MU2000-private-data/ram-dumps/chunks-0x4000-0x00000000-0x00080000/`（branch `data/split-rom-dump-0x4000`）。


## 17. VBR=0時の+0xFC vector table entry照合

調査追補日: 2026-12-12

§8–§10で残っていた `0x000423E8` の `long[VBR+0xFC]` targetについて、ROM先頭のvector table相当領域と、offset `0xFC` が指すhandler候補を照合した。

### A. ROM address 0x0000–0x00FFの値

参照listing:
- `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x000000-0x003FFF.txt`
- blob SHA-1: `d60a61c8102779c01b026102ebeaec78be3bf217`

big-endian 32-bitとしてoffset `0xFC` の2 wordを読むと:

- `0x0000FC: 0004`
- `0x0000FE: 0B18`
- 合成値: `0x00040B18`

従って、**VBRが0である場合に限り** `long[VBR+0xFC] = 0x00040B18` となる。

### B. 0x00040B18のentry確認

参照listing:
- `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`
- blob SHA-1: `7c5a4f43c8a279cf7466f9462821438d64b96034`

`0x00040B18` は実際のinstruction sequenceで始まり、最初にR0をstackへ保存し、`0x00040770` のwordを読んでSRへ設定する。その後register saveを行い、entry R0をR8へ保持してexception/status値に応じたbranch・table dispatchへ進む。これは単なる未使用データaddressではなく、handler-like code entryである。

### C. 判定と限界

- VBR=0という条件下では、VBR+0xFC targetは `0x0010C4B0` ではなく `0x00040B18` となる。この条件下のvector routeはC4B0 caller候補から除外できる。
- ただし、このlisting調査だけでは実機のVBR runtime値が0であることを証明しない。
- §9の正しいopcode `4n2E/4n27` によるROM全126 chunk監査では、実行可能なVBR writeはまだ確定していない。RAM-resident code、外部boot処理、runtime patchは未確認。
- よって `0x000423E8` の実targetは依然runtime VBR値に依存する。今回の結果は「VBR=0ならtarget=0x00040B18」という条件付き確定であり、実行時targetの確定ではない。

次に必要なのは、実機VBR値またはVBR設定／保持条件の一次根拠を得ること。これが得られるまでは、5つのR4=20 callsiteをC4B0 callerと扱わない。


## 18. Round 70追補 — boot pathと0x40B18 handler entryの役割確認

調査追補日: 2026-12-12

参照listing:
- `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`
- blob SHA-1: `7c5a4f43c8a279cf7466f9462821438d64b96034`

### A. boot path 0x040100

- `0x040100` はPRを保存し、SRを読み出してmask／ORした値を `LDC R0,SR` で設定する。これはSR設定でありVBR設定ではない。
- `0x04010C` から `0x040148` まで複数の初期化routineを呼び、`0x04014A–0x04014E` でliteral `0x00040C5C` へjumpする。
- `0x040150–0x040166` と `0x040176–0x04018C` はROM上のtable/pointerを使うcopy loop、`0x040168–0x040174` は `0x01000000` から `0x0107FFFF` までのlongword clear loopとして読める。
- `0x040192–0x0401A0` は `0xF000` から `0xF3FF` の範囲をclearする。
- このentryと上記の連続範囲ではVBR writeを確認しない。既存§9の全126 ROM chunk opcode auditとも整合するが、RAM codeや外部boot処理を含む実機全体でVBRが設定されないという証明ではない。

### B. 0x00040B18の処理形

- `0x040B18` はR0をstackへ退避し、`0x00040770` のwordをSRへ設定した後、register群を保存する。続いてentry時のR0をR8へ保持する。
- handler内では `0x00040770` を基点とするcontrol/state fieldsを読み、R8の値に応じてROM table `0x00040664` または `0x00040770` 内のtableを使ったindirect dispatchへ進む。
- `0x040B80–0x040B8C` はR8からindexを計算し、`0x00040664` のtable entryをR11へ読み込んでindirect callする。別branch `0x040BA4–0x040BAE` もstate structure内のtableからtargetを読みindirect callする。
- 従って `0x00040B18` は単純なreturn stubや未使用dataではなく、status/event値を受けて複数のhandlerへ振り分けるdispatcher-like entryである。個々のevent codeやhandlerの製品上の意味は未確定。

### C. VBR調査への影響

- §17の条件付き結論は維持する: VBR=0なら `long[VBR+0xFC]` は `0x00040B18`。
- 今回のboot path確認では、少なくとも `0x040100–0x0401A0` の初期化列にVBR writeは見つからず、`0x040C5C` へ制御を渡す。
- ただし、VBR reset value、ROM entry以前のboot処理、外部／RAM codeによる変更は確定していない。よって実機VBR=0とは断定せず、`0x000423E8` のruntime targetも未確定のままとする。
- 5つのR4=20 callsiteをC4B0 callerとみなす根拠は増えていない。

次は、SH-2 CPU／MU2000 boot仕様の一次資料でVBR reset・初期化条件を確認するか、実機状態のVBR値を取得できる証拠を探す。VBR値が確定するまではconditional resultとして扱う。


## 19. Round 70追補 — SH7043 reset仕様によりVBR初期値を確定

調査追補日: 2026-12-12

一次資料:
- Renesas, SH7040, SH7041, SH7042, SH7043, SH7044, SH7045 Group Hardware Manual, Rev.6.00 (2003-05), document REJ09B0044-0600O.
- 公式PDF: https://www.renesas.com/en/document/mah/sh7040-sh7041-sh7042-sh7043-sh7044-sh7045-group-hardware-manual
- §5.1.3 Table 5.3–5.4 (printed pp.89–90), §5.2.1–5.2.2 (printed p.91)。
- 対象MU2000のCPUはSH7043系（SH-2 core）。同manualはSH7043を明示的な対象型番に含む。

### A. Hardware reset semantics

- Renesas manual §5.2.1は、power-on reset時にVBRを H'00000000 へclearすると明記する。
- §5.2.2はmanual reset後もpower-on resetと同様に処理すると説明する。従って両reset経路で、reset exception processing開始時のVBRは0。
- §5.1.3 Table 5.3では、vector offset H'000000FC–H'000000FF はvector number 63、sourceは「Trap instruction (user vector)」と定義される。
- Table 5.4ではaddress error／interrupt／instruction exceptionのvector addressを VBR + vector offset と定義する。

### B. Firmware pathとの照合

- 0x000423E8 は MOV #-4,R0 → EXTU.B R0,R0 によりR0=0xFCを作り、STC VBR,R1 → ADD R0,R1 → MOV.L @R1,R1 → JMP @R1 を実行する。従って参照先は正確に long[VBR+0xFC]。
- これはSH7043 vector tableのuser trap vector #63を読む処理に一致する。
- ROM listingの 0x0000FC:0004／0x0000FE:0B18 はbig-endian longword 0x00040B18。
- よって、通常のpower-on resetまたはmanual reset後、VBRがソフトウェアにより変更されていない状態なら、0x000423E8 は 0x00040B18 へjumpする。

### C. 既存調査との統合判定

- §9のROM全126 chunk auditでは、SH7043のVBR write形式 LDC Rm,VBR (4n2E)／LDC.L @Rm+,VBR (4n27) に該当する実行可能なVBR設定は確認されていない。
- §18で確認したreset startup 0x040100–0x0401A0 にもVBR writeはなく、SR設定後に初期化routineを経て 0x00040C5C へ移る。
- したがって、**標準reset boot後のVBR=0はCPU仕様で確定し、ROM内のVBR再設定も未検出**。この組合せから、通常のfirmware実行時もVBR=0が維持されるという強い静的根拠が得られた。
- ただし、ROM外のRAM-resident code、debugger、外部boot／runtime patchによる変更可能性までは否定しない。実機register captureがないため「全runtime状態で絶対に0」とはしない。

### D. 0x40B18／C4B0への影響

- 0x000423E8 のVBR indirect targetは、標準reset bootでは 0x00040B18 と判断できる。従って 0x0010C4B0 がこのvector slotの直接targetである可能性は除外できる。
- vector #63のhandler 0x00040B18自身はstate／tableに基づく後続dispatchを行う。C4B0がその下流targetに含まれるかは別問題で、まだ未確認。
- 既存5箇所のR4=20 callsiteはvector #63 wrapperへのcallsiteであり、C4B0直接callerとは扱わない。

**§17–§18の「実機VBR値未確定」は、SH7043 reset後の初期値については本節で更新する。** 未解決として残すのはreset後のsoftware/runtime overwrite可能性と、0x40B18内部の下流dispatch先である。

次は 0x00040B18 の実際の入力register／stack frameと、R8=0xFCの分岐経路を追い、vector #63 handlerの到達先を限定する。


## 20. Round 70追補 — vector #63 wrapperがR0を上書きする点と実際のhandler dispatch

調査追補日: 2026-12-12

### A. 0x423E8 wrapperのR0 def-use訂正

- `0x000423E8` は例外entryそのものではなく、VBR+0xFCのvector entryを読むwrapperである。
- `0x423EA` でR0=-4、`0x423EE` でEXTU.BによりR0=0xFCを作り、`0x423F2–0x423F6` で `long[VBR+0xFC]` をR1へ読む。
- 重要: `0x423F8` の `MOV.W @(2,PC),R0` はliteral `0xFEF1` をR0へロードし、次の `0x423FA JMP @R1` の前にR0を上書きする。従ってtarget handler entry時のR0は0xFCではなく、SH-2 MOV.Wのsign extension後の `0xFFFFFEF1`。
- 以前の「handler内R8=0xFC経路を追う」は誤り。0xFCはvector table offsetであり、handlerに渡すselector値ではない。§19末尾の次工程記述を本節で訂正する。

### B. 0x40B18のselector計算とtable entry

- `0x40B18` はR0をstackへ退避し、SR設定後に復元し、`0x40B48 MOV R0,R8` でR8へ保存する。したがってR8=`0xFFFFFEF1`。
- `0x40B70 CMP/PL R8` はnegative値のためpositive branchを取らない。
- `0x40B74` は `0xFEFF` をR0へsign-extend。続く `CMP/HI R0,R8` と `CMP/HI R8,R0` の比較では、R8=`0xFFFFFEF1` は範囲 `0xFFFFFED9..0xFFFFFEFF` 内に入るため、境界外branchを取らずtable dispatchへ進む。
- `0x40B84–0x40B8A` の計算は `(0xFEFF - 0xFEF1) * 4 = 0x38`。table base `0x00040664` のentry index 14、address `0x0004069C` を読む。
- listingの `0x4069C:0004` / `0x4069E:18A0` はbig-endian longword `0x000418A0`。よって標準reset vector pathの次段targetは `0x000418A0`。

> **Round 72追記:** `0x418A0` のhelper chainを `0x41A44`／optional `0x41BD0`／`0x420B8`／`0x42124` まで確認。R4=20は下位nibbleがzeroの分岐で `0x420B8` へR3として渡される。handler復帰後の `0x41D24` には `long[R13+100]` のindirect callback gateがあるが、default descriptor `R13=0x40770` のtarget slot `long[0x407D4]` は `0xFFFFFFFF`。startupでは `byte[R12+10]` を0初期化し、`0x41E50` は `0x407D8/0x407DC` のsentinelによりenable flagを立てない。flag0側は固定routine `0x42204` でcontextをresetし、`byte[context+8]` のnonzero待ちloopへ進む。確認したchainにC4B0をcall targetとする箇所はない。runtime VBR／context stateは未取得。詳細は [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md)。

### C. 0x418A0の確認範囲

- `0x418A0` は `0x41A44` を呼ぶ。`0x41A44` は `long[ R13 + 0x58 ]` を読み、値が `0xFFFFFFFF` ならR0に `0xFFFFF9ED` を返し、それ以外は0を返す。
- `0x418A8` はその戻り値を検査し、非zeroならreturn側へ分岐する。zeroならR4等の追加条件を検査し、`R12/R13` 基点の状態構造を更新する処理へ進む。
- この経路はvector #63からstatus/state handlerへ入ることを示すが、現段階ではMU2000機能上の名称やC4B0への接続を証明しない。
- 従って更新後の静的chainは `VBR+0xFC → 0x40B18 → table[14] at 0x4069C → 0x418A0 → 0x41A44/state-dependent logic`。
- C4B0がこの下流state処理から呼ばれるかは未解決。次は `0x418A0` のR4/R12/R13入力由来と、`0x41A44` が読むstate fieldの初期化・更新箇所を追う。



## 21. Round 70追補 — vector #63 handlerのR12/R13はMMIO address table由来

調査追補日: 2026-12-12

- `0x40B4E` はliteral `0x00040770` をR13へロードする。
- `0x40B50` は `MOV.L @(52,R13),R12`。disp=52 bytesなのでROM data `0x407A4–0x407A7` を読む。listing halfword pair `FFFF F170` はbig-endian longword `0xFFFFF170`。従ってR12=`0xFFFFF170`。
- handler内の `0x40B52/0x40B5E` は `[R12+0x0A]` と `[R12+0x09]` をbyte access。 `0x40B64` は `[R12]` をlong readし、その値をpointerとして `pointer+0x0C` にR15を書き込む。
- `0x418A0` が呼ぶ `0x41A44` は `MOV #88,R0; MOV.L @(R0,R13),R0`。R13=`0x40770` なので実際のread addressは `0x407C8`。ROM data `0x407C8–0x407CB` = `FFFF F27C`、従ってread対象は `0xFFFFF27C`。
- 以上より`0x40770`はhandlerのstate structureそのものというより、少なくとも該当offsetにMMIO addressを保持するROM-side address tableとして使われる。R12と41A44のread先はそれぞれ `0xFFFFF170`、`0xFFFFF27C`。
- これらはmemory-mapped addressであることまではアドレス形状とaccess patternから支持されるが、SH7043 manual上のregister名・MU2000側の用途は未照合。意味付けは保留する。
- 既知5 callsiteはR4=20を維持してwrapperへ入り、wrapperがR0を`0xFEF1`へ置換する。よって `0x418A0` 到達時の引数組は少なくともR4=20、R12=`0xFFFFF170`、R13=`0x40770`。R0/R8 selectorは`0xFFFFFEF1`。
- 次はRenesas SH7043 hardware manualで`0xFFFFF170`／`0xFFFFF27C`のregister mappingを照合し、同時に `0xFFFFF170` のpointer read先の初期化箇所を調べる。C4B0との接続は依然未確認。




## 22. Round 70追補 — 0xFFFFF170 / 0xFFFFF27Cの正体を訂正（cache array / RAM overlay）

調査追補日: 2026-12-12

一次資料:
- Renesas, *SH7040, SH7041, SH7042, SH7043, SH7044, SH7045 Group Hardware Manual*, Rev.6.00, REJ09B0044-0600O.
- §9.1 Overview、§9.1.3 Table 9.1、§9.2.1、§9.3 Table 9.2／§9.3.1、§9.4.1–9.4.2（printed pp.155–160）。
- 公式PDF: https://www.renesas.com/en/document/mah/sh7040-sh7041-sh7042-sh7043-sh7044-sh7045-group-hardware-manual

### A. アドレス分類の訂正

- §9.3 Table 9.2はcache address arrayを `0xFFFFF000–0xFFFFF3FF`、cache data arrayを `0xFFFFF400–0xFFFFF7FF` と定義する。
- 従って `0xFFFFF170`（offset `0x170`）と `0xFFFFF27C`（offset `0x27C`）はいずれも**cache address array領域内**であり、通常の周辺MMIO register addressではない。
- §9.1 Overviewおよび§9.3は、cacheが使用されていない場合、tag/data array spaceをon-chip RAMとして利用できると明記する。
- CCRは `0xFFFF8740`（§9.1.3 Table 9.1）。power-on resetでは0に初期化されるが、manual reset／standbyでは初期化されない（§9.2.1）。cache enable bitはCS0–CS3およびDRAM spaceごとに定義される。
- §9.4.1–9.4.2によればcache有効中はCPU等からarrayへのwrite不可、read値もundefined。従って該当コードの通常read/writeが成立するには、アクセス時にcache arrayがRAMとして利用可能な状態（cache disabled）が必要となる。

### B. ROM側の直接的な使い方

参照listing: `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`（blob SHA `7c5a4f43c8a279cf7466f9462821438d64b96034`）。

- `0x041450`等はliteral `0xFFFFF170`をR12/R0へロードし、offset +8、+9をbyte read、+4をword readする。
- `0x0414BA`はbyte `1`を[base+9]へstore。+4がnonzeroの場合、`0x0414C2–0x0414C4`はlong[base]をpointerとして読み、そのpointer+0x0CへR15をstoreする。
- `0x04220C–0x042216`はbase `0xFFFFF170`に対し、+4へword 0、+8/+9へbyte 0、baseへlong `0xFFFFFFFF`、+6へword `0xFFFF`を書き込む。`0x04221C–0x042222`は+8 byteがnonzeroになるまでpollする。
- これらは同領域をfield付きRAM structureとして扱う命令列と整合し、通常の周辺registerという前回の解釈を否定する。
- `0x41A44`のread target `0xFFFFF27C`も同じcache address array領域に属する。ROM上のaddress tableがこのaddressを指定することは確定したが、当該fieldのwriterとruntime valueはまだ未特定。

### C. 訂正後の評価と未解決事項

- §21の「memory-mapped address／MMIO register候補」という分類は撤回する。正しくは**cache address arrayのRAM overlay候補**である。
- power-on reset直後のCCR=0はCPU仕様で確定。ただしmanual reset／standbyではCCRが保持されるため、あらゆる起動条件でCCR=0とは断定しない。
- 今回のROMコードがこの領域をread/writeすることは確認できたが、ROM全体でCCR `0xFFFF8740` を変更するwriterの有無、実行時CCR値、cache enable stateの遷移は未監査。
- 次はCCR addressへのwrite候補をROM全体で確認し、cache array RAM overlayの有効期間を絞る。また `0xFFFFF27C` のwriterと `0xFFFFF170` base structureのpointer field初期化元を追う。
- C4B0との接続は依然未確認。



### D. ROM内のRAM構造体としての追加裏付け

同じlistingのROM-side address table `0x00040770` を再確認した。

- `0x407A4`（table+0x34）= `0xFFFFF170`。
- `0x407C8`（table+0x58）= `0xFFFFF27C`。
- `0x0414BA`は`[0xFFFFF170+9]`へ1を書き、`[0xFFFFF170+4]`を確認したうえで、`long[0xFFFFF170]`をpointerとして`pointer+0x0C`へR15を保存する。
- `0x04220C–0x042216`は同baseの+4、+6、+8、+9とbase longwordを初期化し、`0x04221C–0x042222`は+8をpollする。
- `0x041A44`はtable+0x58から得た`0xFFFFF27C`をreadし、値が`0xFFFFFFFF`かどうかを判定する。従ってこれは周辺status registerではなく、cache-array RAM overlay内のRAM fieldとして扱われていると解釈するのが妥当。fieldの製品機能上の意味とwriterは未特定。

この追加確認により、§21のMMIO解釈の撤回はROM側の実際のload/store patternからも支持される。


### E. Cache Control Register（CCR）address literalの部分監査

- CCR address `0xFFFF8740`（SH7043 manual §9.1.3）を、ROM listingのbig-endian literal／隣接halfword pattern `FFFF 8740` として照合した。
- 今回の追加走査範囲は `0x000000–0x17FFFF` の96 chunk（各0x4000 bytes）。この範囲では該当literal／隣接halfword pairを検出しなかった。
- 未走査範囲は `0x180000–0x1F5FFF` の30 chunk。したがってROM全体でCCR address referenceが存在しないとは結論しない。
- このpattern scanは、別のbaseからの加算等でCCR addressを計算するcodeや、RAM/external codeによるwriteを除外しない。
- 既知のRAM-overlay access pathはcache disabled状態を要求するが、CCR runtime valueと全実行期間のcache enable stateは未確定。次は残り30 chunkの確認と、computed-address writerの可能性を評価する。
