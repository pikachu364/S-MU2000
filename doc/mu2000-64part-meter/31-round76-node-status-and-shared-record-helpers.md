# Round 76 — VBR handler node status wordとshared record helpers

調査日: 2026-12-13
対象: 0x000418A0、0x00041BD0、0x00042010、context 0xFFFFF170、record table 0xFFFFF1B4
private-data branch: data/split-rom-dump-0x4000
source listing: ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt
blob SHA-1: 7c5a4f43c8a279cf7466f9462821438d64b96034

## 1. Round 75からの重要訂正 — status wordのbase

Round 75に「word[context+8]」と書いた箇所があるが、これは誤り。VBR handler 0x418A0は次の順にpointerを取得する。

    0x418C4  MOV.L @(0,R12),R0
    0x418C6  MOV   R0,R8
    0x418CC  MOV.W @(8,R8),R0

R12=0xFFFFF170なので、R8=long[0xFFFFF170]。従って0x418CCが読むstatus wordは word[long[0xFFFFF170]+8] であり、word[0xFFFFF178]ではない。

同時に、return dispatcherの0x41D28はbyte[0xFFFFF178]を直接読む。これらは別オブジェクト上の別フィールドである。

また、startupの0x41EA8がbyte[0xFFFFF179]=1とするのもcontext fieldの初期化であり、node status wordのlow byteを初期化しているわけではない。Round 75の「+9 low byteとしてstatus wordに含まれる」という説明も撤回する。

## 2. 0x41BD0の呼び出し元

ROM listing内で0x00041BD0へのliteral-load callsiteを6箇所確認した。

| callsite | caller周辺のstatus source | R1 | R2 | helper後 |
|---|---|---|---|---|
| 0x40E06 | word[R10+8] & 0x0010 | context+4 word | R10 node/state pointer | node status mask 0xFFEF、OR 0x2020。その後0x4216C |
| 0x40F24 | word[R8+8] & 0x0010 | R4-derived value | R8 record/node pointer | byte[R8+11]更新後、0x42010 |
| 0x41518 | word[R8+8] & 0x0010 | context+4 word | R8 node/state pointer | status mask 0xFFEF、OR 0x0120 |
| 0x417DE | word[R10+8] & 0x0010 | context+4 word | R10 node/state pointer | status mask 0xFFEF、OR 0x0420。その後0x421B8 |
| 0x4186A | word[R10+8] & 0x0010 | context+4 word | R10 node/state pointer | status mask 0xFFEF、OR 0x0820。その後0x4216C |
| 0x418EC | word[R8+8] & 0x0010 | context+4 word | R8 = long[context+0] | status wordを更新し、0x420B8をcall |

従って0x41BD0はVBR default handler専用ではなく、複数のnode/record処理経路から共有されるhelperである。各callsiteでR2が指すobjectの実際の型・共通layout・意味はまだ完全には確定していない。

## 3. VBR handlerでの正確な条件

0x418A0内の関係は次のとおり。

1. 0x418C0: word[context+4]をR10へ取得。
2. 0x418C4: long[context+0]をR8へ取得。
3. 0x418CC: word[R8+8]を読む。
4. 0x418CE: TST #15,R0。node status wordのlow nibbleを検査。
5. low nibbleがnonzeroならword[R8+8]を1減算し、handlerはreturn。record helperへ進まない。
6. low nibbleがzeroならR9にstatus wordを保持し、R4==0なら別return path。
7. 0x418E8: TST R9,#0x0010。bit 0x10がclearなら0x41BD0をskip。setならcallする。
8. helper後、0x418FC–0x41902でstatus wordからbit 0x10をclearし、0x0220をORする。
9. 0x41904で0x420B8をcall。R1=R10（context+4由来）、R2=R8（node/state object）、R3=R4。

従って、VBR handlerのrecord helper実行条件は少なくとも次のAND条件:
- word[long[context+0]+8] & 0x000F == 0
- R4 != 0
- word[long[context+0]+8] & 0x0010 != 0

ここでstatus wordはcontext領域ではなくnode/state object側にある。R4の実行時値はdefault vector routeで20とする既存調査結果を前提にする。

## 4. 0x42010もcontext+8 gateのwriter

Round 75は0x41BD0をbyte[0xFFFFF178]のwriterとして記録したが、別helper 0x42010も同じbyteを書き込む。

0x42010:
- 0x42014: byte[R2+11]をindex R4へ読む。
- 0x42018–0x42020: descriptor R13+60のtable entryを選択。
- 0x42022: table entry word+2を検査し、bitmap／record側の処理を分岐。
- 0x4206A–0x42082: context+6とR4を比較し、条件成立時にbyte[context+8]=1をstoreし、word[context+6]=R4を更新する。

0x42010のROM内callsiteは6箇所:
0x40F30、0x410C2、0x41222、0x412B0、0x41358、0x4167A。
このhelperも共有処理であり、VBR handler内から直接callされるわけではない。VBR handlerは0x420B8をcallする。0x420B8は0x42124等のrecord/list更新処理を呼ぶ。

したがって0xFFFFF178は少なくとも0x41BD0と0x42010の双方から設定されるstate byteである。実機でどちらのwriterが最後に値を設定したかはRAM traceなしでは特定できない。

## 5. status bit 0x10の意味

確認できたのは、各callerがnode/record objectのword[object+8]のbit 0x10を検査し、set時に0x41BD0をcallすること、そして複数callerがhelper後に0xFFEF maskで同bitをclearすること。

この挙動からbit 0x10は処理対象nodeのpending/eligible状態を示す可能性があるが、正式な意味・どのroutineがbitをsetするかは未確定。caller後処理で設定される0x2020、0x0120、0x0420、0x0820はcaller固有の状態遷移値であり、bit 0x10のwriterを示すものではない。

## 6. 確認済み／推定／未解決

### 確認済み
- handlerのnode pointerはlong[0xFFFFF170]。
- handler status wordはword[long[0xFFFFF170]+8]。context+8 byte gate 0xFFFFF178とは別。
- 0x41BD0は6 callsiteから呼ばれるshared helper。
- 0x42010も6 callsiteを持ち、byte[0xFFFFF178]を条件付きで1にする。
- 0x41BD0もbyte[0xFFFFF178]を条件付きで1にする。
- 0x418A0はnode status wordのlow nibble、R4、bit 0x10でrecord helper pathを選ぶ。

### 推定
- word[object+8] bit 0x10はnode/record処理のpending/eligible flag。
- 0xFFFFF178は複数record helperからreturn dispatcherへ伝達される共通pending-state gate。

### 未解決
- bit 0x10をsetするwriterとその上位caller。
- long[0xFFFFF170]の実機値・lifetime、およびpointed objectの完全layout。
- 0x41BD0／0x42010の全callerでR2が指すobject familyの共通性。
- 0xFFFFF178をclearする全writerと複数writer間の優先・順序。
- 0xFFFFF1B4 record entry各fieldの意味、0xFFFFF27C list/stateのnode/link layout。

## 7. 次の作業
1. word[object+8] bit 0x10をsetする全writerをROM範囲で追跡する。bit clearの0xFFEF maskもxrefする。
2. 0x42010の6 callerについてR2/R4とcontext baseの由来を整理する。
3. 0x41BD0と0x42010が使うdescriptor +56/+60/+64のtable/bitmap/record entry layoutを比較する。
4. 0xFFFFF178のclear path（return dispatcher、startup、他helper）を全件整理する。
5. 実機captureではcontext pointer long[0xFFFFF170]、pointed object word[object+8]／byte[object+11]、context bytes +8..+11、record table先頭を同時取得する。

## 8. 変更範囲
- docs branchのみ更新。firmware/source code、feature branch、PR、mergeは変更なし。
- dump本体は公開文書へ複製せず、private-data pathとblob SHAで参照。
