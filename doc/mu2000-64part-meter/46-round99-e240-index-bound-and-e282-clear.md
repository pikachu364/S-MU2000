# Round 99 — E240 index bound and E282 initialization

調査日: 2026-12-15  
対象: private-data ROM disassembly listing `data/split-rom-dump-0x4000`  
対象chunk: `0x0D0000–0x0D3FFF`  
固定source commit: `4032712f56184d795e8d739036dd6b4915d524ab`  
製品ソース／ROM／RAM snapshotの変更: **なし**

## 1. 目的

Round 98で特定したE240 writerとE282 smoothingについて、index loopの上限、E282の初期化範囲、E240への代替store経路を命令列から確認する。ここではindexの上限を呼出元から独立に決めつけず、関数引数とループ比較を分けて記録する。

## 2. E282 66-byte clear helper

`0x0D1348` はliteral poolから `0x0043E282` をR4へロードし、R7に66、R5に0を設定する。loop bodyは3 byteずつ連続アドレスへzeroをstoreし、合計66 byteをclearする。さらにliteral `0x0043E2C7` をR3へロードし、R5=0をそのflag byteへstoreする（`0x0D1364–0x0D1368`。最後のstoreはRTS delay slot）。

このhelperは、呼出側の `0x0D132E` と `0x0D1336` からBSRされる。したがってE282の66-byte clearは静的に確認できるが、各callerの条件を追わずに「毎回のmeter更新で必ずclear」とは結論しない。66 bytesという範囲は配列サイズの証明ではなく、helperがclearする長さである。

## 3. E240 writer loopのindexとbound

`0x0D136A`以降のroutineで確認した命令:

- `0x0D136E`: caller引数R4の下位byteをR2へ取り出す。
- `0x0D1372`: R1へ64を設定。
- `0x0D1376`: loop index R14を0で初期化。
- `0x0D1392`: selector byte `0x0042158F` とR1=64を比較する。これはselector値のrange分岐であり、index loopの終端比較ではない。
- `0x0D1396`: R2（最初にR4から取り出した引数byte）をstack+8へ保存する（conditional branchのdelay slot）。
- `0x0D167A`: R14を1増加。
- `0x0D167C–0x0D1682`: R14をstack+8のR2と比較し、R14がbound未満なら `0x0D1424` へ戻る。

従って、このroutineのindexは0から始まり1ずつ進み、loop終端はcallerがR4で渡した下位byteに依存する。R1=64はselector range checkに使われており、それ自体をloop boundと読んではならない。callerがR4へどの値を渡すか、各modeでboundが何になるかは今回未追跡。**64 indexすべてを毎回処理する証拠とはまだ言えない。**

## 4. E240への複数のstore path

`0x0D140C`で `0x0043E240` をR13へロードし、loop index R14をdestination offsetとして使う。少なくとも次の経路を確認した。

1. PartAssign／state gate後、`0x0D1498` または `0x0D14AE` が `0x000C0C18` をcallし、戻り値R0を `E240 + R14` へbyte storeする（`0x0D14A0`／`0x0D14B6`）。
2. 別branchではlocal buffer `R9 + R12 + R14` からbyteを読み、`0x0D1528`で `E240 + R14` へstoreする。
3. `0x0D152C–0x0D156E` は `0x0043E00C` のindex別byteを参照し、条件成立時にE240[index]へ加算し、127を上限としてclampする。
4. `0x0D1574–0x0D1588` はE240[index]とE282[index]を平均し、E282[index]へstoreする。

これらは同じE240配列に対する別の処理段階／branchであり、E240を単一の単純なcopy destinationとみなさない。

## 5. 0x00402DD8との関係

今回も `0x0D0000–0x0D3FFF` chunk内で `0x00402DD8`、`0x00002DD8`、`0x00400000` のliteral表記を検索したが、該当するRAM source address／base literalは見つからなかった。これは当該chunkのlisting literal検索に限定される。別chunkのpointer setup、base+offset、register-indirect、computed addressは未確認。

したがって、C++ `METER_SRC=0x2DD8` のsource commentと、ROM側E240/E282 pipelineの接続は依然として未証明。source commentを根拠にFirmware ROMのreader/writerと断定しない。

## 6. 現時点の結論

- `0x0D1348` はE282の66 bytesをzero clearし、E2C7 flag byteもzeroにする。helperは少なくとも2 callerから呼ばれる。
- E240 writer routineのindexは0から1ずつ増えるが、loop boundはcallerのR4下位byteに由来する。R1=64はselector range check用であり、loop boundではない。
- E240には計算結果、local buffer byte、E00C gateに基づくstep updateという複数のstore pathがある。
- E240/E282のindex値が製品上のどのパート／表示モードに対応するか、各callerが渡すbound、全64 indexの実行時更新、meter値の単位は未確定。
- `0x00402DD8`とのROM上の接続は未確認。直接literal xref未検出というRound 98の結論を維持する。

## 7. 次の作業

1. `0x0D136A` routineの全callerを調べ、R4引数が16／32／64 modeでどう設定されるか確認する。
2. `0x0D1348`の2 callerの条件を追い、E282 clearが起きるタイミングを特定する。
3. `0x0D1768`、`0x0D1F88`、`0x0D27BC`等のE240/E282 callerごとにindex rangeとmodeを整理する。
4. ROM listing全体でRAM base pointer setupと `+0x2DD8` offset accessを追跡する。
5. Note On／Note Off時系列のRAM captureでE240/E282の実更新範囲を検証する。

## 8. 参照

- [Round 98 — full-ROM literal xref audit](45-round98-00402dd8-full-rom-literal-xref-audit.md)
- [Round 97 — runtime capture plan](44-round97-64part-meter-runtime-capture-plan.md)
- [Current findings](CURRENT-FINDINGS.md)
- [Technical index](TECHNICAL-INDEX.md)
