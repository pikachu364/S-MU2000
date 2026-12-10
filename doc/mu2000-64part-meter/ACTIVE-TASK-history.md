# ACTIVE-TASK 完了ラウンド履歴

このファイルは、旧 ACTIVE-TASK.md に記録されていたRound 1～67の調査記録を、そのまま保存した履歴資料である。記載された「次」「未解決」「今後の作業」は各Round当時の記録であり、現在の作業指示ではない。現行状態は [ACTIVE-TASK.md](ACTIVE-TASK.md)、現在有効な結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) を参照する。

---

## 2026-12-10 Round 67 — 0x00162BC8 dispatch table entryを追加archiveから復元

- private-data branch `data/split-rom-dump-0x4000` のsource interval `[0x160000, 0x1F6000)` に含まれるchunk `0x160000-0x163FFF.txt` を確認。
- `0x0004B946` が参照する21-entry longword tableは `0x00162BBC` 基点。R4=3のentry address `0x00162BC8` のbig-endian longwordは `0x0004B83C`。
- source chunk `0x160000-0x163FFF.txt` のblob SHA-1は `694f272e4f97cf471ab794ba3aaf5c046a355e13`。target routine `0x0004B83C` の命令列を含むchunk `0x048000-0x04BFFF.txt` のblob SHA-1は `9af99a4befa72900cda32a7a36ed938def31aa4e`。
- 従ってRound 20／22の「entry実値未取得」「dump未収録」は後続archive拡張により解消済み。
- これはentryの実値とtarget code addressの確認であり、`0x0004B83C`の製品上の役割、元のstub groupとの正確な関係までは確定しない。
- `0x0012CFB8`の上位caller、record base生成元、record `+0xF6` writer、PART+／PART-操作時の実行traceは引き続き未解決。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[08-history](08-dispatch-stub-registration-followup-history.md)。製品ソース・private-dataは変更していない。

## 2026-12-10 Round 65 — dispatch entryの境界表記を訂正

- `0x0012CF98`は `0x0012CF96 RTS` のdelay slotにある `MOV.L @R15+,R14` であり、独立entryではない。
- `0x0012CF9A`が `0x000CA0D0` へのhandler entry、`0x0012CFB8`が `0x000D0C40` へのstub entry。
- 以前の「CF98 entry／arm」という表記は誤記として訂正。処理の引数生成式は変わらない。
- 上位ROMに見える `0012 CF9A`／`0012 CFB8` の連続wordはSTC／OR.Bの命令列であり、32-bit function pointerではない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.78。§21.24.65のdelay-slot訂正を優先する。

## 2026-12-10 Round 64 — 上位ROMとRAM snapshotを含めてCFB8 callerを再探索

- 低位ROM `0x00000000–0x160000` と上位ROM `0x160000–0x1F6000` を検索。実entry `0x0012CF9A`／`0x0012CFB8` を指す有効な32-bit absolute pointer pairは未検出。computed/runtime dispatchは否定しない。
- 表記訂正：`0x0012CF98`は`0x0012CF96 RTS`のdelay slotであり、`0x0012CF9A`が`0x000CA0D0`側のhandler entry。
- `0x000D0C40` の明示literal参照は `0x0012CFBA` の1件（literal storage `0x0012D028`）。
- 保存済み7 RAM snapshotでは、`0x00428D64 + index*0x134` の64-recordすべてで `+0xF6=00`。この64-record arrayをCFB8のsource baseとする仮説は、PART+ snapshotのselector値を説明しない。
- 同7 snapshotのRAM内に、`0x0012CFB8`／`0x0012CF9A`／`0x000D0C40`／`0x000D0C8A` のbig-endian 32-bit pointer sequenceは見つからなかった。
- 別reader `0x0011EF6E` はR4+0xF6から32 bytesを読み、条件成立時に `0x00428D64` 基点のrecord列へstride `0x134` で転送する。`0x0012CFB8`とのcaller接続は未確認。同じoffsetだけで同じ構造とは判断しない。
- PART- snapshot／操作前後差分は現行ram-dumps一覧にない。PART+／PART-が共通処理か別処理かは未確定。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.77。

**次:** 64-record array以外のrecord base候補、`record+0xF6` writerと上位callerを調査。PART- snapshotが追加されればPART+と同条件で比較する。

## 2026-12-10 Round 63 — D0C8A helper gateとdispatch entryを再照合

- `0x000CF044`は `0x0043DAC0=00` または `03–FF` で1、`01`で2、`02`で3を返す。PART+ snapshot 7点のDAC0=00はwriter gate通過条件と整合するが、実行traceではない。
- `0x0012CFB8`は `byte[record+0xF6]` をR4へ渡して `0x000D0C40`へtail dispatchする。
- 隣接する `0x0012CF9A` は `record+0xDE`／`+0xDD`／`+0xF6`を使う別entryで、`0x000CA0D0`へtail dispatchする。D0C40のcallerと混同しない。
- `0x0012CFB8`の上位caller／callback登録元、record pointer生成元、`record+0xF6` writerは未解決。明示literal参照の未検出はcomputed dispatchを否定しない。
- PART+ snapshot値はD0C40の入力許容範囲と状態条件に整合するが、実際のwriterは未確定。PART- snapshot、操作前後差分、実行traceも未取得。PART+／PART-が共通処理か別処理かは保留。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.76。

**次:** CFB8を選択するdispatch/callback登録元、record base生成元、record+0xF6 writerを追跡。PART- snapshotと単発操作差分を比較する。



## 2026-12-10 Round 62 — 0x000D0C8Aのdispatch入口とR14入力条件を追跡

- `0x000D0C8A`は独立関数ではなく、`0x000D0C40`内のR14→`0x0042158F` byte store。
- 明示的dispatch siteは`0x0012CFBA`。literal `0x000D0C40`をR3へロードして間接JMPし、delay slotで`byte[record+0xF6]`をR4へ渡す。
- `0x000D0C48` delay slotでR4をR14へ保持。helper `0x000CF044`の戻り値が1、R14<=65を満たさない場合はstoreしない。
- `0x0043E23A`が55の場合はR14>=64も拒否。それ以外の状態では追加状態処理後または直接storeへ進む。状態0は`0x0043E095=2)、状態1は`0x0043DFF8`／`0x0043E0ED`をclear。
- full listingで`0x000D0C40`のliteral参照は`0x0012CFBA`の1件。上位caller、record pointer生成元、`record+0xF6` writer、PART+／PART-との動的接続は未解決。computed dispatchは否定しない。
- PART+ snapshot値00/10/20/30/40/41はwriterの許容範囲と整合するが、実行traceなしにこのwriterが書いたとは確定しない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.75。

**次:** `0x0012CF9A`の上位callerとrecord pointer R4の生成元を追い、`record+0xF6`のwriterを洗い出す。PART- snapshot／操作差分は別途必要。
## 2026-12-10 Round 66 — D0C8Aのcaller境界とPART接続を再整理

- `0x000D0C8A`は関数入口ではなく、`0x000D0C40`内の`MOV.B R14,@R2` store命令。caller探索の対象は`0x000D0C40` entry。
- 明示dispatch siteは`0x0012CFB8`のみ。delay slotで`byte[record+0xF6]`をR4へ読み、`0x000D0C40`へtail dispatchする。
- R4→R14→helper／65上限／`0x0043E23A` state gate→`0x0042158F`の経路をROM chunkで再照合。
- 低位／上位ROMの既存探索でも`0x0012CFB8`の上位callerと有効absolute pointer pairは未検出。computed/runtime dispatchは否定しない。
- 保存済み7 snapshotの`0x00428D64 + index*0x134` 64-recordでは全`+0xF6=00`。このrecord arrayをstub入力baseとする仮説ではPART+観測値を説明できない。
- PART+のwriter実行は未証明。PART- snapshot／単発操作差分も未取得。共通処理か別処理かは未確定。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.79。

**次:** `record+0xF6` writer、record base生成元、`0x0012CFB8`を選ぶ上位caller／runtime dispatchを追跡。PART- snapshotと単発操作前後差分を比較する。

# 現在の作業 — 64パートメーター調査

最終更新: 2026-12-10  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`  
詳細根拠: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.20～§21.21、§21.24.50～§21.24.72、[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)

## 2026-12-10 Round 61 — 0x0042158Fの別writerとsnapshot不一致を確認

- `0x000D3D1C`内の`0x000D3ED4`は`0x0042158F`へ`u8(0xF0 + 16*byte[0x0043DE52] + byte[0x0043DE50])`をstore。
- 同じ経路の`0x000D3EDA`は`byte[0x0043DE50]`を`0x0042158D`へstore。
- 既存PART+ snapshotではDE52=00、DE50=FFなので、このwriter式の出力はEFとなり、同snapshotで観測した2158F=00/10/20/30/40/41とは一致しない。
- よってこのpathは別stateのwriter候補。PART+時の値と整合する既知の直接store候補`0x000D0C8A`と区別し、実行traceなしにwriterを断定しない。
- §21.24.69のtable2 load addressと、selector>=64 branch時のR12解釈も修正。R14はloop前に0なのでR12=0。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.74。製品ソース変更なし。

**次:** `0x000D0C8A`のcallerとPART+イベントからR14へ至る値経路を追う。別writer`0x000D3ED4`のstate machineも必要な範囲で追跡する。

## 2026-12-10 Round 60 — 16-mode LCD lookup table 2組の実データを復元

- archiveの`0x1D0000-0x1D3FFF.txt`から`0x001D2860`と`0x001D2981`を含むデータを取得。
- 2 tableはbase差`0x121 = 17*17`、それぞれ289 byte／17×17。2つ目はodd address`0x001D2981`から始まる。
- `0x000D136A`は`selector*17+slot`で両tableを参照。table1 byteをupper buffer位置、table2 byteをlower buffer位置の期待値として使い、既存bufferと比較して差がある場合に`0x0043DC99`／`0x0043DCE9`の両source bufferへ書き込む。
- table bytesは`0x20`および`0x80–0xCF`。glyphの見た目・製品上の意味はCGRAM mappingとの照合が必要。
- 詳細：[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)。製品ソース変更なし。

**次:** `0x0042158F` writerとPART操作を照合してbank 0～3とA/B/C/Dを結び、CGRAM glyph定義から`0x80–0xCF`の表示内容を確認する。

## 2026-12-10 Round 59 — 16-mode selectorから64-entry mapping bankへの接続を確認

- 16-mode caller `0x000D1282–0x000D1286`はR5=8、R4=16で`0x000D136A`を呼ぶ。
- `0x000D138E–0x000D13A6`は`0x0042158F`を読み、64未満なら16で除算し、商×16をR12へ設定する。よってselector 0x00–0x0F→bank offset0、0x10–0x1F→16、0x20–0x2F→32、0x30–0x3F→48。64以上ならR12=0。
- `0x000D13A8`で`0x001291BE`を呼び、`0x001F528C` permutation経由の64-byte local bufferを生成する。
- 16-loop（R14=0～15）のfallback path `0x000D151C–0x000D1528`はlocal buffer index `R14+R12`を読む。従ってselectorの上位bank選択が64-entry mapping bufferから16件を選ぶ。
- 最初の16件は別途`0x000C0BDA`の3-slot候補経路も通り、戻り値が1でない場合に64-entry local bufferへfallbackする。
- 4 bankがGUI A/B/C/Dに対応する可能性は高いが、ラベルとの直接照合は未完了。後段のLCD位置変換ROM table `0x001D2860`／`0x001D2981`も別レイヤーとして未取得。
- 詳細：[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) §7。製品ソース変更なし。

**次:** `0x0042158F` writerとPART+／PART-操作を照合し、bank 0～3とGUIラベルの対応を確認する。並行して`0x001D2860`／`0x001D2981`を含むlistingを取得し、LCD位置変換を復元する。

## 2026-12-10 Round 58 — record +0xDB mapping-key writerを初期追跡

- `0x0013247E–0x00132482`はsource object `R14`先頭byteをrecord `R13+0xDB`へstore。
- `0x00132D3C–0x00132D42`はsource object `R13`先頭byteをrecord `R14+0xDB`へstore。
- `0x0013333C–0x00133348`はsource object `R13`先頭byteをrecord `R12+0xDB`へstore。
- `0x00133AE4–0x00133AF4`はsource object `R14`先頭byteをrecord `R13+0xDB`へstore。
- `0x00133130–0x00133148`ではrecord`+0xDB`をsource pointer`R13`先頭byteと比較する。
- よって`+0xDB`は複数のrecord population pathでsource object先頭byteから設定されることを確認。byteの製品上の意味（MIDI channel／panel part／A-D selector等）はまだ未確定。
- 詳細：[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) §6。製品ソース変更なし。

**次:** source object `R14/R13`の生成元と先頭byteのwriterを追い、`+0xDB`の番号体系を確定する。その後16-mode selector/slot tableとの接続を調べる。

## 2026-12-10 Round 57 — mapping table 0x001F528Cの実データとreaderを確認

- private-data branchのsource intervalが`[0x160000, 0x1F6000)`へ拡張され、`0x1F4000-0x1F5FFF.txt`を取得できることを確認。対象`0x001F528C`を含む。
- `0x001F528C`からの先頭64 byteは0x00～0x3Fを各1回含むpermutation。4つの16値bankそれぞれで、bank先頭の0値が1～9の後へ移動する順序。
- 続く64 byteは`40 41`と`7F`×62。readerのmapped-value <64判定ではinvalid扱いになる。
- `0x001291BE`はlogical index 0～63でtableを引き、mapped recordの`+0x131` byteを64-entry output bufferへ格納する。64 table valuesは全record indexを一度ずつ訪れる。
- `0x00122900` familyの複数routineもrecord`+0xDB`をlookup indexとして同tableを参照し、mapped valueが64以上ならrejectする。
- 製品上の意味（パネルpart番号／MIDI channel／A-B-C-Dとの対応）、16-mode側の追加selector tableとの接続、record`+0x131`の意味は未確定。
- 詳細：[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)。Round 56のarchive不在結論はsupersede。製品ソース変更なし。

**次:** `0x00122900` familyのrecord`+0xDB` writerを追い、lookup indexがどこで設定されるか確認する。次に16-modeの`0x000D136A`が参照するselector/slot tableとこの64-entry順序を接続する。

## 2026-12-10 Round 56 — mapping table 0x001F528Cのarchive収録範囲を監査

- source／private-data repositoryのcode searchとcommit searchで`1F528C`の一致は未検出。
- private-dataの6 branch treeを確認。`0x001Fxxxx`個別listingは`0x001F4FB7`までで、対象`0x001F528C`は未収録。
- split listingの元範囲は`[0x000000, 0x160000)`。manifestでは720,896行すべて分類済みだが、対象アドレスは元範囲外。
- `tools/dump/build_firmware.py`はローカルの`roms/mu2000_flash.bin`（4MB）を前提とする。純正imageは今回確認したrepository treeで未発見。
- よって64 entryのraw data、part対応、A/B/C/D対応、16-modeの並び替えは未確定。未収録範囲のため推測で補完しない。
- 詳細：[18-mapping-table-1f528c-archive-audit.md](18-mapping-table-1f528c-archive-audit.md)。

**次:** `0x001F528C`を含む純正Firmware raw imageまたはdisassembly listingが必要。入手後はentry幅を参照命令で確定し、64値→record index→part index→16-mode表示写像の順に復元する。製品ソース変更なし。

## 2026-12-10 Round 55 — D7>D6からnode cleanupへ進むsweepを確認

- `0x0012F0EE`は64 recordを逆走査し、D7>D6のrecordで`0x0012EFB8`を呼ぶ。
- `0x0012EFB8`はrecord`+0xF0`のnode listを走査し、node`+0x8F/+0x06/+0x07`等を条件に候補を選択・markする。内部で`0x0012EF4E`を呼ぶ。
- `0x0012EECC`は`0x0012F0EE`のnonnegative resultを`0x0012EEEA`へ渡す。`0x0012EEEA`はnode poolをたどり、`0x0012F452`→`0x0012ED88`のcleanupへ接続する。
- `0x0012ED88`は残るD6/D7 flagを解除し、nodeをunlinkする。partial cleanup後にD7だけ残る状態を後段sweepで回収する構造と整合する。
- 詳細：[17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md)。製品上のactivity名と実演奏中の発生条件は未確定。

**次:** `0x0012EFB8`／`0x0012EF4E`の候補選択条件、node`+0x73/+0x83/+0x84/+0x8F`の意味、D7 zero transitionと`+0x131` clear timingを追う。実演奏中traceが必要。ソース変更なし。

## 2026-12-10 Round 54 — D6/D7の異なるlifecycle phaseを確認

- registration `0x0012F634`はrecord D6/D7とnode flags +7/+6を同時set。
- partial cleanup `0x00132150`はnode +7に対応する`0x0012F5FC`でD6/global countをdecrementしてnode +7をclearし、`0x0012F452`で状態fieldをresetする。一方、visible sequenceは`0x0012F61C`を呼ばず、node +6/D7は残る。
- full cleanup `0x0012ED88`は`0x0012F5FC`→`0x0012F61C`を呼び、残っている両flag/counterを解除してからnode unlinkする。
- よってD6は先に解除され得るphase count、D7はnode list lifetime countという異なるlifecycleを持つ可能性が高い。製品上の意味（key-down/voice/release等）は未確定。
- meter source `+0x131`のgateはD7なので、D7が残るpartial cleanup後も更新条件は残る。
- 詳細：[16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md)。

**次:** `0x0012F452`のhelperがnode +6を間接変更しないか、D6 final-release helperの有無、D7のzero transitionとmeter source更新を追う。実演奏中trace必要。ソース変更なし。

## 2026-12-10 Round 53 — D7 decrementを含むcommon cleanup callerを特定

- `0x0012ED88`へのdirect callerを4箇所確認: `0x0012EF2A`（`0x0012EEEA`）、`0x001325DA`（`0x00132590`）、`0x00133D24`（`0x00133CDE`）、`0x00133DCA`（`0x00133D7C`）。
- `0x0012ED88`は`0x0012F5FC`→`0x0012F61C`を順に呼び、D6/global countとD7をdecrementしてからnode unlinkする。これらは両counterのpaired cleanup path。
- `0x00132150`は別pathで、visible sequenceは`0x0012F5FC`→`0x0012F452`。D7 decrementを含む`0x0012ED88`は通らない。全cleanup pathのcounter balanceは未確定。
- 詳細：[15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) §8。

**次:** `0x00132150`のnode flag後処理とspecial cleanupの意図、caller別にD7が減る条件を照合。D6/D7の初期化元と実演奏中traceを継続。ソース変更なし。

## 2026-12-10 Round 52 — per-record cleanup pathとcounter clearの未解決点

- `0x00132150`はrecord `+0xF0`のnode listを走査し、node `+0x06`がnonzeroのnodeで`0x0012F5FC`→`0x0012F452`を呼ぶ。見えているsequenceに`0x0012F61C`はないため、このcleanup pathだけでは`+0xD7` decrementは証明できない。
- `0x0012F594`はrecord `+0xF0/+0xF4` list headをzero化するが、`+0xD6/+0xD7`はclearしない。
- `0x00132150` callers: `0x0012CF3A`、`0x00130678`、`0x00130694`、`0x001321D8`、`0x00134420`、`0x001344B8`、`0x001344D0`。
- 現在確認したinitializer/cleanup内ではrecord `+0xD6/+0xD7`への明示的zero storeを発見できていない。global counterはzero化されるが、per-record counterの初期化元は未解決。snapshotでは全点zero。
- 詳細：[15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) §6～§7。

**次:** `0x0012F452`／indirect helperのnode flag処理、全cleanup pathでのD7 decrement、per-record counterの初期化元、global/per-record countの実行時整合を追う。ソース変更なし。

## 2026-12-10 Round 51 — counter readerとreset pathを確認

- `0x0012F0EE`はrecord index63→0をstride`0x134`で走査し、`+0xD7/+0xD6`をreadして比較条件に応じ`0x0012EFB8`を呼ぶ。caller`0x0012EECC`はnonnegative resultを`0x0012EEEA`へ渡し、node cleanup系へ接続する。
- reset sequence `0x0013207E–0x0013214C`でnode flagsをzero化、global`0x0042DBC4`をzero storeし、`0x001292D4`へtail-callして64 recordの`+0x131`をclearする。
- second initializer `0x00132950`は64 record／128 nodeを初期化し、global counterをzero化。direct caller`0x00131792`／`0x0013180E`を確認。
- 6 snapshotすべてでglobal word`0x0042DBC4`、record`+0xD6/+0xD7)、node`+0x06/+0x07`がzero。
- 詳細：[14-counter-reset-and-first-registration.md](14-counter-reset-and-first-registration.md)、[15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md)。

**次:** `0x0012EFB8`／`0x0012F038`の戻り値とcaller条件、reset sequenceの上位caller、`0x001319EC`のcounter初期化を追う。global counterの全writer/reader監査と実演奏中traceも継続。ソース変更なし。

## 2026-12-10 Round 50 — +0xD7 registration callerを3箇所特定

- `0x0012F634`のdirect callsiteを3箇所確認: `0x00132584`（node setup `0x00132538`）、`0x00132E0C`（setup `0x00132DBC`）、`0x00133BA8`（setup `0x00133B68`）。いずれもnode pointerをR4で渡し、node fields設定後にcommon registration routineへtail-jumpする。
- 共通routineはrecord `+0xD6`／`+0xD7`をincrementし、node `+0x07)／`+0x06`をsetする。`+0xD6`がzeroからnonzeroへ移る時だけhelper `0x000539E4`を呼ぶ。
- これで`+0xD7`はpart recordを参照するnodeのregistration/de-registration lifecycleに結びつくcounterと強く裏付けられた。ただし`+0xD6`との役割差と、counterが何のnode activityを数えるかは未確定。
- direct xref scanはROM範囲の一部のみ。indirect callerや未scan範囲が残る可能性がある。
- 詳細：[13-record-counter-registration-callers.md](13-record-counter-registration-callers.md)。

**次:** 3 callerの上位callerとnode種別、record pointerの生成元を追う。`0x000539E4`とglobal word`0x0042DBC4`、`+0xD6/+0xD7`役割差を調査。実演奏中traceとmapping table raw bytesも必要。ソース変更なし。

## 2026-12-10 Round 49 — record +0xD7のincrement/decrement経路を特定

- `0x0012F634`はnode `+0x20`のrecord pointerを使い、record `+0xD6`／`+0xD7`をincrementし、node `+0x07`／`+0x06`を1にする。
- `0x0012F61C`はnode `+0x06`がnonzeroならrecord `+0xD7`をdecrementし、node flagをclearする。`0x0012F5FC`はnode `+0x07`とrecord `+0xD6`の対。
- よってrecord `+0xD7`はnode lifecycleに対応するcounter/reference-count-like field。製品上何を数えるかは未確定。
- `0x0012924A`の`+0xD7 != 0` gateは、このcounter-like stateと`+0x131` meter source更新を接続する。
- 6 PART+ snapshotではnode pool 128件の+6/+7とrecord 64件の+D7は全点zero。演奏中の瞬間状態は未観測。
- 詳細：[12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md)。

**次:** 3 routineのcaller／callback登録先、node生成・破棄条件、global counter `0x0042DBC4)、helper `0x000539E4`を追う。実演奏中traceも必要。ソース変更なし。

## 2026-12-10 Round 48 — record +0x131 writerと6 snapshotのgate値を照合

- `0x001291BE`の64-entry map readerが読むsourceは `0x00428D64 + map*0x134 + 0x131`。
- writer routine `0x0012924A`を確認。record `+0xD7` がzeroなら `+0x131` をzero store。nonzeroなら `0x0012C7FC`、record `+0x12E`、`0x004226BE)、record `+0xF0` が指すobjectを使って値を計算し、`+0x131`へbyte storeする。
- `0x001292D4`はstride `0x134`で64 recordすべての`+0x131`をclearする。
- 6 RAM snapshotを64件全て再走査。全384 record observationsで`+0xD7` nonzero数=0、`+0x131` nonzero数=0。PART+保存状態ではwriterのnonzero gate branchは観測されていない。
- `0x001F528C` raw bytesは現行archiveにない。listingは`0x160000)で終了し、RAM snapshotは`0x00400000-0x0043FFFF`なのでtable実値は未取得。
- 詳細：[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)。

**次:** `+0xD7` writer、`+0xF0` pointer設定元、writer/clear routineの全callerとdispatch登録元を追う。mapping table実値と発音中traceは別途必要。ソース変更は行わない。

## 2026-12-10 Round 47 — B側Native／Firmware meter経路を固定commitで再確認

**結論:** 通常割当のB入力が内部index 16～31へ解決される場合、Native受理Note Onはfill_meter(...,16)のpart上限で集計対象外となり、Firmware fallback Note Onもpart < 16条件でm_fw_meterへ記録されない。さらにm_meter_lv／m_meter_smoothとdraw_meter()も0～15しか扱わない。B側不動はC++ meter pipeline全体の16要素境界で説明できる。

- rcv_part(port,ch)はwant=port*16+chを作り、RAMの各part +0x04と照合する。B=16～31は既定割当での対応。再割当時は実行時RAM値が優先。
- Native受理時はNote Onをm_nqへenqueueし、native_pump()からm_ndrv.note_on()へ進む。m_fw_meter記録には進まない。
- fill_meter()はs.part >= nを除外し、呼び出し側はn=16。PARTS=64／SLOTS=128のNative slot管理とは別の制限。
- Firmware fallbackはpart < 16でのみm_fw_meter／m_fw_meter_atを更新。m_fw_notesは64要素だがmeter値配列は16要素。
- draw_meter()は8列×左右2値、smooth index 0～15だけを参照。内部index 16～63を選ぶbank mappingは関数内にない。
- 必要な変更候補はNative集計、meter値・平滑化、Firmware fallback保持・合成、mode/bank→LCD cell写像。m_meter_cellはLCD所有権状態なので論理音量配列と混同しない。
- 詳細根拠: [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md)。

**未確認:** 実機テスト時のB入力receive-channel assignment（rcv_partの実戻り値）、mode別のC++描画位置とFirmware所有権。ソース変更は行わない。

## 2026-12-09 Round 46 — 64件record sourceから16-mode accumulatorへのfallback経路

- 0x001291BEは0x001F528C mappingを64件走査し、各map値が64未満なら0x00428D64 + map*0x134 + 0x131からbyteを読み、local buffer[R6]へ保存。map値64以上は0。
- caller 0x000D13AEはR9=stack+28を0x001291BEへ渡す。従ってR9は64byteのper-part source buffer。
- 0x000D1428はpart index R14+R12を0x000C0BDAへ渡す。0x000C0BDAはindex16以上で0を返すため、B/C/D相当のindex16～63は3-slot候補検索を通らず0x000D151Cへfallback。
- 0x000D151C～0x000D1528はR9[R12+R14]を読み、0x0043E240[R14]へ書く。よって16-modeのbank表示は64件record sourceから16件を選択し、16byte accumulatorへ供給する。
- mapping table 0x001F528Cの実値、record+0x131の製品上の意味、A-bankの0x000C0BDA==1経路の詳細は未解決。6つのPART+ snapshotでは64件すべてのrecord+0x131 byteが0で、非zero sourceの実動作は未検証。
- **次:** 0x001F528CのROM dump取得可能性、0x00428D64 record+0x131のwriter、0x0043E00C gateのwriterを調査。Native側接続先はまだ決めない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.72。

## 2026-12-09 Round 45 — 0x0043E240のstep update条件と0x0042158F bank offsetを確定

- 0x000D136EでR2=16。0x000D139AでR1=0x0042158F byte、0x000D139E delay slotでR0=16として0x0014523Cを呼び、商×16をR12へ格納する。値が64以上の場合はR12=R14。
- 従って0x0042158Fが00／10／20／30のときR12=0／16／32／48、lookup gate indexはR14+R12。40以上のspecial branchはR12=R14、index=2*R14。ラベルとの対応はsnapshot記録と照合するが、コード式だけで製品名を断定しない。
- 0x000D152C～0x000D156Eはgate=byte[0x0043E00C+R12+R11]を読む。gateが8以下ならstep updateをskip。gate>8かつcurrent 0x0043E240[R8]がgate-4以上ならcurrentへ8加算し、127でclampする。
- その後0x000D1574～0x000D1588で0x0043E240[R8]と0x0043E282[R8]を平均し、0x0043E282[R8]へ書き戻す。R8=R14=0～15。
- PART+ snapshot 6点では入力・平滑化の先頭16byteが全て0。非ゼロ条件の実機動作は未検証。
- **次:** 0x0043E00Cのwriter／readerと生成元、0x0043E240の他writer、R12 special branchの操作ラベル対応を調査。Native側の接続先はまだ決めない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.71。

## 2026-12-09 Round 44 — Firmware 16byte input／smoothing配列を特定

- 0x000D140CでR13=0x0043E240。loop内のR8=R14=0～15をindexとして、0x000D1574で0x0043E240+index、0x000D1578で0x0043E282+indexを読む。
- 0x000D157A～0x000D1588で両byteをunsigned加算して1/2にし、0x0043E282+indexへ書き戻す。従って0x0043E282は0x0043E240入力の16byte平滑化配列。
- 0x0043E098 lookupは0x000CEE76経由。R4=R14+R12をindexに使う。R12は0x0042158Fの値が64未満なら（0x0014523CでR5/R2を計算した商）×16、64以上ならR14。R2の生成元・R12の製品上の意味は未解決。
- 6 PART+ snapshotでは0x0043E240+0～15と0x0043E282+0～15が全て0、0x0043E098+0～65は全て1。0x0043E2CBの変化は平滑化配列の直接範囲外。
- **次:** 0x0043E240の全writer、R2除数の生成元、0x0043E098 lookup gateの意味を追う。ROM table 0x001D2860／0x001D2981のraw bytes取得も継続。Native値の供給先はまだ決めない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.70。

## 2026-12-09 Round 43 — 16パートlookup tableのindex式・条件分岐・snapshot差分

- ROM table baseは0x001D2860／0x001D2981。差は0x121=17×17。両方ともselector*17+slotで参照される17-byte-stride tableで、17×17構成は有力推定だが、実データは未取得。
- 16-mode routineはfirst table値とupper bufferのmapped index値を比較。一致時はupper側の書き込みをskipし、delay slotでR5のindirect lookupを行ってlower側へ進む。不一致時はupper index0～8へfirst table値を書き、その後lower index17～25を比較・必要時更新する。毎回2行を必ず書く処理ではない。
- helper 0x000CEE76はRAM 0x0043E098+R4のbyteを返す。0x0014523Cはsoftware division helper。0x000D15A2は0x0043E282+R8を読む（R8=R14=0～15）。
- PART+ snapshot 6点を比較。0x0043E098の256 bytesは全snapshotで不変。0x0043E282の128 bytesは+0x49（0x0043E2CB）のみ変化し、0x0042158Fの状態00/10/20/30/40/41と対応。変化byteは0x000D15A2の直接read window 0～15の外側。
- manifest監査で、現行private dumpには0x001D2860／0x001D2981のtable bytesがないことを確定。1D領域のextractは0x001D02BC-0x001D03BBと0x001D0B5C-0x001D0CDB。全体listing/chunksは0x160000で終了。
- **次:** 0x001D2800-0x001D2B00のROM dumpまたは該当raw ROM bytesを取得する。並行して0x0042158FのwriterとPART+/PART-、GUIラベルを照合。製品ソースは引き続き変更しない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.69。

## 2026-12-09 Round 42 — 16パートFirmware表示処理のbuffer範囲を特定

- mode 0は`0x000D1282`から`0x000D136A`を呼び、R4=16を渡す。R14=0～15の16回処理であることをループ終端比較から確認。
- 16モードの書き込みはbuffer index0～8（LCD 1行目1～9列）と17～25（LCD 2行目1～9列）の2系統。R4／R5の値の製品上の意味は未確定。
- `0x000D15DC`はROM table`0x001D2860`、`0x000D15F0`は`0x001D2981`を参照。selector*17+slotでアクセスし、base差0x121から各17×17構成を推定するが、実データdumpが不足（詳細な条件分岐・snapshot照合はRound43で追記）。
- **次:** Private ROMの`0x001D2800-0x001D2B00`を取得し、lookup tableを復元。次に`0x0042158F` writer、PART＋／PART－、実機画面ラベルを照合する。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.68。

## 2026-12-09 Round 41 — 32／64パートFirmware表示位置とNative拡張境界

**今回の確定:** 元MU2000 ROMの32／64パート表示処理は、40byte表示buffer indexをLCD位置テーブルへ接続できる。32モードは選択されたpart groupを2行目1～17列、64モードはpart index32～63を1行目1～17列、0～31を2行目1～17列へ配置する。

- ROM chunk `0x0D0000-0x0D3FFF` SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`。32 mode `0x000D16A0`、64 mode `0x000D1F04`。
- LCD position table `0x001D02BC` dump SHA `d2a17878bb4fb6fdf4144400342a35e17660b992`。buffer index0～16→row1 col1～17、17～33→row2 col1～17。
- 既存§21.16の境界不一致メモは§21.18と今回のテーブル照合で解消。A/B/C/D表示ラベルと内部indexの対応、16モード、buffer34～39は引き続き未解決。
- 元MU2000 ROM Firmwareには64件表示処理がある。16件制限はS-MU2000 C++ Native／fallback meter側に限定する。
- **次:** C++ Native値をFirmware bufferへ供給する場合の表示mode/bank選択、既存Firmware値との合成・描画所有権を調べる。16モードのROM表示経路とbuffer34～39のwriter/readerも追う。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.67。

## 2026-12-09 Round 40 — receive queue・buffer parser・gate semantics

- object 0x00422420／0x00422438の+0x0Eは、それぞれ4KB receive ring buffer 0x00408412／0x00409820から読んだbyteを0x0012CB20へ渡して更新される。selectorは固定値ではなく受信byte依存。
- object+0x14はbuffer pointer（0x00422450／0x00422578）。buffer parserは+0xC4 callback、+0xB4/+0xB8/+0xBC descriptor、+0xE8 part index、+0xEF flagsを使う。
- 0x001213F8はbuffer+0xE8／+0xEFから64-entry part-record array 0x00428D64を更新する。0x00122900 familyは0x001F528C mapping tableを使ってindex／flagsを作る。table実dataと動的callerは未解決。
- **Round39訂正:** 0x0013AF72は入力0を0のまま、nonzeroを1へ正規化する。0x0011330CのR4=0はD4 clear。0x001391BCはrecord+0xF6がnonzeroの場合にD4=1とする。
- baseline-before-part-01.binの0x0043FB4Cには0x001FB9B0があり、0x001F55A0 + 0x641*0x10と一致。16-byte record table branchの実測補強。
- **次:** 0x001F528C-0x001FB9C0と0x001E0D30-0x001E0D60の追加dump、0x00122900 familyのcallback registration、D4 callerの上位経路。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 40。
### 2026-12-09 Round 30 — B側Native meter経路の16要素制限をソースで確定

**新しい確認:** Native Note Onは`m_ndrv.note_on()`へ入り、Nativeで発音可能な場合はNative event queueへ進むため、Firmware fallback用`m_fw_meter`の記録経路を通らない。一方、25ms meter更新は`m_ndrv.fill_meter(m_meter_lv, 16)`を呼び、`fill_meter()`は`s.part >= n`を除外する。従って内部index 16～63のNative slotはmeter集計に入らない。

- `src/mu2000.cpp`: blob SHA `bfaa708c5ecd21b531e6987304d04bba4257cdc3`。Note On dispatch 2695-2702、Native/fallback分岐 3010-3024、fallback meter記録 3063-3069、25ms集計・平滑化 4168-4200。
- `src/xg/native_driver.h`: blob SHA `89fa88d31ab26408393c4a633d2a406792982d90`。`fill_meter()` 2504-2521。引数nをpart index上限として使用する。
- `src/mu2000.h`: blob SHA `ba9011ac86137bcd6c43b9490c9ca6a872784812`。meter値・平滑化・LCD cell状態は各16要素（1027-1031）、Firmware note countは64要素だがFirmware meter値・時刻は各16要素（1075-1080）。
- `draw_meter()` 2295-2370は8列×左右2値、smooth index 0～15のみ。内部index 16～63を直接参照しない。
- Firmware fallback側も`part < 16`でのみ`m_fw_meter`を更新するが、Native slot集計とは別経路。

**原因判定:** B入力が内部index 16～31である場合、Native meterの16要素上限がB側不動の直接原因と確定。内部index 16～63全体も同じ条件で集計対象外。

**変更候補:** Native集計・meter値／平滑化状態・Firmware fallback保持を64要素化し、さらにdraw_meter()に表示mode/bankからLCDセルへの写像を設計する必要がある。単純な配列拡張だけでは64パート表示のセル対応は解決しない。

**未解決:** 32／64モード時のLCDセルとpart indexの正確な対応、Firmware描画との所有権規則。ROM/RAM調査と実機表示照合を続ける。

詳細根拠: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.66。

# 2026-12-09 Round 29 — global gate D4の管理関数とcallerを特定

**新しい確認:** `0x010730D4`のsetter=`0x0013AF72`、getter=`0x0013AF98`、clear=`0x0013ADA4`を命令列で特定した。setterはR4入力を1へ強制してD4へstoreし、`0x00132068`を呼ぶ。clearはRTS delay slotでD4へ0をstoreする。

- setter caller: `0x0011330C`、`0x001391BC`（後者はrecord+0xF6をR4へ渡すがsetter内で1へ上書き）。
- getter caller: `0x000D116C`、`0x0010AEB0`、`0x00111798`。
- clear caller: `0x00131786`。別clear routine `0x0013AD94`はD4を変更しない。
- `0x0012CCB2`はD4=0なら`0x00130ADC` callbackをskipする。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §39。

**次の作業:** setter/clear各callerの上位callerと実行条件を追い、D4が1の状態でselector callbackが実行されるかを確認する。

## 2026-12-09 Round 28 — dispatcher caller objectの初期化元を確認

**新しい確認:** `0x0012C96C`が2 objectをsetupし、`0x0012CA6A`がobject+0x12をzero初期化、object+0x14へbuffer pointerを設定する。

- object `0x00422420` → buffer `0x00422450`
- object `0x00422438` → buffer `0x00422578`
- `0x0012CB08`／`0x0012CB14`は各object baseをcommon body `0x0012CB20`へ渡す。object+0x14はbuffer pointerであり、selector sourceではない。selector sourceはobject+0x0E。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §38。

**次の作業:** 2 entryの上位caller／登録元、object+0x0Eと+0x12のwriter、buffer reader/writer、global gate `0x010730D4`を追う。

## 2026-12-09 Round 27 — 11 RAM snapshotでdispatcher caller objectを照合

**新しい観測:** object base `0x00422420`の+0Eは11 snapshotすべてF5で、callerの`<0xF0` gateを通らない。object base `0x00422438`も10 snapshotでF5だが、未掲載snapshot `baseline-before-part-01.bin`だけBFとなり、selector=3／part-list index=15／callback引数候補R5=79、R6=00を算出できる。

- このsnapshotでは+0E< F0、+0x12<4のlocal gateは通過する。ただしglobal byte `0x010730D4`はsnapshot範囲外であり、dispatcher実行は未証明。
- `baseline-before-part-01.bin`はblob SHA `9b046050b38119252300756fe3abbd5de400861c`で取得できたが、現行README／manifestに未掲載。正式なPART+6 snapshot seriesと分けて扱う。
- 詳細根拠・11 snapshotのSHA・抽出値：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §37。

**次の作業:** object base生成元と+0E/+0x12 writer、global gate `0x010730D4`、callback slot 3（`0x001F5590`）を含む8-entry tableの実値を追う。

## 2026-12-09 Round 26 — selector生成式の訂正（Round 25を補正）

**重要:** `0x0012CCBC` callerは `R5=7` を設定するが、`0x0012CCD4 AND R0,R5`で上書きする。実selectorは `(byte[object+0x0E] >> 4) & 7` であり、0～7の8 slotを選ぶ。mask式単体では上位nibble `0x7`／`0xF`だが、直前の `byte[object+0x0E] < 0xF0` gateにより、このcallsiteでslot 7が選ばれるのはbyte値 `0x70-0x7F` の場合のみ。Round 25の「このcallerのselectorは7」という記述は撤回する。

- 同callerのR4は `(byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)` で構成され、dispatcherのpart-list indexになる。
- R6=`byte[object+0x0F]`、R7=`byte[object+0x10]`。dispatcherはcallbackへR5=entry R6、R6=entry R7として渡す。
- dispatcher `0x00130ADC`、callback table base `0x001F5584`、64-record pointer計算 `0x00428D64 + part_index*0x134` はRound 25の命令列確認を維持。
- **A20接続は未確定:** table[0..7]の実値がない。slot 7の実値と `0x00134BE6`の16-byte table baseとのaddress重複も未解決。
- 詳細根拠: [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §10、§11、§35。

**次の作業:** 8-entry callback tableのraw dump／memory mapを取得し、object base `0x00422420`／`0x00422438`の初期化とobject+0x0E／+0x12 writer、table初期化・pointer storeを追う。A20入口のR4/R5/R6を実行時に照合する。

## 2026-12-09 Round 25 — 64-part callback table経路を発見（A20照合待ち）

**重要な新発見:** `0x00130ADC`はselector-indexed callback dispatcher。part record内pointerではなく、`long[0x001F5584 + R9*4]`を取得してindirect JSRする。

- dispatcherは`0x0043EAC0 + part-list-index*9`の9-byte part listを走査し、各part indexからR4=`0x00428D64 + part_index*0x134`を作る。
- callback pointerは`0x001F5584 + R9*4`から読み、R5=entry R6、R6=entry R7で呼ぶ。
- 既知caller `0x0012CCBC`は`0x00130ADC`を呼び、R5=7を設定。従ってこの経路のcallback slotは`0x001F55A0`。
- **A20接続は未確定:** `long[0x001F55A0]`の実値を取得できていない。A20なら`0x0012CCBC`→`0x00130ADC`→table[7]→A20→AA8が上位caller経路となる。
- 注意: `0x00134BE6`も`0x001F55A0`を16-byte record table baseとして使う。memory region／alias疑義は未解決。現行連続listingは`0x160000`までで対象addressを含まない。
- 連続listing全88 chunkの直接literal照合では`001F5584`／`001F55A0`の出現は`0x00130B24`と`0x00134C38`の2箇所のみ。computed referenceやlisting外領域は未評価。
- 詳細根拠・SHA・命令範囲：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §10。

**次の作業:** `0x001F5584-0x001F5600`のdumpを取得し、entry 7のlongword（`0x001F55A0`）を読む。A20か否かを確定後、table初期化元と他selector callerを追う。
 
## 2026-12-09 Round 24 — ROM後半のrelative dispatcherを分類（継続中）

**A20上位dispatcherは依然未解決。ROM連続listingの後半11 chunk（0x134000-0x15FFFF）でBRAF/BSRFを調査し、複数の別系統dispatchを確認したが、A20/AA8への接続は見つかっていない。**

- `0x001364F0`: 24-entry 16-bit relative-offset table。selector byteを24未満に制限し、同一`0x136xxx`内のlocal handlerへbranch。
- `0x00144018`: 66-entry 16-bit relative-offset table。R4 byte selectorを使い、`0x144xxx`内のlocal handlerへbranch。製品上の意味は未確定。
- `0x00145F86`: longword tableからrelative branch。周辺はbit normalization／rounding系の演算列で、event callbackとの接続は未確認。
- `0x0015188E`: object+0x0E longwordをselectorにする12-entry table。targetは`0x151xxx`内。
- その他のBRAF/BSRF表記はdata混在／decode alignmentの疑いがあり、実行可能なdispatcherと断定しない。
- 詳細な命令列・branch table・留保：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §9。

**次の作業:** 既知A2A callerの上流へ戻り、record/event traversalとselector生成を追う。A20/A14/A2A wrapper群へのRAM pointer store、descriptor生成、relative-offset計算を探す。必要ならROM dumpを`0x160000`以降へ拡張する。
 
## 2026-12-09 Round 23 — relative dispatcher候補を分離（継続中）

**A20上位dispatcherは未解決。Round 23では、別系統のrelative-offset dispatcherを発見したが、A20/AA8へ接続しないことを確認した。**

- `0x0012FFEA-0x0012FFF8`はrecord+`0xC0/+0xC1`由来byteを使い、16-bit table entryを`MOV.W`で読み、`BRAF`するcomputed dispatcher。table baseはlisting上`0x00130004`。
- table-selected stub群は`0x00130048-0x0013015E`付近のtrampolineを経由して`0x0012Fxxx`処理へ進む。A20/AA8への接続は確認できず、A20登録経路として扱わない。
- 64-record initializer `0x00132950`→`0x001319EC`はrecord fieldを初期化するが、確認したhelper内にA20/AA8 callback pointer登録storeは見つからない。別initializerやruntime registrationは未調査。
- A2A既知caller `0x0012F8D0`はR4=record pointer、R5=84、R6=record由来byteを構成してから`0x00132A2A`へindirect JMPする。A20側の同等callerは未発見。
- 追加照合したROM個別extractにもA20/A2A/AA8のaddress文字列は見つからなかった。ただし連続chunk listingは`[0x000000,0x160000)`であり、ROM全域`0x000000-0x3FFFFF`の網羅検索ではない。
- 詳細根拠・SHA・命令範囲：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §8。

**次の作業:** 今回の`0x0012FFEA`系dispatcherを除外したうえで、A20/A14/A2A wrapper群に到達する別のrelative-offset table、computed branch、startup/event callback registrationを探す。64件record initializer以外のpointer storeとselector/index生成を優先し、必要なら`0x160000`以降のROM dumpを取得する。
 
## 2026-12-09 Round 22 — A20 wrapper／dispatcher候補の切り分け（継続中）

**Round 21の結論（AA8のR4が64件part-record familyであることの強い裏付け）は維持する。A20上位caller／selectorは未解決。**

- A20 `0x00132A20`の実命令を再確認。`0x004226BD`へ0をstoreし、`0x00132AA8`へbranchする。R4/R5/R6はwrapper内で変更されないため、引数は上位callerが構成する。
- `0x004226BD`はA14/A20/A2Aの3 wrapperがclearし、別routine `0x0012EE40`が条件成立時に1をstore、`0x0012ED52`／`0x0012EE64`がreadする。A20専用selectorとは扱わず、共有state flag候補として意味・全参照元は未確定。
- sibling CC handler A2Aの既知caller（`0x0012F8D0`、`0x001305EC`、`0x0013061C`、`0x00130630`、`0x00130660`、initializer `0x00130760/0x00130768`）を比較基準として再確認。これらはR4=record pointer、R5=CC番号、R6=byte値を明示構成する。A20 callerであることは未確認。
- 08のgeneric descriptor dispatcher `0x00121A6C`をA20経路候補として照合したが、snapshot上のwork base `0x00422028`のdescriptor callback `0x0012090E`、B8 object `0x001E47F8/+4=0x00122A7C`、`0x001E485C/+4=0x0012261A`はいずれもA20ではない。取得した`[0x001E1800,0x001E4E00)` extract内にもA20/A2A/AA8のabsolute pointer pairなし。**このdispatcherは別のwork-base処理系として分離し、A20登録元と扱わない。**
- 7 RAM snapshots内のA20/A2A/AA8/A26 pointer表現（big-endian／word-swapped／little-endian）は不検出。保存snapshot時点の結果であり、実行時一時登録の不存在を意味しない。
- 詳細根拠・ROM listing範囲・SHA・次の手順: [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §7。

**次の作業:** `0x004226BD`の製品上の意味と残りのwriter/readerを追いつつ、64件part-record初期化時のcallback登録・selector生成を調べる。A20入口のR4/R5/R6実行時traceが得られる場合は、record indexと同時に照合する。

## 2026-12-09 Round 21 — `0x00132AA8` 上位caller・meter入力・record pointerの同定（ユーザー指定）

**Round 21を現在の作業対象として先行する。Round 20の`0x00162BC8`調査は未完了のまま保留し、記録を保持する。**

- `0x00132AA8`はR4=record base、R5=範囲検査対象byte、R6=byte値として扱う。R6 nonzero、record+0x2E、R5∈[+0x0F,+0x10]、R6∈[+0x66,+0x67]、record+0x132のgate後、R4=record+0xEC／R5=元R6で`0x000C0B96`へtail-callする。
- R6=0ではmeter writerを通らず、R4/R5/R6を保持して`0x00132A34`へ分岐する。R5=note number、R6=note velocityという解釈を強く支持するが、まだ推定として扱う。
- sibling CC handler `0x00132A2A`のcaller `0x0012F8D0`はR4=record pointer、R5=CC番号84、R6=record由来byteで呼び出す。共通event-handler規約を補強するが、AA8の直接callerではない。
- AA8のR4は特定branchで`0x00132C04`→`0x0012ECE0`→`0x0012F5A0`へ保持され、0x94 node poolのowner+0x20へ登録される。node pool全128 ownerが7 RAM snapshotsで`0x00428D64 + index*0x134`の有効part-record baseに一致。従ってR4のrecord familyは強く裏付けられた。具体的なindex生成元／A20上位dispatcherは未解決。
- 訂正を伴う追加確認: `0x00424364`は90-entry descriptor tableではなく128-slot／stride`0x94`のlinked-list node pool。node`+0x20`がlist header/owner pointer、`+0x24`がnext link。既存05 §3.11～§3.12のR4=list header／R5=node契約と一致。ROM `0x0012F5A0`はR4=list header／R5=nodeを受け、header pointerをnode+0x20へstoreし、header record+F0/F4でlist head/tailを扱う。
- AA8内のcase branch（record+7==0、record+5!=1）では、`0x00132B22-0x00132B26`が元R4を保ったまま`0x00132C04`へ渡す。C04はR14に保存し、`0x00132CA8-0x00132CB4`で`0x0012ECE0`へ同じR4を渡す。ECE0はR4をlist headerとして保持し、`0x0012F5A0`を呼ぶdelay slotで同じR4を渡す。従ってAA8 R4がnodeのlist-header/owner fieldへ記録される具体的なデータフローを確認。
- 7 RAM snapshots（各SHAは09 §4.4参照）のnode pool全128 slotについて`0x00424364+i*0x94+0x20`を抽出。全128 longwordが`0x00428D64+index*0x134`の有効part-record baseに一致。分布はindex0:40、1:4、2:4、3:8、4:22、5:20、8:5、9:4、10:9、14:8、15:4。よってAA8 R4のrecord family同定は強く裏付けられたが、A20上位callerとentry時index生成は未解決。
- ROM `0x00132950-0x001329B6`は64件の`0x00428D64` recordをstride`0x134`でper-record helper `0x001319EC`へ渡した後、`0x00424364`から128 nodeをstride`0x94`で初期化し、free-index ring `0x0012EBC4`を準備する。2構造は独立したarray/poolとして確認。
- 独立した別routine `0x00130DCA-0x00130E04`も`0x00428D64`から64件を`0x134` strideで走査し、各record pointerを`0x00130E08`へ渡す。`0x00130E08`はrecord+ED／+2E等を相対アクセスする。AA8 callerではないが、同領域が共有record schemaである根拠を補強。
- 全88 ROM chunkの直接参照／standard big-endian absolute word-pair検索では、AA8/A20への外部static xrefを特定できず。確認できるAA8への直接branchは`0x00132A26`→`0x00132AA8`。AA8内部からpart recordをnode ownerへ渡すbranchは確認できたが、A20を選ぶ最上位dispatcherは未解決。
- 追加でwrapper候補A14/A16/A20とbody AA8を対象に、ROM全88 chunkの標準big-endian 32-bit pairを再走査。該当pairはCC wrapper A2Aのみ（0x12F940、0x1306F4、0x130834の3箇所）。A14/A16/A20/AA8のpairはなし。A2Aの既知callerで手法の検出感度を確認したが、A20登録元は依然dynamic／relative／RAM構築候補。
- low-word候補`2A14/2A16/2A20/2A2A/2AA8`も88 chunk再走査。A14/A16の一致なし。A20/AA8の一致は`MOV.B R2,@R10`／`TST R10,R10`の命令wordとして解読され、relative table dataと判定できる項目なし（詳細09 §5.3）。
- **未解決:** A20/AA8の上位caller・登録table、callerがR4へ設定する実値とindex、R5/R6の生成元、note number／velocityの実行時証明。
- **次の作業:** dispatcherのcallback table初期化・RAM pointer store・relative offset・index計算を追跡。実行時traceを利用できる場合はA20入口のPC/R4/R5/R6とrecord fieldを同時取得し、R4が`0x00428D64 + index*0x134`であることを確認する。
- 詳細記録: [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)。既存のslot→E240経路: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.54／§21.24.60。

## 2026-12-09 Round 20 — 保留中の未完了タスク

**Round 19で残った `0x00162BC8` の実値確認はRound 21の記録後に再開する。**

- Round 19で、type32 BC descriptor callback列 → `0x0004B946` → pointer table `0x00162BBC + R4*4` の間接dispatchを確認。R4=3のため対象entryは `0x00162BC8`。
- `0x0004B946`の命令列（private-data `ram-dumps/chunks-0x4000/0x048000-0x04BFFF.txt`、SHA `9af99a4befa72900cda32a7a36ed938def31aa4e`）を追加確認。unsigned index 0～20を許可し、`0x00162BBC + index*4`のlongwordを`JMP @R3`する。tableは21 entry＝84 byte、範囲`[0x00162BBC, 0x00162C10)`。
- 直後の`0x0004B964` routineはindex 0～6で`0x00162C10`を別table baseとして使う。前table終端と次table開始が一致。
- `0x00162BC8`（index 3）の実値は未取得。必要dumpを旧依頼範囲から拡張し、`0x00162BBC-0x00162C0F`の84 byte全体を取得する。対象stubへの接続は未確定。
- したがって対象stubとの接続は未確定。dumpが存在しないことを実機上のaddress不存在と解釈しない。
- 次の入力: `0x00162BBC-0x00162C0F` の84-byte dump。取得後、big-endian longwordとして `0x00162BC8` を読み、21 entryのtableと対象stub群を照合する。
- 詳細記録: [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)「追加調査 Round 20」。

## 2026-12-08 動的RAM照合の最新進捗

- private-data branchの `baseline-before-part-00/01.bin` と `after-part-plus-16/32/48/64/65.bin` をbyte単位で確認。RAM base `0x00400000`で、`0x0042158F` は `00/00/10/20/30/40/41`。ファイルsuffixと値の10進数は一致する。
- `0x0042158D`／`0x0042158E` はPART＋系列7点で0。旧boot/play 4点の `0x0042158D` は `00/01/02/00`、`0x0042158E` は全て0。DE50..53は全11点で `FF 00 00 00`、E23AはPART＋7点で0、E240／E282の各66 byteは全11点で全zero。
- writer候補 `0x000D0C8A` の分岐を再確認。`0x0043E23A==0` も `0x0042158F` storeへ合流するため、過去の「状態1または55だけ」という要約を §21.24.50 で訂正した。今回の観測値にはこの経路が整合するが、実行ログは未取得。
- `0x0043E240`／`0x0043E282` の動的な非ゼロ更新は今回の選択操作snapshotでは観測されていない。演奏中の連続captureが必要。
- `0x0043DC99`／`0x0043DCC1`／`0x0043DCE9` の40byteは各snapshot内で完全一致。`0x0042158F=0x40/0x41` 時にrow 1へ`A/D1/A/D2`が現れるが、MIDI part番号への対応は未証明。
- archive inventoryは§21.24.61で再検証。現在のmanifestにはPART＋のbaseline00＋5 post imageと旧boot/play 4 imageが登録され、`baseline-before-part-01.bin`のみ未掲載。READMEにもbaseline01は未掲載。旧§21.24.57の「7 image全て未掲載」は現manifestに対して不正確なため訂正。private-data側は変更していない。
- `0x0012CFB8` dispatchのdelay slotから、`0x000D0C40`へ渡されるR4はrecord `+0xF6` byteと特定。`0x0012CF98` armはrecord `+0xDE/+0xDD/+0xF6`から`0x000CA0D0`のR4/R5を生成する（§21.24.58）。上位callerとrecord baseは未確定。
- private-dataのROM listing全88 chunkを`0x00421F7C` literalで走査。参照は5 chunkにあり、populate loopはoffset `0x3E`へstoreするが、隣の`0x3F` writerは今回の範囲では未確認（§21.24.59）。
- 旧4 RAM imageのE00C先頭16 byteは全て `64`。PART＋7 image群は `6E 6E 2F 2F 2D 35 34 28 34 33 34 20 37 37 30 30`。capture条件群間差として記録し、PART操作の因果と解釈しない（§21.24.61）。
- `0x000C0B96`の直接tail-call siteは88 chunk中`0x00132B48`のみ。handlerは`record+0xEC`をR4、元のR6をR5として渡し、R6を`record+0x66..+0x67`の範囲で制限する。R5は`2*R5`としてslot+0x0Cへ保存される。R5=note number／R6=note velocityという強い推定は既存05 §3.6～§3.7とも整合するが、上位caller未確認のため未確定（§21.24.60）。
- LCD表示用40byte bufferを追加抽出。`0x0042158F=0x40` と同じsnapshot内で `A/D1`、`0x41` と同じsnapshot内で `A/D2` の文字列を確認した（詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.57）。ただしLCD実画面写真・PART操作ログ・PART－前後snapshotは未取得で、MIDI part番号との対応および0始まり／1始まりは未確定。


## 既存タスク（0x0042158F・Round 20完了後に再開）

**PART＋系列で観測された `0x0042158F` の値を生成する実際のwriter経路を特定し、LCD表示番号との対応を確認する。**

RAM snapshotでは `0x0042158F=0x10/0x20/0x30/0x40/0x41` が観測された。`0x000D0C40`／`0x000D0C8A` が有力候補だが、dispatch上位callerと `0x000CF044` の条件は未確定。保存済みLCD bufferでは`0x40/0x41`と`A/D1/A/D2`の同時点対応を確認したが、`0x10/0x20/0x30`のPART番号は読めず、PART－側の差分と実画面記録も不足するため、0始まり／1始まりは確定しない。

### 確認済みの入口情報

- `0x000D3ED4` は `0x0042158F` へbyteを書き込む。
- 計算式は `(byte[0x0043DE52] << 4) + byte[0x0043DE50] + 0xF0`。
- 同じ経路で `byte[0x0043DE50]` が `0x0042158D` にも書き込まれる。
- `0x0043DE50`／`0x0043DE51` のwriter候補は `0x000CA0D8`／`0x000CA0DE`、初期化候補は `0x000CA10A`／`0x000CA10E`。
- `0x0043DE52` の初期化候補は `0x000CA114`、writer候補は `0x000FA104`。
- `0x000D0C40` 系の条件付きwriterは、`0x000CF044` の戻り値、`0x0043E23A` の状態、R14の範囲に依存する。
- 根拠: 統合調査記録 §21.21、[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.21。

## 次に行う手順

1. `0x0012CF98`／`0x0012CFB8` handlerを選択する上位caller／descriptorを追い、record base pointerとindexの生成元を確定する。
2. record `+0xF6` writerを逆引きし、`0x000D0C40`へ渡る値がどのPART操作で生成されるかを照合する。
3. `0x00421F7C` record tableのoffset `0x3F` writer／readerを追い、`record[11]+0x3F`とPART＋系列差分をつなぐ。
4. `0x00132AA8`へ入る上位caller／dispatchを追い、元のR6入力の意味と`record+0xEC`のpart mapping元を確定する。`0x000C0B96`→slot+`0x0C`→`0x000C0C18`→`0x001294E8`→E240の値経路は命令列でつながった。
5. PART－の直前・直後RAM snapshotを取得し、LCD実画面（写真または表示文字列）と同時記録する。PART＋も可能なら単発操作の前後ペアを取得する。
6. 演奏中に `0x0043E240..0x0043E281` と `0x0043E282..0x0043E2C3` を短い間隔で連続取得し、メーター値の更新・平滑化を確認する。
7. `0x0043E00C` の旧4 snapshotと新7 snapshotで異なる先頭16 byteについて、採取条件・生成元を確認する。
8. LCD実表示・writerの命令列・PART＋／PART－の単発操作前後RAM差分がそろった段階で、0始まり／1始まりを判定する。§21.24.57に記録した`A/D1/A/D2`表示は追加項目候補として扱い、MIDI part番号と同一視しない。

## 完了条件

- [ ] 各writer候補の実際の呼び出し元と到達条件を確認する。未確認の経路は未確認と明記する。
- [ ] `0x0043DE50`／`0x0043DE51`／`0x0043DE52` の値の生成元と意味を、命令列で確認できた範囲と推定に分けて記録する。
- [ ] PART＋／PART－の前後差分で、`0x0042158F` の変化と画面ラベルを対応付ける。
- [ ] 0始まり／1始まりの結論と根拠を記録し、`CURRENT-FINDINGS.md` と `00-current-status.md` の互換案内を更新する。
- [ ] 既存のソースコメント／`doc/native-engine.md` との矛盾を確認し、修正案は根拠付きで提示する。ソース編集は別途明示指示があるまで行わない。

## 後続バックログ（最優先タスク完了後）

以下は現行タスクと混同しないため、未着手または追加照合が必要なテーマとしてまとめておく。着手時には根拠資料の最新節を確認し、既に解決していないか再確認する。

1. **表示indexと物理表示の対応:** 64パート走査index R12、40byte表示バッファ、LCD DDRAM、実機セル、MIDIパート番号、Native内部indexの対応。32パートのA/B・C/D切替と16パートの対象範囲も含む。
2. **表示合成:** 64パート表示で2件ずつ同じ相対位置へ入る値の合成、文字パターン、CGRAM、および `0x001D02E4` を使う `0x000C77A2` の8回転送と40byteテーブル外セルの更新。
3. **音量データの全経路:** B/C/D入力の受信先とNative／Firmware index、音量配列の64パート化に必要な集計・平滑化・描画設計、Firmware音量記録の更新・保持・消去、`0x0043E240`／`0x0043E00C`／`0x0043E282` のwriter・reader。
4. **64件レコード:** `0x00428D64` の各fieldとMIDIパートindex、Native音量データ／メーター値との直接参照・コピー経路。
5. **関連処理の接続確認:** descriptor `0x0043FB00`／`0x0043FB28` の生成元・動的dispatch、`0x00132AAA` の上位呼び出し元、`0x0010FFCC` の呼び出しコンテキスト、`0x0013585C` の8byte出力先の後続利用先。メーターとの接続がなければ周辺調査として分離する。
6. **追加ダンプ:** ROM `0x001D2800`～`0x001D2B00` を取得し、`0x001D2981`／`0x001D2860` の17byte刻みテーブルとselector別データを調べる。
7. **index64／65補助処理:** `0x00124D50`、`0x0011D88A`、`0x00116196`、`0x0043E0EE`／`0x0043E0EF` の意味とwriterを確認する。64件のMIDIパートとは別処理として扱う。

## このタスクではまだ行わないこと

- Native EngineやFirmwareのソースコード変更
- `feature/mu2000-64part-meter` への反映
- PR作成・merge
- 表示位置や音量値の意味を、根拠なしに確定すること

## 次点の調査

1. 64パート走査index R12とMIDIパート番号／Native内部indexの対応。
2. `0x0043E240`／`0x0043E00C`／`0x0043E282` のwriter・readerと音量値の接続。
3. 40byte表示バッファの各セル内容と、LCD物理セル・パート番号の対応。
4. Firmware音量記録の更新・保持・消去経路。
5. `0x00428D64` の64件レコードのfieldとメーター値の直接接続。


## 2026-12-07 追加照合メモ

- 分割ROM `0x0D0000-0x0D3FFF`、`0x0C8000-0x0CBFFF`、`0x0F8000-0x0FBFFF` を必要範囲だけ確認し、`0x000D3ED4`／`0x000D0C8A`／`0x000CA0D0`／`0x000FA104` のwriter経路・条件をテーマ別資料 §21.22 に追記した。
- `doc/native-engine.md` §6.190の「表示番号1始まり」と、`src/mu2000.cpp` `draw_voice_fields()` の `m_prog_sel[part]` 直接参照（0始まり添字）の不一致を確認。どちらが誤りかは未確定。
- 既存RAM snapshot 4点は `0x0042158D=00/01/02/00`、`0x0042158F=00`。ただしPART＋／PART－操作の前後差分ではなく、番号体系の判定根拠にはならない。
- 次の判定には、PART＋／PART－各1回の直前・直後RAM差分とLCD行0／行1のパート番号表示が必要。取得条件が不明な既存snapshotを操作差分として扱わない。
- 現在も最優先タスクは未完了。0始まり／1始まりの結論は保留。ソースコードは変更していない。


## 2026-12-07 追加調査 — writer dispatch経路

- Private ROM全体逆アセンブル（blob SHA: `9286e2818a866fe1d2b27b58c2a677453c295d6a`）から、`0x0012CFB2`／`0x0012CFB4` が `0x000CA0D0` へ、`0x0012CFBA`／`0x0012CFBC` が `0x000D0C40` へ間接tail jumpすることを確認した。
- `0x000CA0D0` へ渡すR4／R5、および `0x000D0C40` へ渡すR4は、直前にレコード領域のbyteとindex計算から生成される。詳細な参照式はテーマ別資料 §21.23。
- これにより「静的直接呼び出し元が見つからない」状態から、dispatch entryの特定まで進んだ。ただし `0x0012CF98`／`0x0012CFB8` の上位呼び出し元、レコードの意味、PART操作との対応は未解決。
- 次はdispatch entryの上位呼び出し元とレコード基点・反復indexを追う。`0x000D3D1C`／`0x000FA104` は別経路として扱い、接続を推測しない。


- 追加照合：全体逆アセンブル内で `0x0012CF98`／`0x0012CFB8` への静的リテラル参照は未検出。直前には `0x00428D64` 基点・64件・stride `0x0134` の別走査があるが、その処理は `0x0012CF96` のRTSで終了するため、dispatchとの接続は未確認。詳細はテーマ別資料 §21.23.5。


## 2026-12-07 追加調査 — プラグインボードの音量情報取得経路

- [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) を新規作成し、実機PLG通信と仮想マルチパートボードのピーク取得を別経路として記録した。
- 仮想マルチパートボードは `vb16_mix()` → `vb_chan::peak` → `board_parts()` → `board_part.level` → `board_view::poll()/get()` の経路でGUIへレベルを渡す。
- 実機PLG通信の既知の `F0 43 40 ..` は申告パラメーター値の問い合わせであり、音声ピーク専用取得とは確認できていない。
- GUI表示も区別する。Master Editorの「Level」は音声ピーク `board_part.level`、Overviewの「VEL」はノートオン時のベロシティ活動表示である。
- 1パート型仮想ボードに同じピーク取得経路があるか、実機PLG出力が本体LCDメーターに反映されるかは未解決。
- この追加テーマは既存の最優先タスク `0x0042158F` の判定を置き換えない。ソースコードは変更していない。


## 2026-12-07 追加調査 — 本体・プラグインボード間の信号経路

- [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) を追加。SCI4制御SysEx、演奏MIDI、音声ストリームを別経路として整理した。
- `src/mame/ymmu2000.cpp` の接続定義から、SWP30スレーブMELO 18/19 → PLG1～3入力0/1、およびPLG出力0 → スレーブMELI 10～15のスロット対応を記録した。
- 仮想ボード側は `set_external_audio()` からSWP30 MEG入力へ入れる別実装であり、実機コネクターの電気的配線そのものではないことを明記した。
- 未解決は、PLG音声の最終MEGルート、物理信号形式、LCDパートメーターへの反映。
- 既存の最優先タスク `0x0042158F` は変更していない。ソースコードは変更していない。


## 2026-12-07 追加調査 — RAMダンプ格納場所の照合

- 指定されたURL `data/split-rom-dump-0x4000/ram-dumps` は、private-dataリポジトリの現在の `main` ブランチでは404となった。
- リポジトリのrootを確認した結果、現行のRAMダンプ格納先は `ram-dumps/` 直下である。ディレクトリ内には `0x00000000-0x160000.txt`（全体逆アセンブルテキスト、blob SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`）、アドレス範囲別テキスト、RAM snapshot、検査用BIN等が存在する。
- したがって、ユーザー指定の `split-rom-dump-0x4000` は現行mainのパスと一致していない。古いブランチ／移動前の構成である可能性はあるが、履歴未確認のため断定しない。
- 現時点で `ram-dumps/` の一覧からは、メーター関連RAMアドレスを含む独立snapshotファイル名を特定できていない。全体テキストはサイズが大きいため、必要なアドレス範囲の分割ファイルを先に絞る。
- 既存の05／06資料を照合し、今回の追加調査では既知事項を再結論化しない。新規に確認できたのは格納パスの相違と現行root直下の構成である。
- 次の作業: private-dataの `ram-dumps/` 配下のファイル一覧をアドレス範囲で絞り、Firmwareメーター領域 `0x00402DD8`、`0x0043E240`、`0x0043E00C`、`0x0043E282` およびPLG制御状態に関係するRAM領域の該当チャンクを読み込む。RAM snapshotの採取条件が分からない場合、静的な値だけから実機ピーク値や更新頻度を断定しない。


## 2026-12-07 追加調査 — RAMダンプの内容・アドレス範囲の監査

- private-dataの現行 `main` にある `ram-dumps/` をGit treeで再確認した。指定された `data/split-rom-dump-0x4000/ram-dumps` ではなく、現行の格納先は引き続き `ram-dumps/` 直下。
- `ram-dumps/00421590-0042158F.txt`（blob SHA `e1755e1dd3e53cd01a96d8810e1573048a48c167`）の内容は、`0x0C4434`、`0x0CF864`、`0x0D0CD4`、`0x0FA390` 等のROMコード位置を列挙した一覧であり、`0x0042158F` の実行時RAM値を記録したダンプではない。ファイル名だけでRAM snapshotと扱わない。
- `ram-dumps/0x00042100-0x200.txt`（blob SHA `f6d959640528eaf1e783f894081d144323e71515`）は、アドレス `0x00042100` からのSH系命令逆アセンブルである。RAMの `0x0042158D`／`0x0042158F` とはアドレスが異なり、同一領域のダンプとして扱わない。
- `ram-dumps/0x00041D00-0x200.txt`（blob SHA `fedbc72e9c1c7a4f5cdfce159b7de32bccb6a144`）も `0x00041D00` からの命令列であり、`0x00402DD8` 等のRAM内容そのものではない。
- `script1.txt`（blob SHA `d9cad5c76dcd71fdaceb187636e39eaab6c31955`）は複数のROM load siteを `sh2dis.py` で逆アセンブルするPowerShell作業記録。例として `0x000C9E2A`、`0x000DA664`、`0x000EDD7C`、`0x000F0C44` 等を扱う。`script2.txt`（blob SHA `1f937cf8e386fbfe561a69f88a528575ccdf3cee`）は1,149行で、今回検索したメーター対象アドレス文字列は含まれていなかった。これらは解析用補助資料であって、操作前後RAM差分ではない。
- Git tree上、今回対象にした `0x00402DD8`、`0x0043E240`、`0x0043E00C`、`0x0043E282` の実行時RAM範囲を直接示す独立テキストチャンクは確認できなかった。既存の256KiB snapshot BIN 4点は存在するが、今回のGitHubファイル取得経路ではバイナリ内容の読み出し・アドレスオフセット照合まで完了していない。したがって、これらのアドレスの新しい値・差分は報告しない。
- **今回の確定事項:** ファイル名に `00421590` が含まれる一覧ファイルと、`0x00042100` の逆アセンブルを、RAM実測値の証拠として誤用してはならない。対象RAMアドレスと同じアドレス空間・同じ採取条件を持つデータが必要。
- **未解決:** `0x00402DD8` の16パート目盛りとPLG音声との関係、`0x0043E240`／`0x0043E00C`／`0x0043E282` の実行時内容、実機PLG出力が本体LCDメーターへ反映される条件。
- **次の作業:** 既存snapshot BINの正確なベースアドレス・採取条件をREADMEやスクリプトから確定し、読める形式で対象オフセットを抽出する。並行してFirmware側の `0x00402DD8` writerとPLG音声のMEG/MELIルートを命令列・接続定義で追い、両者の直接接続があるかを検証する。データがない場合は「未確認」のまま維持する。


## 2026-12-07 追加調査 — LCDメーター値の意味とPLG音声ピークの区別

- `doc/native-engine.md` §6.148／§6.188、`src/mu2000.cpp`、`src/xg/native_driver.h` を基準コミット `4032712f56184d795e8d739036dd6b4915d524ab` で照合した。
- Firmware LCDメーターの既知経路は、音の管理処理（PC `0x0012921E`／`0x0012923E`）→ RAM `0x00402DD8` → 演奏画面処理 `0x000D1340` → `0x0043E240` → 平滑化 `0x0043E282` → LCD画面影 `0x0043DC9A`。画面処理は約25ms周期。
- native側のFirmware発音分のメーター再現はノートオン時に `m_ndrv.part_meter(part, vel)` を呼ぶ。実装 `native_driver::meter_of()` は `g = PART_GAIN - 1)、`v = (vel * g) >> 7`、上限127で目盛りを計算する。PART_GAINはパート音量・エクスプレッション・マスター音量・インサーション損を含む。
- したがってnative側で再現しているLCDメーター値は、ノートベロシティ×パートゲインから作る目盛りであり、PLGから戻る音声サンプルの瞬時ピーク測定値ではない。単純なベロシティ表示とも異なる。
- MAMEの接続定義でPLG音声のSWP30スレーブMELI戻り経路は確認済みだが、その戻り音声をサンプル単位で測って `0x00402DD8` に書く処理は今回の資料・実装照合では確認できていない。
- **未解決:** 実機FirmwareがPLG戻り音声を別経路で測定するか、PLGノートイベントのベロシティ由来目盛りを本体LCDへ反映する条件。実機側の別処理の不存在までは証明していない。
- 詳細を [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.1 に追記した。
- 次の調査は、Firmware側 `0x00402DD8` のwriter（PC `0x0012921E`／`0x0012923E`）とPLGスロットの音声戻り／演奏MIDI処理の接続を命令列で追う。可能なら `SMU2000_RAMTRACE`／`SMU2000_RAMWRITE` を使ったRAMTRACEで実機writerを照合する。
- ソースコード変更・機能実装は行っていない。


## 2026-12-07 追加調査 — Firmwareメーター関連命令列の再照合・旧記述訂正

- private-dataの分割逆アセンブル `0x0D1280-0x200.txt`（SHA `b9410a468e53e457b9638d5f70c62834f4016ebf`）、`0x0D1360-0x180.txt`（SHA `cc199ee1aea82cd0be10d55782896c6df3a299d4`）、`0x0D14E0-0x200.txt`（SHA `08a6cef158bbb986cb4aaaaaea6a34cd50380fd6`）、`0x0D16F0-0x300.txt`（SHA `7fbb099e84773a0dfe7356a46b4d8fcf9c271d59`）、`0x129000-0x400.txt`（SHA `aebc5bd4e9de82afca2c0f217f6e933f19f04c8f`）を照合。
- **重要訂正:** 旧記録にあった `0x000D1340` を画面メーター処理の入口とする説明は誤り。実際は `0x000D1280` から始まる関数のエピローグで `MOV.L @R15+,R12` を実行する位置。従って「`0x00402DD8` → `0x000D1340` → `0x0043E240`」の経路図は撤回。
- **重要訂正:** `0x0012921E`／`0x0012923E` は `0x001291BE` 内の64件ループでR6を増加させる `ADD #1,R6`。音量値を生成・書き込む命令ではない。
- `0x000D1348` は `0x0043E282` から66byteを0で埋め、`0x0043E2C7` も0にするhelper。
- `0x000D136A` は `0x0042158F` を読み、64byteの作業領域を構築後、`0x0043E240 + index` に条件付きでbyteを書き込む。併せて `0x0043E00C + index` を参照する。値の製品上の意味は未確定。
- `0x001291BE` は `0x001F528C` の64byteを走査し、値が64未満なら `0x00428E95 + value * 0x0134` からbyteを読み、stack上の作業領域へ格納する。
- `0x000D16A0` は `0x0042158F` を5bit右シフトして0／1を得て32倍し、offset 0／32を選択。その後16件を処理する。これは32件を一度に走査する処理ではなく、32枠のうち選択された16枠を扱う経路と確認できた。したがってCURRENT-FINDINGSの1.4の説明も修正した。
- `0x000D16A0` には `0x0043E240 + index` と `0x0043E282 + index` を平均して後者へ書き戻す処理がある。従って後者はこの経路で平滑化作業領域として使われる。
- 全体逆アセンブル `0x00000000-0x160000.txt`（SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`）を全文検索したがliteral `0x00402DD8` は見つからなかった。間接参照・別基点アクセスは否定できないため、「ROM全体に参照が存在しない」とまでは結論しない。
- **残る問い:** `0x0043E240` のbyteの生成元と意味（音声振幅か、voice／演奏状態由来の表示量か）、`0x0043E00C` のfield意味、PLGのMELI戻り音声がこれらの値へ影響する条件。nativeの `meter_of(part, vel)` 式はnative再現実装の事実であり、実機Firmwareの式とは分ける。
- 詳細は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.2、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) の訂正節に記録した。
- **次の作業:** (1) `0x0043E240` と `0x0043E00C` の全writer／readerをROM全体で追う（直接literal以外にbase+offset・descriptor経由も確認）、(2) `0x000D136A`／`0x000D16A0` の上位callerと引数・表示モード条件を確定、(3) `0x0042158F` の0始まり／1始まり判定はPART＋／PART－の実測差分を取得するまで保留、(4) PLG演奏MIDIとMELI音声のどちらが値更新に影響するか、実機RAMTRACEまたは呼び出し条件で検証する。
- ソースコード変更・機能実装は行っていない。


### 追加訂正 — `0x000D16A0` のループ件数（2026-12-07）

- §3.2追記初稿では `R12=16` をループ件数と誤読して「16件」と記録したが、これは誤り。
- `ram-dumps/0x0D1C00-0x300.txt`（SHA `67e9dc6396effeb1f31861faafeb4d6d1ee8bb91`）末尾で、`0x000D1EBE` がR14を1増加、`0x000D1EC2` が32を設定、`0x000D1EC4` で比較し、`0x000D1EC8` から32未満なら `0x000D1772` へ戻ることを確認。
- **訂正後の確定事項:** R14=0～31の32回ループ。R10の0／32 offsetを加えたindex 0～31または32～63を処理する。R12=16は `0x0043E00C` の値との比較閾値であり、ループ件数ではない。
- [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.3、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) にも訂正を反映。


## 2026-12-07 追加調査 — PLG PartAssignから本体パート表示配列への接続

- `doc/plg-protocol.md` のPartAssign配置（3スロット、`0x0041F788 + slot*0x0841 + 1`）とFirmware逆アセンブルを照合。
- `0x000C0BDA(part)` はpart indexが16未満の場合、3スロットについて `0x0042104E + slot*16 + 2` のstatus byteが1であり、かつ `0x0041F788 + slot*0x0841 + 1` のPartAssign値が入力partと一致すると1を返す。これにより有効なPLG slotに割り当てられたpartを判定する。
- `0x000C0C18(part)` は同じ3スロットを走査し、PartAssign一致かつstatus=1のslotについて `0x0042104E + slot*16 + 12` のwordを読み、最大値を選ぶ。その最大値を `0x001294E8` へ渡して変換する。
- `0x001294E8` は `0x001F528C` のpart→voice index、`0x00428D64 + voice_index*0x0134` のvoice record、`0x0012C7FC` の戻り値、voice recordの `+0x12E`、`0x004226BE` を参照し、差分を0～128へclampした後、入力値と乗算して8bit右シフトする。各fieldの製品上の意味は未確定。
- `0x000D16A0` は32パート処理の各indexについて `0x000C0BDA` を呼ぶ。PLG割り当てに一致する分岐で `0x000C0C18` の戻り値を `0x0043E240 + index` へ格納する。したがって、PLG PartAssignから本体パート表示配列までのFirmware接続は確認済み。
- slot recordの `+12` wordは `0x000C3410` で8ずつ減衰し、0未満で0へclampされる。`0x000C2808` の3 slot処理からこのhelperが呼ばれる。`0x000C273A` 付近では3 slotの `+12` wordを0に初期化する。
- **未解決:** `0x0042104E + slot*16 + 12` へ非ゼロ値を設定するwriterと、値の由来。実音声ピーク、PLGからのレベル情報、MIDI／voiceイベント由来の活動量のいずれかはまだ特定できない。
- **重要な更新:** 「PLGは本体LCDメーターと完全に無関係」という説明は不正確。PartAssign経由でFirmwareの表示配列に接続する。ただし、これをPLGのMELI音声波形の直接ピーク測定と解釈する根拠はない。
- 詳細は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.4、[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) §6.1、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.7～§1.7.1。
- **次の最優先作業:** (1) `0x0042104E + slot*16 + 12` の非ゼロwriterを全ROMで探す、(2) `0x000C2808` のcallerと周期・割り込み条件を確定、(3) `0x000C0C18` が受ける値の生成元を追い、PLG SysEx応答・MIDIイベント・音声DSP状態のどれに由来するか判定する、(4) 実機RAMTRACEでslot +12と `0x0043E240` の同時変化を確認する。
- ソースコード変更・機能実装は行っていない。


### 追加照合 — 既存snapshot 4点のPLG slot状態

- `boot-check.bin`、`play1-check.bin`、`play2-check.bin`、`play3-check.bin` を各262,144 bytesのRAM imageとして `0x00400000` 基点で読み出した。
- 4点すべて、3 slotのstatus（`0x0042104E + slot*16 + 2`）=0、PartAssign（`0x0041F789 + slot*0x0841`）=0、slot value word（record +12）=0。
- 4点すべて、`0x0043E240` の64byteと `0x0043E282` の64byteも全0。
- snapshot SHA: boot `cd6e0d5d4f9b13cea30b1578acd46aacd3bfff9a`; play1 `256fe95f7b287b55c2d0a3e2e48c0c487a96b89a`; play2 `5264208b6e7001fa0349166901faaa88d364bbc2`; play3 `95d796905c1965bd1623ddd905cea17230a5024a`.
- **判定:** これらはPLG slot inactive／PartAssign未設定の状態。ファイル名がplay1～3であっても、PLG演奏中またはslot active時のsnapshotとは確認できないため、非ゼロwriterの根拠に使えない。
- 詳細は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.5。


## 2026-12-07 追加調査 — slot +12の非ゼロwriterを特定

- 全体逆アセンブル `0x00000000-0x160000.txt` で `0x000C0B96` が `0x0042104E + slot*16 + 12` へwordを書き込むwriterと確認。
- `0x000C0B96` の引数はR4=part index、R5=byte値。R5をunsigned byteとしてR12へ取り込み、1bit左シフトして `R12=R5*2` とする。
- 3 slotを走査し、record `+2` status byteが1、かつ `0x0041F788 + slot*0x0841 + 1` のPartAssignがR4と一致する場合、R12をrecord `+12` wordへ書く。
- 全体逆アセンブルで `0x000C0B96` の直接callerは `0x00132B48` の1箇所。callerはイベント処理コード内にあり、R4はdescriptor `+0xEC`（part index）、R5はその処理関数の入力R6を保持したR13。descriptor `+0x132` が非ゼロの分岐で呼ばれる。
- 同じコードクラスタの `0x00132B68` はMIDI CC番号64／66／84／120／123／124／125を分岐処理する。したがって周辺はMIDIイベント処理である。
- **強い推定:** `0x000C0B96` に渡るR5はPLG割り当てpartのイベント強度値で、note-onならvelocityの可能性が高い。writerは2倍してslot +12へ保存し、`0x000C3410` が8ずつ減衰させるため、実音声サンプルピークよりイベント強度のpeak-hold風値と整合する。
- **未確定:** `0x00132A14`／`0x00132A34` へ入る上位callerがR6に渡す値の定義。note velocityと断定せず、現段階では「event value（velocity候補）」とする。
- これにより「slot +12の非ゼロwriter未特定」という旧記述を更新した。詳細は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.6、[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) §6.1。
- **次の作業:** (1) `0x00132A14`／`0x00132A34` の上位callerと引数契約を追う、(2) descriptor `0x0043FB00`／`0x0043FB28` の生成元・`+0x132` flagの意味を追う、(3) 実機RAMTRACEでMIDI note-on velocityとslot +12の2倍関係・減衰を検証する、(4) MELI音声振幅の検波経路が別に存在するかを並行して確認する。


### 追加確認 — slot +12 writerの入力はnote velocity候補

- `0x00132A14` はdescriptor pointerをR4で受け、R0をdescriptor `+36` へ保存し、`0x004226BD` を0にして `0x00132A34` へ分岐。
- `0x00132AA8` でR14=descriptor pointer、R13=入力R6、R12=入力R5を保持する。`0x00132AB6` はR13（入力R6）が0ならwriterに到達せず終了。
- 後続処理はR12（入力R5）をdescriptor `+15`／`+16` と比較して範囲判定。R5=note number、R6=velocityの組み合わせと整合。
- `0x00132B42` でdescriptor `+0xEC` をpart indexとしてR4へ、元のR6をR5へ渡し、`0x000C0B96` へtail-jump。
- 近接する `0x00132B68` はMIDI CC番号64／66／84／120／123／124／125を分岐処理するため、このコードクラスタはMIDIイベント処理。
- **強い推定:** slot +12の入力はnote velocityで、velocity=0相当を除外した後に2倍してslot +12へ保存する。時間減衰と最大値集約からpeak-hold風のノート活動表示と考えるのが整合的。ただし上位callerの引数契約未確認のため確定ではない。
- 詳細は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.7。


## 2026-12-07 追加作業記録 — PLG音量情報経路

- ユーザー指定の解析テーマとして、実機PLG PartAssignから本体表示配列 `0x0043E240` へ至るFirmware経路の追加照合を継続。
- 今回は `0x00132A14`～`0x00132B5E` のevent handler条件を確認し、`0x000C0B96` へのwriter到達にdescriptor有効状態、note範囲、R6非ゼロ、`+0x132` flagが関係することを記録した。
- R6=note velocityは引き続き強い推定であり、上位callerの引数契約を確認するまで確定扱いしない。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.8。
- 既存の最優先タスク `0x0042158F` の結論・優先順位は変更していない。ソースコードは変更していない。


### 追加作業記録 — event handler周辺dispatchの確認（2026-12-07）

- private-data chunkの `0x00132A14`～`0x00132BEE` を再照合。descriptorの有効状態・note範囲・R6非ゼロ・`+0x132` flagを経てslot writerへ到達する条件を再確認した。
- 隣接する `0x00132B68` はCC番号64／66／84／120／123／124／125を別handlerへ振り分ける。周辺がMIDI event処理である根拠だが、R6の意味をvelocityと確定する証拠ではない。
- `0x00132A14` の上位caller、R5/R6設定箇所、descriptor登録・生成元は当該chunk内では未特定。次の解析対象として維持。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.9。


### 追加作業記録 — descriptor child-list機構（2026-12-07）

- private-dataの隣接chunkで `0x0012F5A0)／`0x0012F5BC) のlinked-list登録・解除helperを確認した。nodeのowner／next linkは `+0x20)／`+0x24)、headerのhead／tail管理は `+0xF0)／`+0xF4)。node poolは `0x00424364) 基点で `0x94) stride。
- `0x0012ED20) がnodeを初期化・登録し、`0x0012ED88) が解除・unlinkする。 `0x00133BB6) は親descriptor `+0xF0) からlistを走査し、`0x00132A34) の `+7) 分岐から呼ばれる。
- node poolとnote handler descriptor、`+0x132) flag、R5/R6の意味は未確定。異なる構造を同一視しない。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.10。


### 追加作業記録 — node pool確保と部分初期化の再照合（2026-12-07）

- 登録処理は `0x0012ED20` 起点ではなく、`0x0012ECE0` 起点の関数内にあることを整理した。
- pool index管理 `0x0012ECAA`／`0x0012EC80`、node address計算 `0x00424364 + index * 0x94`、部分初期化helper `0x0012F436)、list登録 `0x0012F5A0` の順序を確認。
- `0x0012F436` はnode全体初期化ではなく、+0x7F flag操作後に `0x0012E314` へ処理を委譲する。node状態操作は複数helperに分散している。
- 未解決は `0x0012ECE0` の上位caller、header生成元、引数R4/R5/R6と登録数R14の意味、node field map。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.11。


### 追加作業記録 — free-index ringとnode flag helperの再照合（2026-12-07）

- 前回§3.11のpool index管理説明を訂正。 `0x0012ECAA` はindex取得ではなく、`0x0043EABA` cursorと `0x0043EABC` countからfree-index ringの空き数を算出。
- `0x0012EC80` が `0x0043E9B8` のring entryからindexをpopし、`0xFFFE` を書いて使用中扱いにする。
- `0x0012EC5C` は解放indexを同ringへpush。
- `0x0012ECE0` の引数はR4=list header、R5=確保node pointer出力先、R6=要求node数と確認。
- `0x0012F32C` はnode+0x7F bit0をsetして `0x0012E230` へ、`0x0012F436` は同bitをclearして `0x0012E314` へtail-jump。
- `0x0012E230`／`0x0012E314` の操作先tableは特定したが、flagの意味・node byte0のID体系は未確定。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.12。


### 追加作業記録 — node関連record生成経路（2026-12-07）

- `0x0012DE48` を追跡。R4 keyで `0x001F4F58` pointer tableを引き、対応recordの+0～+0x10付近へ複数wordを生成する処理を確認。
- `0x0012F354` 付近のnode構築処理はnode+0x28 pointer、node+0x02=0、node+0x01=2を設定し、`0x0012A8E8`／`0x0012DE48` を呼ぶ。
- `0x0012A8E8` は複数helperを連鎖呼出しするため、次にnode field mapと各helperの書込範囲を追う。
- 未解決: key-indexed recordの各wordの意味、node byte0のID体系、node poolとPLG note handler descriptorの関係。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.13。


### 追加作業記録 — node構築helperのdescriptorデータフロー（2026-12-07）

- 0x0012A8E8のhelper呼出順と、0x0012A964／0x0012AA80／0x0012B0A4／0x0012B72Cの主な入出力を確認。
- descriptor+0xECは識別値変換に、descriptor+3は3つのbyte tableのindexに使われる。
- 0x0012AA80はnode+0x10を複数入力から計算し、0x0012A964はdescriptor由来byte列をglobal work areaへ展開する。
- 次は0x0012AD20、0x0012ABC8、0x0012ADD0、0x0012AE80、0x0012AC98、0x0012AED0、0x0012AF96、0x0012AFCEのnode書込fieldを個別に整理する。
- 並行して0x001F4F58 pointer tableのkey体系、node byte0の生成元、0x0012ECE0の上位callerを追う。
- PLG note handler descriptorとの同一性やPartAssignとの対応は、実際のpointer/field連鎖が確認できるまで保留。
- 詳細: 05-plugin-board-volume-path.md §3.14。


### 追加作業記録 — node構築helperのfield map拡張（2026-12-07）

- 0x0012A8E8のcall siteとR4/R5/R6の引き継ぎを再確認。
- 0x0012AD20、0x0012ABC8、0x0012ADD0、0x0012AE80、0x0012AC98、0x0012AED0のnode書込offsetとglobal work area更新を記録。
- 次は0x0012C360、0x0012AF96、0x0012AFCE、およびtail-jump先0x00126FD0/0x00127054等を追い、未記述fieldの生成元とnodeの実行時利用箇所を確認する。
- node fieldの製品上の意味・単位は推定で命名せず、table内容・利用側・実機traceとの照合を優先する。
- 並行して0x001F4F58のkey体系、node byte0の生成元、0x0012ECE0の上位callerを追う。
- 詳細: 05-plugin-board-volume-path.md §3.15。


## §3.16 次の調査項目（node構築後半）

1. `0x001286B6`、`0x0012C110` と `0x0012C360` の呼出元・利用先を追い、descriptor byte `+2` の分岐条件を整理する。
2. `0x00127288`、`0x001272F4`、`0x00127338`、`0x00127384` と `0x00127594`／`0x001275C4`／`0x001275E6` の係数・table参照を解析し、変換式を復元する。
3. global `0x0043E966～0x0043E969`、`0x0043E96F`、`0x0043E970`、`0x0043E972`、`0x0043E988`、`0x0043E98A`、`0x0043E99E` のread側を探し、用途を特定する。
4. node+108、+110、+111、+113等の利用側を追い、node fieldの意味を生成処理だけでなく消費側から絞る。
5. ここで扱うdescriptor構造体と `0x00132A14` note handler descriptor、PartAssignとの対応は引き続き別途検証する。


## §3.17 次の調査項目（変換関数）

1. `0x001E54A4`、`0x001E54E4`、`0x001E5554` のtable内容を抽出し、値域・単調性・対応関係を比較する。
2. `0x0014523C` の演算式を復元し、`0x00127594` の固定小数点演算を確定する。
3. `0x0043E966～0x0043E969`、`0x0043E96F`、`0x0043E970`、`0x0043E972`、`0x0043E988`、`0x0043E98A`、`0x0043E99E` の読み出し側を特定する。
4. node+109、+112、+117、+120を参照する全利用箇所を探し、生成値の用途を確認する。
5. 4変換関数の呼出元にある入力R5の生成元を追い、各設定byteとの意味的対応を検証する。
6. descriptor byte `+26～+28` とnote handler descriptor、PartAssignの対応は独立に検証し、推測で同一視しない。


### 追加作業記録 — 固定小数点比率計算とglobal work areaの読み出し側（2026-12-07）

- `0x00127594` の呼出しを再解析し、`max(R4-R5,0) << 16` を分子、`0x001E5554` のindex wordを除数とする16.16固定小数点比率計算と確定。`0x0014523C` は32bit unsigned integer division routineで、除数0時は `0x0043DAC4=0x0000044E` を書いて0を返す。
- global `0x0043E96F/0x0043E970`、`0x0043E972/0x0043E988`、`0x0043E989/0x0043E98A` は `0x0012DE82` 付近でtable参照を介してpointer-table recordの+12/+14/+16へ反映。
- global `0x0043E966～0x0043E969` は `0x0012E0B0`／`0x0012E53C` 付近で2byte結合値としてrecord+102/+104等へ反映される。
- `0x0012B3B0` 付近は `0x001F4F58` pointer tableの複数recordの+112～+122付近を初期化。+117/+120についてはアクセス幅の違いに注意し、同一fieldと即断しない。
- **訂正:** `0x00127594` の説明を補間処理から固定小数点比率計算へ修正。
- 次は `0x001E54A4`／`0x001E54E4`／`0x001E5554` の実データを取得できるdump範囲・別データ源を確認し、係数列の性質を調べる。並行してpointer-table recordとnode pool entryのpointer／stride／呼出元を比較し、同一構造か別構造かを確定する。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.18。


### 追加作業記録 — pool indexとpointer tableの対応（2026-12-07）

- sourceのmanifest/READMEを再確認。対象chunkはRAMスナップショットではなく、`0x00000000-0x160000.txt`由来のFull ROM disassembly。対象区間は `[0,0x160000)`。
- `0x0012EC80` pop index → `0x0012ECE0`で `0x00424364 + index*0x94` のnode pointerを生成。free-index ringのwrapは0x80。poolは128 slot、stride 0x94。
- `0x001F4F58`は4byte pointer tableとしてindex*4で参照される。`0x0012F436`／`0x0012F32C`はnode byte0をkeyに同tableを参照。`0x0012B3B0`はtable index 16～89の参照先に+112～+122のword初期値を設定。
- **強い推定:** pointer tableはpool indexと同じslot namespaceを共有し、pool node本体か1:1対応recordを指す。
- **未確定:** pointer entry実値とpool addressの一致、node byte0の初期化箇所、field semantics。
- 次の優先作業:
  1. node byte0の設定元とfree-index ring初期化経路を特定し、pool indexとの一致を確認。
  2. full ROM imageまたは別table dumpを探し、`0x001F4F58`と`0x001E54A4/E4/5554`の実値を取得。
  3. pointer tableのentry数とindex 0～127の割当範囲を確認。
  4. node pool recordとPLG note handler descriptorの関係は別途検証し、同一視しない。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.19。


### 追加作業記録 — free-index ring初期化モードと別index registry（2026-12-07）

- `0x0012EBCA`→`0x00136832` でglobal `0x0043FB5C` を読み、free-index ring初期化を分岐する。zero時はindex 0～127をfreeとしてcount=128、nonzero時は0～125のみfreeとしてcount=126（126／127は初期free listから除外）。
- `0x0012EC80`／`0x0012EC5C`／`0x0012ECAA` のpop／push／空き数計算と、ring base `0x0043E9B8`、cursor `0x0043EABA`、count `0x0043EABC` を再確認。
- `0x004223A0` byte arrayと `0x0043E950` count wordは別のindex registry。`0x0012C4C4` が追加、`0x0012C4E0` が検索、`0x0012C53E` が走査してpool node addressを計算する。
- **未解決:** `0x0043FB5C` の機能名とnonzero modeの条件、index 126／127の予約先、node byte0への初期store箇所、pointer table実値との照合。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.20。

### 次の調査優先順位（更新）

1. `0x00424364` pool内のnode byte0への書込元を探す。候補はpool全体初期化、node index registry登録時、またはpointer table構築処理。
2. `0x0043FB5C` の全read/write箇所を追い、126-slot modeの発生条件とindex 126／127の用途を特定する。
3. `0x004223A0`／`0x0043E950` の登録・解除callerを追い、free-index ringとの状態遷移を対応付ける。
4. `0x001F4F58` pointer table実値を得られる別データ源を探し、entryが `0x00424364 + index*0x94` と一致するか検証する。
5. node poolとPLG note handler descriptor／PartAssignの接続は、同一index namespaceだけで断定せず、pointerとcaller chainで照合する。


### 追加作業記録 — hardware modeとnode registry寿命管理（2026-12-07）

- `0x0043FB5C`は `0x001367FC`／`0x00136822` でhardware register `0x0080069C`／`0x0080269C` の設定・解除と連動。`0x00136832`はgetter。free-index ringの128／126初期化分岐はこのstate byteに依存。
- `0x00129702`／`0x0012974C`は `0x001F4F58` の全128 entryを走査し、参照先+0x12へ `0xF0FF`、pool node+0x7Fのbit7をclear。
- `0x004223A0`／`0x0043E950`は別のnode registry。`0x0012C4C4` add、`0x0012C4E0` search、`0x0012C50E` compact remove、`0x0012C53E` periodic scan。`0x0012C598`はnode+0x0Eを5減算し、負側でcleanupしてregistryから除外。
- **未解決:** hardware modeの製品上の意味と126／127予約理由、node byte0 store箇所、pointer table entry実値、node+0x0Eの単位・周期、registry追加caller。
- 詳細: 05-plugin-board-volume-path.md §3.21。

### 次の調査優先順位（更新）

1. `0x0043FB5C`のset/clear callerと `0x00132068`を追い、hardware setup stateの発生条件を確認する。
2. `0x0012C4C4`の全callerを探し、active/timed node registryへ追加される条件を特定する。
3. `0x0012C598`の呼出周期を決める上位loop／timer callbackを追い、node+0x0Eの時間単位を検証する。
4. node byte0へのstore箇所をpool初期化・index登録経路から引き続き探す。
5. `0x001F4F58`の実pointer値を得る別データ源を探し、pool base+index*0x94との一致を確認する。
6. PLG note handler descriptor／PartAssignとの対応はpointer/caller chainの証拠が得られるまで保留。


### 追加作業記録 — active node登録callerとpool初期化（2026-12-07）

- **登録caller特定:** 0x0012AE80がdescriptor byte+0x46をtable 0x001E69F0で変換しnode+0x0Eへ格納、node+0x72=1としてnode byte0 keyで0x0012C4C4へtail-jump。active/timed registryへの登録元を確認。
- **countdown cleanup:** 0x0012C598はnode+0x0Eを5減算。負側到達でnode+0x72を0にし、helper列でcleanup。0x0012C53Eがregistry entryを削除。
- **pool-wide init:** 0x00132068はbase 0x00424364、stride 0x94、128 slotを0x0012F520で初期化し、別の64 descriptor array（base 0x00428D64、stride 0x134）も初期化する。node byte0はkeyとして読むが、確認した範囲ではstoreしない。
- **hardware lifecycle:** 0x0013AFA8は0x001367FCでhardware stateをset。0x0013B0C8は条件0x0200で0x00136822を呼んでclearし、0x00132068でpool／descriptorを再初期化。
- 詳細: 05-plugin-board-volume-path.md §3.22。

### 次の調査優先順位（更新）

1. 0x0012C53Eの上位callerを探し、registry scan周期を特定。現時点で直接参照は未発見。
2. 0x001E69F0のtable実値を得られる別ROM／table dumpを探し、descriptor byte+0x46とnode+0x0Eの対応を調べる。
3. node byte0へのstore箇所をさらに追う。0x00132068／0x0012F520でもstoreされず、初期RAM imageまたは別pool setupが候補。
4. 0x00428D64の64 descriptor arrayとnode poolの対応、各descriptor fieldの用途を調べる。
5. 0x0013AFA8／0x0013B0C8の上位callerを追い、hardware state set/clearの条件と126／127 slot除外の理由を確認。
6. pointer table 0x001F4F58の実pointer値を別データ源で取得し、pool base+index*0x94との一致を検証。

## 2026-12-07 追加作業 — BパートMIDI受信・音量経路
- 依頼に基づき、BパートのMIDI受信indexと受信後の音量経路を並行照合した。詳細根拠は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24、現在有効な結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.9。
- 既定設定のMIDI IN B（port=1）は `rcv_part()` で内部index 16～31を要求し、RAM上の受信先設定が既定なら同じindexを返す。受信先変更時は別indexになり得る。
- B indexが正しく渡っても、Native `fill_meter(...,16)`、Firmware `m_fw_meter[16]`、`if (part < 16)`、16要素の合成・平滑化により、音量値は現行メーター経路から除外される。
- Firmware ROMの `0x000D16A0` は32パートbankでindex 0～31を走査するため、B範囲を含む。Native側の16要素制限とは別系統として扱う。
- この追加作業は既存の最優先タスク `0x0042158F` の結論を置き換えない。次は受信先RAMの実測と、BパートをNative演奏／Firmware委譲の双方で追うこと。


### 追加作業記録 — Bパート経路の5段階再照合（2026-12-07）

- 受信先決定、Native演奏イベント、Firmware委譲ノート、25ms周期の音量合成・平滑化、LCD描画の5段階をソース順に再確認。詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.8、結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.10。
- MIDIイベント処理は `rcv_part()` の戻り値をpartとして保持し、Nativeイベント列またはFirmware発音数配列へ渡す。B indexを16未満へ丸める処理は確認されない。
- Firmware委譲時は `m_fw_notes[64]` がB indexを保持可能だが、メーター値・更新時刻は `part < 16` で除外。
- 25ms周期のNative集計・Firmware値合成・平滑化はいずれも16要素。
- `draw_meter()` は16パート固定のLCD配置で、同関数内にPLAY表示モード `0x42158D` によるindex範囲切替は確認されない。画面保護条件があるため単純な描画拡大は行わない。
- 64パート配列への変更だけでは不十分。表示モード別のindex選択、LCDセル配置、描画所有権の設計が必要。
- private RAM dumpの新規解析・実機表示との比較は今回行っていない。実機受信先RAMと各表示モードのLCD占有範囲は未確認。


## 2026-12-07 追加作業記録 — writer dispatch経路の5段階照合

対象: Private ROM全体逆アセンブル 0x00000000-0x160000.txt（blob SHA 9286e2818a866fe1d2b27b58c2a677453c295d6a）。静的命令列のみを照合。実機RAM差分・動的トレースなし。

1. **0x000CA0D0の到達元:** 0x0012CF9A～0x0012CFB4のレコード処理から間接JMP。R4はrecord+0xDE、R5はrecord+0xDDと+0xF6を使う参照値から生成される。
2. **0x000CA0D0の条件:** R4／R5を0x0043DE50／0x0043DE51に保存。R4<=35なら0x0043DE53+R4にR5も保存する。
3. **0x000D0C40の到達元:** 同じdispatch stubからrecord+0xF6のbyteをR4に渡して間接JMP。関数内部では0x000CF044の戻り値=1、R4<=65、0x0043E23Aの状態条件が書き込み可否を決める。
4. **0x000FA104の条件:** 比較ループ内の条件分岐先でR14を0x0043DE52に保存し、同じ値を0x0043E30C等にも保存する。R14の意味と操作上の生成元は未解決。
5. **reader側との照合:** 0x000D3D1Cは0x0043DE50／0x0043DE52を読み、0x00421561の状態と0x0043DE50<=35を条件に分岐する。これらのRAM byteをPLAYモード値やパート番号と断定しない。

### 今回の判定・残件

- 静的dispatch経路は確認済み。以前の「静的直接呼び出し元が見つからない」は維持しつつ、間接JMP経由の到達元を追記した。
- record+0xDD／+0xDE／+0xF6の製品上の意味、dispatch元の上位呼び出し元、PART＋／PART－との対応は未解決。
- 0x0042158Fの0始まり／1始まりは未判定のまま。実機RAM差分・動的トレースが必要。
- 次はdispatch元レコードの生成・登録側と、0x000CF044の戻り値生成経路を追う。実機差分が用意できる場合は同じタイミングで0x0043DE50～0x0043DE53、0x0042158D、0x0042158Fを採取する。
- ソースコードは変更していない。


## 追加依頼：Bパート音量格納先・更新処理の追跡（2026-12-07）

- [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.23 と [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.9 に、B index 16～31のNative Engine格納先とFirmware ROM側の別経路を追記した。
- 現時点の結論は、受信indexは既定設定で16～31として維持されるが、Native側の音量保持・集計・平滑化は16要素に制限されているためB範囲を取りこぼす、というもの。
- 実機Firmware ROMの `0x000D16A0` は32回走査し、bank offset 0のときB範囲を `0x0043E240+index` と `0x0043E282+index` の対応位置へ反映する。
- RAMTRACEによる実行時値の検証は未実施。ROM dumpは逆アセンブル資料であり、実行時RAM snapshotと混同しない。
- この追加依頼は既存の最優先タスク `0x0042158F` の番号体系判定を置き換えない。ソースコード・feature branchは変更していない。


### 追跡続行：Native slot保持とメーター更新周期（2026-12-07）

- `native_pump()` → `m_ndrv.note_on/off(e.part,...)` → `fresh(part,note)` → `slot_use.part` の経路を確認。B index 16～31はNative発音slotまで保持される。
- `fill_meter(dst,16)` はrelease tail中のslotも見る設計だが、part index 16以上を除外する。
- メーターは約25ms周期。Native集計・Firmware音補完・平滑化はいずれも0～15のみ。Firmware音補完の目盛り保持期限は4秒。
- 初期化で発音数64要素とメーター16要素をそれぞれゼロクリアすることも確認。
- 詳細を [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.24 に追記。ソースコードは未変更。
- 次はFirmware ROM側の `0x000D16A0` が読むsource table／bank selectorの意味と、`0x0042158F` との関係をさらに追う。既存最優先タスク `0x0042158F` の番号体系判定は維持。


### ROM bank selectorの再追跡と既存記述の訂正（2026-12-07）

- `0x000D16A0` 内で `0x0042158F` を5回右シフトし、selector 0～31ならbank offset 0、32～63ならoffset 16を生成する命令列を確認。64以上は別分岐。
- source側は `R14+R10` を参照するが、作業値／平滑化値のdestinationはそれぞれ `0x0043E240+R14`／`0x0043E282+R14`。source part indexとdestination indexを同じものとして扱えない。
- `0x0042158D` は呼び出し側で `0x0D136A`／`0x0D16A0`／`0x0D1F04` の処理経路選択に使われる。
- 以前の「32 indexを走査してB範囲を同じdestination indexへ反映」という記述を訂正。詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.10 と [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.25。
- 次は `0x0D136A` と `0x0D1F04` の対比、selector 64以上の分岐、R14ループの終端条件を追う。最優先タスク `0x0042158F` の番号体系判定は継続。


### 追跡続行：selector mode 0/1/2の関数比較（2026-12-07）

- `0x0042158D` の値0/1/2が、それぞれ `0x0D136A`／`0x0D16A0`／`0x0D1F04` を選択する呼び出し側分岐を確認。
- mode 0 (`0x0D136A`) は呼び出し時R4をループ上限として使用する可変長ループ。呼び出し後にR4=16を設定する命令があるため、関数引数と復帰後の値を混同しない。
- mode 1 (`0x0D16A0`) はselector `0x0042158F` からbank offsetを算出し、source側にR14+R10を使う。destinationはR14ローカルindex。
- mode 2 (`0x0D1F04`) はR12=0から16までの固定16ローカルindex loop。work/smoothing destinationはそれぞれ `0x0043E240+R12`／`0x0043E282+R12`。
- これにより、以前の「`0x0D16A0` が32 indexを走査する」というACTIVE-TASK内の旧記述も訂正対象。3関数を同一の32-part loopとまとめる根拠はない。
- 詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.11、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.26。
- 次はselector 64以上の別分岐と `0x0042158F` の全設定箇所を追い、mode番号の意味を裏付ける呼び出し元・UI設定処理を探す。ソースコードは未変更。


### 追跡続行：selector setter・fallback・mode 3（2026-12-07）

- `0x0042158F` のROM内参照箇所を検索し、`0x0D0C24`、`0x0D0C88`、`0x0D136C`、`0x0D16A4`、`0x0D3ED0` を確認。
- `0x0D0C88` は入力R14をselectorへ書くが、64以上は書き込みを抑止する。
- `0x0D0C24` はselector=66のとき `0x00421590` から値をコピーする特殊処理。その後 `0x0042158D` へ入力値を保存する。66の意味は未確定。
- `0x0D16A0` のselector>=64経路はR10=0。64以上の値を別bank offsetとして解釈していない。
- `0x0042158D` は値3も分岐対象。mode 3は `0x0D136A` をR4=3で呼び、mode 0は同関数をR4=16で呼ぶ。
- 詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.12、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.27。
- 次は `0x0014523C` と `0x00421590` の参照・設定元を追い、selector 66とmode 3の意味を絞る。ソースコードは未変更。


### 追加訂正：`0x0014523C` の役割（2026-12-07）

- `0x0014523C` の実体 `0x14523C` を別ROM chunkで確認。R1÷R0の整数商をR0へ返す除算ルーチン。
- `0x0D136A` はselector÷R4の商にR4を掛け戻してR12に保存する。式は `floor(selector/R4)*R4`。selectorをR4単位で切り下げる処理であり、selector×R4ではない。
- mode 0（R4=16）では0/16/32/48、mode 3（R4=3）では3単位の切り下げ値。selector>=64ではR12=0。
- [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.13、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.28に詳細を記録。先行節の説明は本訂正を優先。
- 次は `0x00421590` の参照元と `0x0042158F=66` の例外条件、ならびに `0x0D136A` の0除算到達可能性を追う。ソースコード未変更。


### 追加訂正：mode 3とselector setterの分岐条件

- mode 3のR4は3ではなく32（`0x0D10F8`、BSR delay slot）。mode 0はR4=16（`0x0D10D8`）。よって `0x0D136A` のselector bank offsetはmode 3で0/32、mode 0で0/16/32/48。先行記述のmode 3=3は訂正。
- `0x0D0C40～0x0D0C8E` のsetterはR14>65で全体を抜けるが、R14>=64の書き込み抑止はstate=55経路のみ。state=0/1およびその他state経路では64/65を書き得る。
- `0x00421590` はこの0x0D0000 chunk内では `0x0D0C2E` だけで参照。selector=66時に読み出して `0x0042158F` へコピー。chunk外の設定元・意味は未確定。
- 詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.14、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.29。次はselector=66が生成される経路、`0x00421590` のRAM初期化／ROM全域参照、state値の由来を追う。


### selector=66の追加調査結果

- `0x0D4000～0x0D7FFF` の `0x0D474A～0x0D4758` でも、selector=66なら `0x00421590` のbyteを `0x0042158F` にコピーする処理を確認。`0x0D0C24～0x0D0C32` と同型。
- 置換後selectorは `0x0D475C` で取得され、`0x00125EC0` / `0x000D5AC4` へ渡される。
- 6 chunk（0x0C0000、0x0D0000、0x0D4000、0x0E0000、0x140000、0x144000）を確認。`0x00421590` 明示参照は0x0D0000と0x0D4000 chunkで各1箇所。他chunkで文字列一致なし。ROM全域を網羅した検索ではない。
- 次は `0x00421590` への書き込み箇所をさらに探す。文字列検索だけでなく、RAM初期化表・ポインタ経由アクセス・関連setterを確認する。state=0/1/55の由来も別途継続。

### 追加調査：selector=66 fallbackの分岐展開

- `0x0F8000～0x0FBFFF` の `0x0FA71C～0x0FA912` 内で、`0x0FA7F6`、`0x0FA862`、`0x0FA878` の3箇所に `0x00421590` 読み出し→`0x0042158F` 書き戻しを確認。各々selector=66比較の直後に実行される。
- 同一関数内の `0x0FA80E～0x0FA81C` は別RAM `0x0043E0F0` に66を書いて `0x000D0884` を呼ぶ。selector byteへの直接書き込みではないため、selector=66の発生元とは未確定。
- `0x0FA62E～0x0FA68C` には入力R4が64以上なら抜ける処理と、64未満で `0x00421C32` 状態値を使う処理がある。selector setterとの直接関係は未確認。
- 次は `0x0042158F` への実際のbyte書き込み命令を抽出し、値66を直接書く命令と `0x00421590` の初期化候補を探す。併せて `0x0043E23A` のstate設定元を追う。
### 今回の確認事項：selector直接storeとstate供給元

- selector直接store候補を2系統確認。`0x0D0C8A` はR14を直接格納。`0x0D3ED4` は `((byte[@R4] * 16) + byte[@R14] + 0xF0) & 0xFF` を格納し、続けて `0x0042158D` も更新する。
- `0x0D0C8A` の入力は `0x000CF044` の戻り値=1かつR14<=65。state=55だけ64以上を拒否。他state経路は64/65も書き込み得る。
- `0x0043E23A` の値は `0x0F9F48～0x0F9F4C` で `0x0D0C92` が返すレコードの+1 byteから取得。レコード選択は `0x0043DFF8` のmode byte 0/1/2で分岐。
- 次は `0x0D3ED4` のcallerと入力byteの生成元を追い、selector=66が実際に作られる条件を絞る。並行して `0x00421590` の書き込み元／初期化表を調べる。
### 今回の追加調査：selector setterの入力コンテキスト／stateレコード

- `0x0D3ED4` は `0x0D3D1C` 開始ルーチンのジャンプテーブル分岐。初期化経路ではR4=`0x0043E311`、R14=`0x00115F62`。該当分岐は `((byte[0x0043E311] << 4) + byte[0x00115F62] + 0xF0) & 0xFF` をselectorへ書き、後者byteを `0x0042158D` へ書く。
- ジャンプテーブルentry条件、入力RAM byteの生成元／値域は未確認。selector=66の生成可能性は保留。
- `0x0D0C92` のmode 0/1/2レコード選択を確認。mode 0は `0x0043DFF9`、base `0x001D23F0`、mode 1/2は `0x0043DFFA`、base `0x001D2450` / `0x001D24EC`。strideは12 byte。`0x0043E23A` は返却レコードの+1 byte由来。
- `0x00421590` は今回確認したROM chunkではfallback loadのみで直接store未発見。ROM全域の否定ではない。
- 次回: `0x0043E311` / `0x00115F62` の書き込み元、jump table entry、`0x00421590` 初期化元を調査する。
### 今回の追加調査：setter分岐のentryとselector=66条件

- `0x0D3E48` でR14=`0x00115F62`、R4=`0x0043E311`。`byte[0x00115F62]` が36未満ならword jump tableへ進む。
- jump tableのindex 0～3はすべて `0x0D3ED4` へ到達。従ってこのsetter分岐では `byte[0x00115F62]=0..3`。
- selector式 `(0xF0 + 16*x + y) & 0xFF` からselector=66となる必要条件は `y=2`、`x mod 16=5`（x=`byte[0x0043E311]`、y=`byte[0x00115F62]`）。実際のRAM値は未確認。
- `0x0D3D1C` への同chunk内遷移は `0x0D3BEE` のBRA。別chunk3範囲で直接BSRは未発見だが全ROM検索ではない。
- 次回: `0x0043E311` の書き込み元／値、`0x00115F62` の上流条件、`0x00421590` 初期化元。

### 今回の追加調査：setter入力RAMの近傍アクセス

- `0x0043E311` は `0x0D3E48` で設定され、`0x0D3EC0` でbyte読み出しされる。
- `0x0D4000-0x0D7FFF` では、`0x0043E30C` を条件付き0クリアする処理、`0x0043E30D～0x0043E310` を読み書きする処理を確認した。
- この隣接アクセスはRAM領域の構造を追う手掛かりだが、`0x0043E311` の書き込み元を直接示すものではない。

### 今回の追加調査：`0x00115F62` の書き戻し

- `0x0D3E46` でR14=`0x00115F62` を設定し、`0x0D3F18` の `MOV.B R12,@R14` でR12下位byteを書き込む。
- `0x0D3B44` から `0x0D3BEE` のBRAを経て `0x0D3D1C` へ移る。中間の `0x0D3C28` はR12を保存・復元するため、入力R12が後段に引き継がれる構造。
- R12を最初に設定するcallerと、値が0～3となる条件は未特定。

### 今回の追加調査：`0x00421590` の参照範囲

- 13個の0x4000-byte chunkで絶対アドレス表記を再検索し、検出箇所は `0x0D0C2E`、`0x0D4754`、`0x0FA370`、`0x0FA7F6`、`0x0FA862`、`0x0FA878`。
- 検出箇所はfallback byteの読み出しまたはポインタ設定。直接storeは見つからない。
- `0x0FA89A` はR9の下位byteをselector `0x0042158F` に書く処理で、`0x00421590` 自体への書き込みではない。
- 未取得chunk・間接アクセス・汎用メモリコピーは残るため、初期化元未特定の結論は維持。

### 今回の追加調査：音量メーターの配列名とwrite site

- `m_meter_lv[16]`: `fill_meter(m_meter_lv,16)` がNative slotから集計して書く。Firmware meterの値が大きく保持期間内なら `m_meter_lv[p]` へmerge。
- `m_meter_smooth[16]`: 25ms周期で `now + (tgt-now)/2` を書く平滑化配列。
- `m_fw_meter[16]`: Firmware delegated note-on時に `part_meter(part,vel)` を書く一時配列。`m_fw_meter_at[16]` は書き込み時刻。
- `m_meter_cell[16]`: LCD棒文字コードのキャッシュであり音量数値ではない。
- Native slot側の元データは `slot_use::vel`。note-on slot構築時に `su.vel=vel`。`fill_meter()` がslotごとの値を `dst[s.part]` に最大値集計する。
- `meter_of()` はワークRAM `PART_GAIN` を読み、`(vel * (PART_GAIN-1)) >> 7` を計算する。`part_cc::vol` / `expr` はCC7/CC11の制御状態で、メーター配列とは区別する。
- 主経路: `slot_use::vel` → `meter_of()` → `fill_meter()` → `m_meter_lv` → `m_meter_smooth` → `draw_meter()`。Firmware分は `m_fw_meter` から `m_meter_lv` へ合流。

### 今回の3段階調査：Native meterの16/64境界（2026-12-07）

今回の目的は、Bパート内部index 16～31がメーター値へ入らない理由を、配列宣言・描画・Native driverの各段階で切り分けること。

**第1段階：配列宣言と初期化**
- `m_meter_lv[16]`、`m_meter_smooth[16]`、`m_meter_cell[16]`、`m_fw_meter[16]`、`m_fw_meter_at[16]` は16要素。
- `m_fw_notes[64]` は64要素。発音中音数の追跡は64パートだが、Firmware meter値の保存先は16パートに限られる。
- Native engine切替時、`src/mu2000.cpp` 1641～1669行で上記配列を全要素初期化することを確認。

**第2段階：LCD描画のindex**
- `draw_meter()` は8列を描き、列ごとに `m_meter_smooth[2*c]` と `m_meter_smooth[2*c+1]` 相当の2値を読む。実際のindexは0～15のみ。
- `m_meter_cell[0..7]` と `m_meter_cell[8..15]` は上下段の文字コードキャッシュ。
- 演奏画面判定とLCDセル所有権の確認もある。数値配列を64要素にするだけではB側表示は実現しない。

**第3段階：Native driverとの境界**
- `native_driver::PARTS=64`。slotはpart indexとvelocityを保持し、通常音・ドラムのslot作成時に `su.vel=vel` を保存。
- `fill_meter(dst,n)` 自体は `s.part<n` のslotを集計する汎用関数だが、呼び出し側は `fill_meter(m_meter_lv,16)`。
- Firmware meter書き込みも `part<16`。Firmware値mergeとsmoothingもそれぞれ16回ループ。

**今回の結論**
Native driverのパート上限は64だが、mu2000側のmeter配列・Firmware meter経路・集計呼び出し・merge/smoothing・LCD描画が16パートに固定されている。内部64パート値の保持と、LCDで64パートを選択表示することは別々に設計する必要がある。

**次の調査候補**
1. MIDI port/channelからinternal partへの割当テーブルが、Native meterのpart indexと同じ番号体系を使う条件を再確認。
2. 実機Firmware側の演奏画面がパート番号／バンクを切り替える処理を追い、LCD 8列がどのパート範囲を表示するかを確認。
3. その仕様を踏まえ、64値保持だけ先行する場合とLCDページ切替まで含める場合の変更範囲を分離する。

詳細記録：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.24～26、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.39～41。ソースコードは変更していない。


### 今回の3段階調査：Firmware ROMのmeter modeとbank処理（2026-12-07）

**調査対象:** ROM dump `0x0D0000-0x0D3FFF.txt`（blob SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`）。ソースコード変更なし。

**第1段階：mode dispatcher**
- `0x0D10B4` がRAM byte `0x0042158D` を読み、mode 0/1/2/3を選択。
- mode 0は `0x0D136A` にR4=16、mode 3は同じ関数にR4=32を渡す。
- mode 1は `0x0D16A0`、mode 2は `0x0D1F04`。
- 0/1/2は16 local index、3は32 local indexを処理する。

**第2段階：source bankとdestination**
- mode 0/3ではselector<64なら `R12=floor(selector/R4)*R4`。mode 0のbank offsetは0/16/32/48、mode 3は0/32。
- mode 1はselector<64の場合、selectorを32単位に分けてoffset 0/16を選ぶ。64以上はoffset 0。
- mode 2は16回固定。
- Firmware ROM側のwork/smoothing RAMとして `0x0043E240` と `0x0043E282` を確認。ただしNative配列との厳密な対応やLCD最終表示先は未確定。

**第3段階：根拠の限界**
- Firmware内部に32 local indexを処理するmode 3が存在するのは確定。
- ただしmode 3がユーザー操作で選択できるか、Bパートを意味するか、結果がLCDのどこへ表示されるかは未確認。
- 従って「Firmware側がBパートをLCD表示している」とは結論しない。
- selector設定元とRAM work bufferの構造、LCD表示処理への接続を次の調査対象とする。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.27～29、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.42。


### 今回の3段階調査：mode 3の設定元と別dispatcher（2026-12-07）

対象ROM chunk: `0x0D0000-0x0D3FFF.txt`（blob SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`）。ソースコード変更なし。

**第1段階：mode byteのsetter**
- `0x0D0BA8～0x0D0C36` は入力R4を検証し、3以上を拒否して `0x0042158D` に書く。従ってこのsetterの値域は0～2。
- 別経路 `0x0D3E48～0x0D3EDA` は `0x00115F62` のtable index 0～3で共通分岐 `0x0D3ED4` に入り、そのbyteを `0x0042158D` に書く。こちらはmode 3も設定可能。ただしindex 0～3を生成する上流操作は未特定。

**第2段階：第2 dispatcher**
- `0x0D126C` も `0x0042158D` を読む別dispatcher。
- mode 0/1/2は `0x0D136A` / `0x0D16A0` / `0x0D1F04`。
- mode 3は `0x0D12DA` へ進み、別の状態確認・補助処理を行う。`0x0D10B4` dispatcherのmode 3（R4=32で `0x0D136A`）とは同じ処理ではない。

**第3段階：selectorとの区別**
- `0x0D0C40～0x0D0C8A` は `0x0042158F` selectorのsetter。入力R14上限65、state=55では64以上を拒否。
- `0x0042158D` mode byteとはアドレス・値域・役割が異なる。selector=66 fallbackをmode 3の設定と混同しない。

**結論・未解決**
mode 3はtable-driven setterから設定され得るが、ユーザー操作との対応はまだ不明。また、mode 3の実処理はdispatcherによって異なる。次は `0x00115F62` の上流writerと `0x0D126C` の呼び出し元・mode 3補助処理を追い、実際の画面／bank切替との関係を確認する。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.30～32、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.43。


### 今回の3段階調査：mode 3設定説の再検証と訂正（2026-12-07）

対象ROM: `0x0D0000-0x0D3FFF`、`0x0C4000-0x0C7FFF)、`0x0C8000-0x0CBFFF)、`0x0CC000-0x0CFFFF)、`0x114000-0x117FFF` 等。ソースコード変更なし。

**第1段階：0x00115F62の実体**
- ROM chunk `0x114000-0x117FFF` で、`0x00115F62` は命令 `4F22 STS.L PR,@-R15` から始まる関数入口と確認。
- 関数はR4を保存し、`0x0043E8AE` を読み、`AND #248` 後に保存したR4をORして書き戻し、`0x00116020` を呼ぶ。
- よって値変数として扱った前回解釈を訂正。mode byte `0x0042158D` とは別物。

**第2段階：0x0D3E48 table経路の再評価**
- `0x0D3E4A` は `0x00115F62` の先頭byteを読む。
- 静的ROM像の先頭byteは `0x4F`（79）。`CMP/HS #36` で `0x0D3F18` へ分岐するため、静的ROM像ではtable dispatchへ進まない。
- `0x0D3F18` はR12を `@R14`（コード入口アドレス）へ書く。ROM shadow／RAM overlayの有無とwrite反映は未確認。
- したがって、前回の「table entry 0～3がmode 0～3を設定し、mode 3 setterになり得る」という結論を撤回する。

**第3段階：mode byteの別の更新・退避経路**
- `0x0CFBF8～0x0CFB02`: `0x0042158D) と `0x0042158E) を0に初期化。
- `0x0CBE6C～0x0CBE70`: 条件成立時に `0x0042158D=0)。
- `0x0D0BA8～0x0D0C36`: 入力0～2をmode byteへ書き込む。3以上は拒否。
- `0x1083EC～0x108400`: 現在のmodeを `0x0042158E` に退避し、mode byteへ2を書く。
- `0x0C50DC～0x0C50E2)、`0x0CF600～0x0CF606)、`0x108514～0x10851A`: `0x0042158E` から `0x0042158D` へ復元。

**訂正後の結論**
確認済みのmode更新は0/2と退避値復元。mode 3の分岐コードは存在するが、実際にmode 3を書き込む確実なsetterは未確認。前回のmode 3設定説は根拠不十分として撤回した。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.33～35、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.44～46。

**次の調査:** `0x0042158E` の全write元と、mode byteへのstoreが確認できた周辺ルーチンの呼び出し元を追う。加えて `0x0D3F18` のコード領域writeが実機memory mapping上で意味を持つか、RAM overlay関連処理を調べる。


## 2026-12-07 追加依頼 — 64パート音量配列・参照範囲の全件照合

ユーザー指定項目について、固定基準commit `4032712f56184d795e8d739036dd6b4915d524ab` の `src/mu2000.h`／`src/mu2000.cpp`／`src/xg/native_driver.h` を全件検索し、配列宣言、参照・書き込み、初期化、25ms周期更新、release tail、平滑化、LCD描画範囲を [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.37 に記録した。

**静的ソース照合は完了。** `m_meter_lv` は64要素化できるが、関連するsmooth／Firmware meter配列、集計呼び出し、guard、merge／smoothing loopの同時変更が必要。LCD描画は16値を8列に固定配置しており、表示bank/page設計は未着手。ソースコードは変更していない。

**未完了:** play1～3-check.binのRAM base address・採取条件・内容の照合、実機16／32／64モードと表示indexの対応確認。今回取得したROM逆アセンブルテキストは実行時RAM値の証拠として扱わない。


### 2026-12-07 追加3段階照合 — ROM側Firmwareメーター64件ループ（§21.24.38）

**第1段階：関数入口**
- private-data ROM disassemblyの0x000D1F04を確認。R13=16、R12=0で初期化し、0x000D1F94からパートindex R12を使う処理を開始。
- 0x000C0BDAへR4=R12を渡す。

**第2段階：終端条件**
- 反復末尾0x000D2766でR12を加算し、0x000D276Cで64と比較。64未満の場合に0x000D1F94へ戻る。
- よって対象indexは0～63の64件。入口の推定ではなくループ終端まで確認済み。

**第3段階：配列と表示index分岐**
- 0x0043E240を値領域、0x0043E282を平均化・平滑化領域として、R12 indexでアクセス。
- 16件境界および32件境界で分岐し、indexから16を引く等の変換経路を持つ。物理LCDセルへの最終対応は未確定。
- **重要な訂正:** Firmware ROM側には64件処理がある。16要素制限はC++ Native側の配列・処理についての事実であり、Firmware側全体へ一般化しない。

証拠ファイルとblob SHAは [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.38 に記録。ソースコード変更なし。

**次の調査:** 0x0043E240／0x0043E282の全writer・readerをROM全体から再抽出し、64件値の生成元と各表示モードのindex変換を分離する。併せて、private-dataのsnapshot BINを扱える取得方法が見つかった場合に限り、実機RAMの動的値を照合する。


### 2026-12-07 追加3段階照合 — 0x0043E240／0x0043E282の参照元分類（§21.24.39）

**第1段階：0x0D ROM chunkの直接参照検索**
- 0x0D0000～0x0D3FFFのchunkを全文検索し、0x0043E240／0x0043E282のリテラル参照を抽出。
- 0x0D4000～0x0DFFFFの残り3 chunkでは同じ定数の直接参照は検出されなかった。ポインタ経由アクセス等を含むROM全域の完全検索とは区別する。

**第2段階：アクセス経路の分類**
- 0x0D1348：0x0043E282から66byteを3byte単位で初期化。
- 0x0D140C／0x0D1768：0x0043E240側へのindex付き値保存と、0x0043E282側の平均化更新。
- 0x0D2920／0x0D2BDA／0x0D3068／0x0D31E4：同じ2領域を使う別の更新・補助処理を確認。
- 0x0D1F04：0～63の64件ループは前回確認済み。

**第3段階：サイズ・意味の留保**
- 66byte初期化は64パート配列と一致しない。末尾2byteや3byte単位構造の意味は未確定。66回ループを66パートと読み替えない。
- 0x0043E240をpeak、0x0043E282をdisplay smoothingと断定するには、上位caller／引数／実機値の照合が必要。

詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.39、要点は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.14。ソースコード変更なし。

**次の調査:** 0x0D2920／0x0D2BDA／0x0D3068／0x0D31E4の呼び出し元を追い、各ルーチンが通常更新・表示モード別処理・画面初期化のどれに属するかを分類する。次にROM全体listingの直接定数参照を抽出できる取得経路を探し、0x0D以外のwriter／readerを確認する。



### 2026-12-07 追加3段階照合 — ROM側関数境界・callerの訂正（§21.24.40）

**第1段階：caller確認**
- 0x0D12C0／0x0D12D0から0x0D2920を呼び出す。
- 0x0D1300から0x0D2BC2、0x0D131Eから0x0D304E、0x0D1324から0x0D31CAを呼び出す。いずれもPC相対リテラルを経由した間接JSR。

**第2段階：関数境界の訂正**
- 0x0D2920は独立関数。
- 0x0D2BDA／0x0D3068／0x0D31E4は独立関数入口ではなく、それぞれ0x0D2BC2／0x0D304E／0x0D31CAの内部オフセット。前回の「別ルーチン」という表現を訂正する。

**第3段階：共有補助関数・役割の留保**
- 0x0D2920等は0x0043E240／0x0043E282を参照して値保存・平均化を行う。0x0D2A96／0x0D2B12は複数の呼び出し元から再利用される補助関数。
- caller内に複数の分岐経路があることは確認したが、通常更新／表示モード／初期化のどれかは未確定。機能名を推定で付けない。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.40。ソースコード変更なし。



### 2026-12-07 追加3段階照合 — 0x0D1080の上位条件・64パート処理への到達条件（§21.24.41）

**第1段階：上位ブロック**
- 0x0D1080から0x0D111A／0x0D113Aへ進む条件分岐を確認。0x00421561、0x0043DE3C、0x0043DE24を参照する。別経路では0x0D32FCへ間接JMPする。

**第2段階：0x0D113A内部の条件**
- 0x004215E6のword値や0x0043E23Bのbyteを使う複数分岐を確認。定数値を画面モード名等へ読み替える根拠は不足。

**第3段階：64件処理の到達経路**
- 0x0042158Dの値1／2の経路で、0x0D16A0または0x0D1F04を経て0x0D2920へ到達する。
- +17／+19 offset値と32の比較が0x0D2BC2／0x0D304Eの呼び分けに関与する。
- 状態byteの正式名称、0x0D1080の外部entry、0x0D32FCのメーターとの直接関係は未確定。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.41。ソースコード変更なし。


### 2026-12-08 追加3段階照合 — 状態byte writer・64パート前処理・32境界field（§21.24.42）

**第1段階：状態byteの更新元**
- `0x0042158E`から`0x0042158D`へのbyte copyを`0x0C50E0`～`0x0C50E2`で確認。
- `0x00421561`を0にするwriterを`0x0C50EC`で確認。複数readerも確認した。
- `0x004215E6`はword readerを確認したが、writerは未確認。ROM全域のwriter一覧ではない。

**第2段階：64パート前処理の比較**
- `0x0D16A0`は`0x0042158F`の値を64と比較し、32単位の区分を16単位offsetへ変換する処理を確認。
- `0x0D1F04`は局所16境界を持つが、R12=0～63の64件反復を行う。16と64の役割を区別する。

**第3段階：32境界fieldの読み書き**
- `0x0D12F2`／`0x0D130E`でR12+17／R12+19のbyteを32と比較。
- 非32経路ではR11／R12双方の同offsetへ値を書き戻す。+17経路は`0x0D2BC2`、+19経路は`0x0D304E`と`0x0D31CA`へ進む。
- R11／R12の構造体名やfieldの意味は未確定。推定でpart番号・ポート番号と命名しない。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.42、要点は[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.17。ソースコード変更なし。

**次の調査:** `0x0042158E`のwriterと`0x004215E6`のwriterを追い、R11／R12のベースpointer設定元を調べる。併せて`0x0D16A0`のcallerを追い、64未満／以上の分岐がどの上位条件で使われるか確認する。


### 2026-12-08 追加3段階照合 — 0x0042158E／0x004215E6とpointer設定元（§21.24.43）

**第1段階：0x0042158E／0x0042158D**
- `0x0C50DC`／`0x0CF600`のcopyを確認。
- `0x0CFAFE`／`0x0CFB02`で両byteを0にする初期化経路を確認。
- 通常時のsource byte writerは未確認。
- §21.24.42の`0x0C50EC`はR14 storeであり、値0とは断定できないため訂正を追記。

**第2段階：0x004215E6**
- 0x0C0000～0x0FFFFFの16 chunkでword readerを複数確認。直接storeは未検出。
- `0x0300`／`0x0400`との比較があるが、製品上のモード名は未確定。

**第3段階：pointerとcaller**
- R11=`0x0043DCE9`、R12=`0x0043DC99`の設定元を`0x0D125C`／`0x0D125E`で確認。+17／+19 fieldの基点が特定できた。
- `0x0D16A0`のcallerは`0x0D10DE`／`0x0D12BC`。状態値1経路で呼ばれ、値2経路は`0x0D1F04`へ進む。
- RAM構造・fieldの意味、値1／2の製品機能名は未確定。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.43、要点は[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.18。ソースコード変更なし。

**次の調査:** `0x0042158E`と`0x004215E6`の直接参照検索をROM全範囲へ拡張し、`0x0CFAF2`のcallerを探す。併せて`0x0043DCE9`／`0x0043DC99`のfield reader／writerを追う。


### 2026-12-08 追加3段階照合 — 0x0042158D／0x0042158E双方向copyとROM全域参照（§21.24.44）

**第1段階：0x0042158D／0x0042158E**
- 既知の`0x0042158E → 0x0042158D`に加え、`0x1083EC`→`0x1083F6`で逆向きの`0x0042158D → 0x0042158E`を確認。
- 2byteを一方向のsource／destinationとして固定しない。

**第2段階：0x004215E6／0x0CFAF2**
- ROM`0x000000～0x15FFFF`の88 chunkで参照を全域検索。`0x004215E6`は9箇所のリテラル参照。writerは未確定。
- `0x0CFAF2`は`0x0042158D`／`0x0042158E`を初期化するが、全域に明示的な直接caller参照なし。間接dispatchは未調査。

**第3段階：0x0043DCE9／0x0043DC99**
- リテラル参照はそれぞれ77箇所／102箇所。
- `0x106538`で`0x0043DC99`基点のbyte readとindex付きbyte readを確認。
- 構造体名・field意味・strideは未確定。

詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.44、要点は[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.19。ソースコード変更なし。

**次の調査:** `0x1083F6`を含むcaller／分岐表を追い、双方向copyが選択される条件を確認する。併せて`0x0CFAF2`への間接dispatch候補と、`0x004215E6`の間接writerを調べる。


## 2026-12-08 追加照合 — C++ Nativeメーター64要素化の参照監査

- ユーザー指定の調査範囲（64パート音量データ管理、`m_meter_lv`拡張可否、`m_fw_meter`／`m_fw_meter_at`の参照・書き込み、添字・ループ、初期化・更新・減衰）を固定ソースcommit `4032712f56184d795e8d739036dd6b4915d524ab` で再監査し、詳細を [01-display-and-meter-core.md §21.24.45](01-display-and-meter-core.md) に記録した。
- C++側の全参照行、負値guard、64件集計可否、4秒保持・25ms更新・半分ずつの平滑化、LCD16セル制限を記録。ROM listing `0x0D1F00`／`0x0D16F0`／`0x0D1280`も再照合した。
- **確認済み:** 数値配列を64件化することは可能。ただしNative集計destination、smooth、Firmware値・時刻、note-on書き込み条件、合成・平滑化を一体で変更する必要がある。LCD表示は別設計。
- **未解決:** 64件のLCDページ／バンク表示設計、Firmware RAM値領域の意味、RAM snapshotの採取条件と実行時差分。
- ソースコードは変更していない。feature branch・PR・mergeにも触れていない。


## 2026-12-08 追加再開確認 — 指定ROMブランチと64パート調査記録

- ユーザー指定のprivate-data URLは、branch `data/split-rom-dump-0x4000` を明示すると現在取得可能。対象ディレクトリは `ram-dumps/`、固定幅チャンクは `ram-dumps/chunks-0x4000/`。
- 今回取得したFirmware対象チャンクは `ram-dumps/chunks-0x4000/0x0D0000-0x0D3FFF.txt`、Git blob SHA-1: `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`。ROMコードの逆アセンブルであり、実行時RAM snapshotではない。
- このbranch上の `ram-dumps/README.md` は、チャンクが16KiBの半開区間であること、原本listingからの派生物であること、snapshot BINの採取条件が未記録であることを明記している。今後はユーザー指定branchを基準にし、過去ログにある「現行mainには指定パスがない」という記録を今回のbranchにも適用しない。
- C++ Native側の64パート化監査は既に [01-display-and-meter-core.md §21.24.45](01-display-and-meter-core.md) と [CURRENT-FINDINGS.md §1.20](CURRENT-FINDINGS.md) に記録済み。今回の再開時点でも、`m_meter_lv`／`m_meter_smooth`／`m_fw_meter`／`m_fw_meter_at` は16件、`m_fw_notes` とNative driverのpart domainは64件、LCD文字cache `m_meter_cell[16]` は値配列ではない、という区別を維持する。
- 64件のROM側反復は `0x000D1F04` の終端比較（index 64で終了）に基づく。これはFirmware側処理の確認であり、Native C++配列のサイズやLCDの物理表示範囲を証明するものではない。
- **現時点の判定:** Native側の数値配列64件化は実装上可能。ただし配列群・全writer/reader・添字guard・集計n・merge/smoothing・初期化を一体で変更する必要がある。LCD 16セルへの64値表示は別途bank/page仕様が必要。
- **未解決:** 実機snapshot BINのbase address・採取条件・対象RAM offset、実機の16/32/64表示モードとNative internal part indexの対応、Firmware RAM値領域の製品上の意味。これらは静的逆アセンブルから推定で埋めない。
- ソースコード・feature branchは変更していない。PR作成・mergeも行っていない。

## 2026-12-08 追加調査 — 既存RAM snapshotのbyte抽出

- private-dataの指定branch data/split-rom-dump-0x4000から4 snapshot（boot-check／play1-check／play2-check／play3-check）をbase64で取得し、RAM base 0x00400000、長さ0x40000 byteとして対象offsetを直接抽出した。
- 0x0042158Dは00/01/02/00、0x0042158Eと0x0042158Fは全て00。0x0043DE50..53は全てFF 00 00 00。0x0043E00C..+63は全て64、0x0043E240..+65と0x0043E282..+65は全て00だった。
- snapshotのblob SHA、採取条件の留保、範囲ごとの詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.46。
- READMEはsnapshotの正確な採取条件を記録していない。従ってこの結果は既存snapshotの静的比較であり、PART＋／PART－操作前後の動的差分ではない。0x0042158Fの番号体系は未確定のまま。
- **次の必須作業:** 実機でPART＋／PART－をそれぞれ1回操作し、直前・直後のRAMを同一条件で採取する。対象byteだけでなく、0x0043E240..0x0043E2C3の連続範囲とLCD行0／行1の表示パート番号を同時に記録する。可能なら短い連続サンプルも取得する。

## 2026-12-08 追加調査 — selector入力writerの命令列再確認

- private-dataの固定幅ROMチャンク4点を直接再抽出し、`0x0012CF98`から`0x000CA0D0`へ渡すR4／R5の生成を命令列で確認した。R4はrecord offset `0xDE`、R5はrecord offset `0xDD`と`0x00F6 + index`からのbyte参照で生成される。
- `0x000CA0D0`は`0x0043DE50=R4`、`0x0043DE51=R5`を書き、R4<=35の場合のみ`0x0043DE53 + R4=R5`を書き込む。
- 初期化候補`0x000CA0EA`～`0x000CA114`は`0x0043DE53`起点の3byte刻み領域を0初期化し、`DE50=FF`、`DE51=00`、`DE52=00`を設定する。
- `0x000FA104`はR14を`0x0043DE52`へstoreするが、R14の生成元と上位callerは未確定。
- 根拠と制限は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.47。各チャンクのblob SHAも同節に記録。
- **次:** `0x0012CF98`の上位callerとrecord indexの生成元を追う。並行して`0x000FA104`の関数入口・上位caller・R14生成を追跡する。実機PART＋／PART－差分なしにselectorの0始まり／1始まりは判定しない。
- **状態:** 静的writerの一部は具体化。操作との対応と番号体系は未解決。ソースコード変更なし。


## 2026-12-08 追加調査 — selector生成・clear経路を3段階追跡

1. **DE writer / init:** `0x000CA0DE`はBT/Sのdelay slotなのでDE51へのR5 storeは常時実行。DE53+indexのみR4<=35条件。初期化はDE53..DE76の36byte（12×3byte）。
2. **DE52 clear:** `0x000F9EC4`関数入口でR14=0を明示し、`0x000FA104`がDE52へ0をstoreすることを確認。前回の「R14任意値writer候補」解釈を修正し、この関数についてはclear経路とする。
3. **selector生成:** `0x000D3D42`でR14=DE50 pointer、`0x000D3D54`でR4=DE52 pointer。DE52は非0なら1減算。後段は`2158F=F0+16*DE52+DE50`、`2158D=DE50`。

詳細根拠は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.48。

- **次:** 0FA関数の上位callerとDE52全writerを追う。0D3D1C関数のcaller・呼び出し条件を追う。実機PART＋／PART－前後差分がない限り、1減算からLCD番号基準を確定しない。
- **状態:** selector式とclear経路は静的に具体化。実機操作対応・全writer網羅・番号体系は未解決。ソースコード変更なし。


## 2026-12-08 追加調査 — DE50/DE51 dispatchと利用先を3段階追跡

1. `0x0012CFB2`から`0x000CA0D0`へのtail-callを確認。直前のrecord byte計算がR4/R5を形成し、DE50/DE51/DE53 writerへ渡される。
2. `0x000D3F46..0x000D3F74`にDE51/DE50を読む別処理を確認。DE50をindexにtable `0x001D2B28`を参照し、`0x0043E2C9`へstoreする経路がある。
3. 今回走査した4 listing内でDE52 address参照を限定走査。既知のDE52 decrement/clearに加え、`0x000CA0A2`でDE52 pointer loadを確認。ただし全ROMの網羅ではない。

詳細根拠は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.49。

- **次:** `0x000D3D1C`、`0x000F9EC4`、`0x000CA0EA`の上位callerを継続追跡。DE52参照のROM全域検索可能なlisting範囲を拡張する。record indexとPART操作の意味は実機前後RAM差分で照合する。
- **状態:** record→DE writerの接続とDE50/51の別用途を静的確認。selector番号体系、DE52全writer、上位callerは未解決。ソースコード変更なし。


## 2026-12-08 実機PART＋操作ラベル記録とsnapshot同一性確認

**ユーザー実機での表示観測（ユーザー報告。ROM/RAMからの独立検証は未実施）**
- 起動直後：Aポート01パート
- PART＋ 16回：Bポート01パート
- PART＋ 32回：Cポート01パート
- PART＋ 48回：Dポート01パート
- PART＋ 64回：A/D1
- PART＋ 65回：A/D2
- PART＋ 66回：元のAパートに戻る（先行するユーザー報告。今回のsnapshotは未提出）

**受領snapshotの確認**
- private-data branch: `data/split-rom-dump-0x4000`
- `ram-dumps/baseline-before-part-00.bin`
- `ram-dumps/after-part-plus-16.bin`
- `ram-dumps/after-part-plus-32.bin`
- `ram-dumps/after-part-plus-48.bin`
- `ram-dumps/after-part-plus-64.bin`
- `ram-dumps/after-part-plus-65.bin`
- 6ファイルすべてサイズ262,144 bytes。Git blob SHAはいずれも `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a`。従って、アップロードされた内容は6ファイル間でbyte-for-byte同一。
- このため、今回のファイル群からPART＋操作に伴うRAM差分は得られない。表示ラベルの観測とRAM snapshotの内容は別々の証拠として扱う。
- 原因（コピー手順、NVRAM保存タイミング、アップロード元の選択等）は未確定。現時点で特定の原因に断定しない。

**次の作業**
1. まずPART＋16回後の状態だけを再採取し、正常終了によるNVRAM保存後にコピーしたファイルを確認する。
2. baselineと異なるblob SHAになることを確認してから32／48／64／65／66回の採取へ進む。
3. 66回後のsnapshotも取得し、Aポート01への復帰をRAM側で照合する。
4. 各snapshotについてファイルサイズ・blob SHA・対象offset・全差分範囲を記録する。
5. 実機操作ラベルの観測からpart bankの製品上の意味は記録するが、内部selectorの番号体系はRAM差分とROM命令列の照合が済むまで確定しない。

ソースコード変更なし。feature branch、PR、mergeへの操作なし。


## 2026-12-08 再アップロードsnapshotのRAM差分解析（前回の同一ファイル判定を訂正）

前回取得時点では6ファイルのblob SHAが同一だったが、ユーザーの再アップロード後に再取得するとSHAが分かれた。**以下を最新の正しい検証結果とし、直前の「6ファイル同一」記録は再アップロード前の旧状態として扱う。**

### ファイル同一性・サイズ
全6ファイルは262,144 bytes。
| 状態 | Git blob SHA |
|---|---|
| 00 | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` |
| 16 | `c73b91d17c9164749698651400c56e6627e077e3` |
| 32 | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` |
| 48 | `abdf387ccecfdcc7ef0770199a6de3c352dded14` |
| 64 | `7e1b92704a1e14ca355841ada414acff77ea2dd4` |
| 65 | `6c003a36709c9570a95633a4099fdeb10aa9ea63` |

### 差分量（各状態と直前状態）
- 00→16: 230 bytes changed
- 16→32: 186 bytes changed
- 32→48: 177 bytes changed
- 48→64: 386 bytes changed
- 64→65: 234 bytes changed
- baseline(00)に対する累積差分: 16=230、32=184、48=204、64=475、65=535 bytes

### 重要offset（RAM file offset + 0x00400000 = 実RAM address）
`0x0042158F`:
| 操作回数 | 値 |
|---:|---:|
| 00 | `00` |
| 16 | `10` |
| 32 | `20` |
| 48 | `30` |
| 64 | `40` |
| 65 | `41` |

同じ範囲の `0x0042158D` と `0x0042158E` は全6状態で `00`。
既知の候補 `0x0043DE50..0x0043DE53` は全状態で `FF 00 00 00`。 `0x0043DE5C=00`、`0x0043E00C`先頭byte=`6E`、`0x0043E240=00`、`0x0043E282=00`、`0x0043E2C9=FF`も全状態で不変。

**暫定解釈:** `0x0042158F` は今回の実機操作に追随し、16回ごとに`0x10`増加、64回で`0x40`、65回で`0x41`となる。PART選択進行状態の有力候補として優先調査する。ただし、このbyteのbit fieldの意味、bank番号・PART番号との分解、A/D表示の符号化は未確定。単一byteの相関だけで意味を断定しない。

### 次の作業
1. ROM全listingから `0x0042158F` の全read/write参照を検索し、writerとreaderを特定する。
2. 既知のselector生成関数 `0x000D3D1C` と、今回の実測値 `00/10/20/30/40/41` の関係を命令レベルで再照合する。従来式をそのまま当てはめない。
3. 66回後snapshotを採取し、表示がAポート01に戻る際の値を確認する。
4. 64→65で変わるbyteと16/32/48段階で変わるbyteを区分し、表示状態・selector・その他RAM更新を分離する。

ソースコード変更なし。調査文書のみ更新。


## 1.25 0x0042158F writer命令列を分割ROM listingで再確認（2026-12-08）

- private-data branch `data/split-rom-dump-0x4000` の `ram-dumps/0x0D3C00-0x500.txt`（および重複範囲の `0x0D3E80-0x120.txt`）を取得し、`0x000D3D1C`関数内のselector生成処理を命令単位で再確認した。
- **確認済み:** `0x000D3D42`でR14に`0x0043DE50`のpointer、`0x000D3D54`でR4に`0x0043DE52`のpointerを設定する。
- **確認済み:** dispatch内の`0x000D3EC0`以降でR1へDE52 byteを読み込み、`SHLL2`を2回実行して16倍し、DE50 byteを加え、定数`0x00F0`を加算する。
- **確認済み:** `0x000D3ED0`で書き込み先`0x0042158F`を取得し、delay slotの`0x000D3ED4 MOV.B R1,@R2`で計算値をbyte storeする。続く`0x000D3ED8`／`0x000D3EDA`はDE50 byteを`0x0042158D`へstoreする。
- よってこのdispatch armでの式は `byte[0x0042158F] = 0xF0 + 16 * byte[0x0043DE52] + byte[0x0043DE50]`。既存§1.22の式を命令列の具体的なload／shift／add／store位置で再確認した。
- **重要な留保:** この命令列はselector生成関数内の特定dispatch armであり、PART＋操作ごとに必ず実行されるとは未確認。6 snapshotではDE50／DE52が不変のため、今回の実測値`00/10/20/30/40/41`をこの関数の入力値から直接説明できたわけではない。
- **未解決:** `0x000D3D1C`の上位callerとdispatch選択条件、PART＋／PART－からこのarmへの到達有無、他の`0x0042158F` writer／reader、66回後のsnapshot。
- 次は`0x000D3D1C`の上位caller／dispatch tableと`0x0042158F`の他の参照を調べ、PART操作経路との接続を確認する。
- ソースコード変更なし。


## 1.26 0x0042158Fのreset writerと境界readerを追加確認（2026-12-08）

- private-data branch `data/split-rom-dump-0x4000` の `ram-dumps/0x0CFC40-0x180.txt`、`0x0C4100-0x600.txt`、`0x0CF600-0x200.txt`を照合。
- **確認済みwriter:** `0x000CFD42`でR14=0、`0x000CFD44`で`0x0042158F`のpointerを取得。`0x000CFD48 JSR @R2`のdelay slotである`0x000CFD4A MOV.B R14,@R3`が`0x0042158F=0`を書き込む。これは初期化／reset経路のwriter。
- **確認済みreader:** `0x000C4202`で`0x0042158F`を読み、`0x000C4208`で65と比較。`0x000C4244`で同byteを読み64と比較。`0x000C435A`で同byteを読み66と比較。
- **別reader:** `0x000CF600`で`0x0042158E`を読み、R11が指す作業領域へコピーする。`0x0042158E`は`0x0042158F`とは別byteであり、同じselector fieldと決めつけない。
- **解釈上の留保:** 64／65／66比較はselectorの境界条件を使う処理であることを示すが、各分岐がLCDラベル切替やPART＋wrap処理そのものかは未確定。reset writerの上位callerと実行条件も未確認。
- **訂正:** 先行する会話中の説明でreset writerのアドレスを`0x000CFC3E`と記載したが、listing上の正しい命令位置は`0x000CFD3E`（関数内のreset block開始）およびstore命令`0x000CFD4A`。
- 次は`0x000C4200`～`0x000C446E`のcaller・分岐先を追い、64／65／66比較の役割を分類する。また`0x000CFD3E` reset blockの上位callerを確認する。
- ソースコード変更なし。


## 1.27 0x0042158Fの有効範囲チェックとfallbackを確認（2026-12-08）

- private-data branch `data/split-rom-dump-0x4000` の `ram-dumps/0x0CF500-0x100.txt`、`0x0CF600-0x200.txt`、`0x0CF700-0x200.txt`を連続して確認。
- **確認済み:** `0x000CF5F4`でR10に`0x0042158F`、R11に`0x0042158D`のpointerを保持する。
- **確認済み:** `0x000CF7F2`でR5=66、R4=`0x00421590`。値を`0x000CF7F6`で読み、`0x000CF7FA CMP/GE #66`、条件成立時の`0x000CF7FE MOV.B R14,@R4`（R14=0）で`0x00421590`を0にする。
- **確認済み:** 続く`0x000CF800`で`0x0042158F`を読み、`0x000CF804 CMP/GE #66`。条件成立時は`0x000CF808`で`0x00421590`を読み、`0x000CF80A`で`0x0042158F`へコピーする。
- このroutineでは、8Fが66以上なら90をfallbackとして採用し、90も66以上なら先に0へ正規化する。従って処理後の8Fは0～65に制限される。
- **6 snapshot再照合:** `0x00421590`は6状態すべてで`00`。8Fは`00,10,20,30,40,41`（hex）＝10進`0,16,32,48,64,65`。従って、今回の全snapshotではfallback値は0であり、観測された8Fの値はすべてvalidation上の有効範囲内。
- **解釈:** 8Fの有効値域が0～65であることは強く裏付けられた。64／65は有効値域の末尾2値、66は範囲外境界。UIのPART＋66回目でAポート01へ戻る表示観測との整合性はあるが、wrap処理の実装自体は未確認。
- **留保:** routineの起動時／NVRAM load時などの正確な呼出し契機は未特定。8Fの数値がpart indexそのものか、UI selector codeかも未確定。
- 次は`0x000CF5D8` routineの呼出し元と、`0x000CFD3E` reset blockの呼出し元を追う。66回目後のsnapshotが得られれば8Fと90を確認する。
- ソースコード変更なし。


## 1.28 0x0042158Fは初期化時に0x0042159Fからコピーされる（2026-12-08）

- `0x000CF5D8` routineの冒頭を再読。R10には`0x0042158F`、R11には`0x0042158D`のpointerが保持される。
- **確認済み:** `0x000CF600`～`0x000CF606`で`0x0042158E`を読み、`0x0042158D`へコピーする。
- **確認済み:** `0x000CF608`で`0x0042159F`のpointerを取得、`0x000CF60A`でそのbyteを読み、`0x000CF60C MOV.B R0,@R10`で`0x0042158F`へコピーする。従ってこのnormalization routineの初期段階で、8Fは9Fから初期値を受け取る。
- **6 snapshot再検査:** `0x0042159F`は00/16/32/48/64/65回操作後の全snapshotで`00`。対して8Fは`00/10/20/30/40/41`。この採取状態ではPART操作による8Fの変化は9Fに反映されていない。
- **解釈:** 9Fは少なくともこのroutineで8Fへコピーされる初期値／fallback元の候補。8Fは初期化後にruntime操作で変化する状態byteと考えるのが自然。ただし9Fの正式な意味や、いつ書き込まれるかは未確定。
- **留保:** 9Fの全writerは未特定。PART操作が8Fを直接更新する命令位置も未特定。NVRAM保存時の9Fとの関係も未確定。
- 次は`0x0042159F`へのwrite参照と、PART＋／PART－で8Fを書き換える命令を絞り込む。
- ソースコード変更なし。


## 1.29 0x0C4000–0x0C7FFF chunkの追加参照調査（2026-12-08）

private-data branchの`ram-dumps/chunks-0x4000/0x0C4000-0x0C7FFF.txt`を確認。

- **確認済み:** `0x000C50DC`で`0x0042158E`を読み、`0x000C50E2`で`0x0042158D`へcopy。
- **確認済み:** `0x000C50E4`で`0x0042159F`を読み、`0x000C50EA MOV.B R0,@R2`で`0x0042158F`へstore。このchunk内で確認できた8Fへの追加store経路であり、`0x000CF5D8`とは別のroutineにも同じ9F→8F copyが存在する。
- `0x000C50A8`～`0x000C5104`の前後では`0x00421561`や`0x0043DE24`なども参照／更新される。callerとこの処理の発生条件を追う必要がある。
- **reader:** `0x000C6D80`で8Fのpointerを取得し、`0x000C6D9A`でbyte read。`0x000C7A34`でも8Fをreadし、`0x000C7A38`以降で上位wordへ組み込む。少なくともこれらの処理は8Fを入力値として使用する。
- **未確認:** このchunkで確認できた範囲では、PART＋／PART－の値を計算して8Fへ直接storeするwriterはまだ特定できていない。9F→8Fは初期化／再同期経路の可能性が高いが、callerと実行契機は未確定。
- 次は`0x000C50xx`のcaller、`0x000C4200`の境界判定分岐先、8Fのruntime writer候補を絞る。
- ソースコード変更なし。


## 1.30 0x0C8000–0x0D3FFFの追加writer／reader調査（2026-12-08）

private-data branchの`0x0C8000-0x0CBFFF`、`0x0CC000-0x0CFFFF`、`0x0D0000-0x0D3FFF` chunkを調査。

- **確認済み:** `0x000CFBAE`は`0x0042158F`へR0を書き込む。ただし同blockの`0x000CFAF6`でR14=0、`0x000CFAFA`でR0=0となり、先行して`0x0042158D`、`0x0042158E`、`0x0042159F`を0にしている。従ってこれは広範囲なselector state clear処理の一部と判断できる。
- **確認済み:** `0x000CFDC8`は`0x0042158F`へR2=0をstore（JSR delay slot）。`0x000CFD42`～`0x000CFD4A`のreset pathとは別のzeroing entryが存在する。
- **確認済み:** `0x000D0C24`で8Fを読み、66と比較。値が66なら`0x000D0C30`で`0x00421590`を読み、`0x000D0C32 MOV.B R2,@R4`で8Fへcopyする。これは既知の`0x000CF800`～`0x000CF80A`のfallbackと同様に、8F==66時に90を使う処理。
- **確認済み:** `0x000D0C40` routineは引数R4をR14へ保持し、`0x000D0C50`でunsigned byte化、65より大きいかを比較。65以下の場合の分岐では`0x000D0C88`で8F pointerを取得し、`0x000D0C8A MOV.B R14,@R2`でR14を書き込む。R14が入力引数なので、呼出し元が渡す値次第で8Fを書き換えるwriter候補。ただしcallerと用途は未確認。
- **reader:** `0x000CA240`～`0x000CA242`、`0x000CA590`～`0x000CA592`、`0x000CAE94`以降、`0x000CB184`以降などで8Fを読む。
- `0x000D136C`は8F pointerを取得し、`0x000D138E`でbyte read。続く処理は8Fの値を64と比較し、selector関連データの処理に使用する。
- **未解決:** `0x000D0C40`のcallerと引数の由来、PART＋／PART－のdispatchとの関係。今回の追加writer候補が実際にPART操作で呼ばれるかは未確認。
- 次は`0x000D0C40` callerと、`0x000D3D1C` selector生成処理のcallerを照合する。
- ソースコード変更なし。


## 1.31 0x000D0C40の呼出し元・引数フィールドとRAM snapshot照合（2026-12-08）

### 1段階目：呼出し元を特定

private-data branchの`ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`で次を確認。

- `0x0012CFBA`で`0x000D0C40`のliteral pointerをR3へloadし、`0x0012CFBC JMP @R3`でtail call。
- delay slot `0x0012CFBE MOV.B @(R0,R4),R4`は、直前にR0へ設定された`0x00F6`を使う。従って`0x000D0C40`のR4入力値は呼出し元record base + `0xF6`から読み出したbyte。
- このrecordの意味・base pointerの供給元は未特定。

### 2段階目：writerのstate gateを解析

`0x000D0C40` routine（`0x0D0000-0x0D3FFF.txt`）は、R4入力をR14に保持し、`0x000CF044`の戻り値が1であること、およびunsigned inputが65以下であることを要求する。

- `0x0043E23A`の値が0なら、R5=2を`0x0043E095`へ書くdelay-slot pathを通り、8FへR14をstoreする。
- state値1の場合は`0x0043DFF8`と`0x0043E0ED`を0にしてから同じstore pathへ進む。
- state値55の場合は、さらにR14が64未満でなければ8Fへstoreしない。
- 上記以外のstateでは65以下の入力値を8Fへstoreする。
- `0x0043E23A`が0の分岐では、入力値0～65を受け入れる。

### 3段階目：既存RAM snapshotと照合

private-data branchから6つの262,144-byte snapshotをbase64取得し、次のbyteを実測。

| 操作状態 | `0x0043E23A` | `0x0043E095` | `0x0043DFF8` | `0x0043E0ED` | `0x0042158F` |
|---|---:|---:|---:|---:|---:|
| 起動直後 | 00 | 02 | 00 | 00 | 00 |
| PART＋16 | 00 | 02 | 00 | 00 | 10 |
| PART＋32 | 00 | 02 | 00 | 00 | 20 |
| PART＋48 | 00 | 02 | 00 | 00 | 30 |
| PART＋64 | 00 | 02 | 00 | 00 | 40 |
| PART＋65 | 00 | 02 | 00 | 00 | 41 |

- **強い整合:** 全snapshotでstate byte 43E23A=00、補助byte 43E095=02。これはD0C40のstate==0 branchが示す状態と一致する。
- 8Fの値はすべて0～65で、同routineのrange checkを通過可能。実機表示観測の64=A/D1、65=A/D2とも一致。
- このコード経路がPART＋後のselector更新を担う有力候補となった。
- **留保:** snapshotは事後RAM状態であり、実行traceではない。12CFBAのhandlerが各PART操作で実際に実行されたこと、F6 record fieldが毎回観測値と同値であることは未確認。従ってwriterの因果関係は強く示唆されるが、実行確認済みとはしない。
- `0x000D3D1C` selector generation armとはまだ静的なcall linkを確認できていない。別経路／indirect dispatchの可能性を残す。
- 次は`0x0012CF9A` dispatch routineのrecord base供給元と、F6 field writerを追う。`0x000D0C40`のcaller chainもさらに上流へ進む。
- ソースコード変更なし。
## 2026-12-08 追加進捗 Round 1 — RAM資料の収録範囲監査

- `data/split-rom-dump-0x4000` のrecursive Git treeで `ram-dumps/` 以下の全pathを確認した。
- RAM binaryは11点。構成は `baseline-before-part-00/01.bin`、`after-part-plus-16/32/48/64/65.bin`、既存の `boot-check.bin`、`play1-check.bin`、`play2-check.bin`、`play3-check.bin`。
- tree内にPART－を示すsnapshot名（`part-minus`等）は見つからなかった。従ってPART－の値変化は現在の保管データから直接検証できない。
- PART＋系列は5点の事後状態snapshotだが、各snapshotが単発操作直後の厳密な前後ペアか、LCD表示を撮影した同時刻かはファイル名・README・treeだけでは確定できない。
- `baseline-before-part-00.bin` と `baseline-before-part-01.bin` は対象selector byteは同じだがRAM全体で1,709 byte異なる。別スナップショットとして扱い、完全同条件のbaselineとは断定しない。
- RAM READMEはsnapshot採取条件を記録していない。今回のツリー監査ではPART－データの不在とファイル構成を確認したが、実機操作の再現・追加captureは行っていない。

次の段階は、`0x0012CFB8` のdispatch上位到達元と `0x000CF044` の戻り値条件を命令列から追う。

## 2026-12-08 追加進捗 Round 2 — CF044 gateのreader元を特定

- `0x000CF044` は `0x00143B82` を呼ぶ。`0x00143B82` はRTS delay slotの `MOV.B @R2,R0` で `0x0043DAC0` のbyteを戻り値にする。
- `0x000CF044` は `DAC0=0`または3以上なら1、1なら2、2なら3を返す。従って `0x000D0C40` の戻り値1条件は、DAC0が1/2以外である条件に相当する。
- baseline 2点とPART＋5点の全7 snapshotで `0x0043DAC0=00`。静的条件とsnapshot値は整合するが、実行traceではない。
- `0x0043DAC0` のwriterと製品上の状態名、dispatch entry `0x0012CFB8` への上位callerは未確定。今回、全90 ROM chunkの参照走査は未完了であり、未検出を全域不存在とは扱わない。

## 2026-12-08 追加進捗 Round 3 — Firmware work/smoothing領域の再確認

- `0x000D1F04`系は`0x0043E240`をbaseにindex 0..63を64件処理する。`0x000C0C18`戻り値等を同領域へindex付きでstoreする。
- `0x0043E282`は同じindexの既存byteとE240側の値を加算し、1bit右shiftして保存する平均化先。別経路`0x0D1570..0x0D1588`にも同じ演算がある。
- `0x000D1348`はR6を3ずつ増やし1反復3byteを0にするloopで、E282..E2C3の66byteを初期化する。64件走査と66byte領域長は区別する。
- `0x0043E00C`は複数ルーチンでindex付きbyte lookupされ、E240 work値などと比較する更新判定に使われる。出力メーター値bufferとは確認できず、table値の意味・writerは未確定。
- 既存boot/play4点とPART＋7点の計11 snapshotでE240/E282の各66byteは全てzero。これは採取時点の値だけを示し、演奏中の更新有無は連続captureが必要。

## 2026-12-08 追加進捗 Round 1 — DAC0 shared stateを切り分け

- 88 ROM chunksの直接参照検索で`0x0043DAC0` literalの読み書きは`0x140000-0x143FFF`内の`0x143AA4/AD8/AFC/B7C/B82`に集中。`0x143B7C`はsetter、`0x143B82`はgetter。
- `0x000BDD74`は`0x000BC3EC`戻り値でDAC0をsetし、getterで読み直して0/1/2でhandlerを分岐する。複数の0B/0C control routineと`0x0012CD3C`群もgetter/setterを参照。
- DAC0は複数Firmware制御経路で共有されるstate/status byteとして扱う。`0x0042158F` selectorそのものと混同しない。製品上のstate名は未確定。

## 2026-12-08 追加進捗 Round 2 — E240 meter work値の生成を追跡

- `0x000C0C18`は3候補slotを走査し、active flagがありpart assignmentが入力R4と一致する候補の`word[slot+12]`最大値をR14へ保持する。
- `0x001294E8`はpart mappingと`0x00428D64 + map*0x134`の構造値、`word[0x004226BE]`との差から0..128を得て、候補最大値へ掛け8bit右shiftしてbyteを返す。part mapが64以上なら0。
- `0x0D1FEE/0D2006`からR4=indexでhelperを呼び、戻り値をE240+indexへstore。従ってE240はpart別scaled meter work value。
- E282はE240同一index値との平均化先。物理単位／LCD目盛りへの変換は未確定。11 snapshotで全zeroなのは採取時点の静的状態のみ。

## 2026-12-08 追加進捗 Round 3 — E00C tableのpopulate/clearを特定

- `0x000CDD14`はR4=E00C、R5=`0x0008000B`で`0x0012558C`をcall。command decodeで`0x001258D0`へbranch。
- `0x001258D0`は64 indexについて`0x001F528C[index]`を読み、mapped index<64なら`0x00428D6F + mapped_index*0x134`のbyteをE00C+indexへcopy、mapped index>=64なら0をstore。E00C+64/+65には別の補助2byteをstore。
- `0x00125D96`はE00C起点66byteのclear handler。
- E00Cはmeter outputではなく、per-index lookup/config byteと2補助byteを持ち、0D15/17/1F系meter updateの閾値・更新判定へ使われる。製品上のフィールド名は未確定。

## 2026-12-08 追調 Round 1 — BC3EC／DAC0接続を命令単位で訂正

- `0x000BC3EC`は入力R4=`0x10`のみ`0x7F`へ置換し、その他は入力値を返す。
- `0x000BDD76` callerのdelay slotでR0をR4へcopyするが、R0は`0x0041C1B5`へstoreされる。続くDAC0 setter callのdelay slotでR4=0が設定されるため、DAC0はclearされる。BC3EC returnはDAC0に設定されない。§21.24.53の記述を訂正。

## 2026-12-08 追調 Round 2 — DAC0 clear/set callerとflag

- `0x0012CD3C`／`0x0012CD42`はR4=0でDAC0 clear、`0x0012CD48`はR4=1でDAC0 set。
- clear caller `0x00120B0A/0x00120BB2/0x00120BDA`、set caller `0x0011EF1C/0x0011EF50`を確認。各経路は`0x004226D5`およびrecord+0xF6条件でgateされる。
- 7 RAM snapshots全て`0x004226D5=1`、DAC0=0であり、flag==0を必要とするclear/set callerは保存時点でskip条件に該当。

## 2026-12-08 追調 Round 3 — structure RAM差分

- 64×84-byte `0x00421F7C` range: baseline-before-part-01は6 byte差、PART＋各snapshotは1 byte差のみ。全PART＋で変化する唯一のbyteは`0x00422357`（baseline00=`0x30`、+16=`0x00`、+32=`0xD0`、+48=`0xA0`、+64=`0x70`、+65=`0x40`）。writerと意味は未確定。
- 64×0x134-byte `0x00428D64` range: 5 PART＋ snapshotsはbaseline00と完全一致。baseline01のみ59 byte差。offset ECはmapping byte、EDは0..63 record index。offset12Eはscaling pathで使用されるbyte。
- `0x00130D54..88`は64 recordsのEDにindexを、ECに`0x001F524C+index`由来のbyteをstore。`0x00130D3E..52`は`0x004226C6`からlookup `0x001E6798`を引いて`0x004226BE`を生成する。
- `0x001258D0` trailing pairは`0x00421F7C+0x0B`と`+0x54+0x0B`をE00C+64/65へcopy（offset0x0B）。


## 2026-12-08 追加進捗 Round 4 — selector writerのgate／state条件

- private-data ROM listing `0x0D0000-0x0D3FFF.txt`（SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`）で`0x000D0C40`入口と`0x000D0C8A` storeを命令単位で再確認。
- `0x000D0C40`は`0x000CF044`戻り値が1であること、R14 byteが65以下であることを要求。さらに`0x0043E23A`を読み、state=0／1／55で補助処理・範囲条件が分岐する。state=55はR14<64の場合のみselector store。
- 共通store命令は`0x000D0C8A MOV.B R14,@R2`、R2は`0x0042158F`。PART＋snapshotの10/20/30/40/41は値域上このwriterと矛盾しないが、実行traceではない。
- mode byte `0x0042158D` writerとは別経路。PART＋／PART－のcaller chain、LCD番号との対応、state byteの製品上の意味は未確定。
- 詳細は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.62。ROM／Native sourceとprivate-data dump本体は未変更。


## 2026-12-08 追加進捗 Round 5 — dispatch引数式を再確認・旧記述を訂正

- listing `0x12C000-0x12FFFF`（SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）で`0x0012CFB8`を再確認。delay slot `MOV.B @(R0,R4),R4`、R0=`0xF6`のため、入口R4は`byte[base+0xF6]`。
- 旧§21.23.2の`[R4+0xF6+R4]`は誤記として訂正。§21.24.62内の参照節番号も§21.23.2に修正し、詳細な訂正記録を§21.24.63へ追加。
- `0x0012CFB8`の上位callerやdispatch stub群の登録元は未特定。隣接する`0x0012CF26..96`の64件走査routineはRTSで終了し、stub群との接続を示す根拠は未確認。
- 次はstub群のdescriptor/table登録・選択元を追う。PART＋／PART－との接続は依然未確認。


## 2026-12-08 追加進捗 Round 6 — stub群の再分類とfield offset

- `0x0012CF98`は`0x0012CF96 RTS`のdelay slotであり、独立stubではない。旧記述の「CF98 arm」を訂正。
- `0x0012CF9A` helperはrecord base R4の`+0xDE`／`+0xDD`を読み、`byte[base+0xF6+byte[base+0xDE]]`をR5に設定して`0x000CA0D0`へtail-jumpする。
- `0x0012CFB8`は`byte[base+0xF6]`を`0x000D0C40`へ、`0x0012CFC0`は`byte[base+0xF7]`を`0x000D0BA4`へ渡す。F6/F7が別writerへ接続することは静的に確認。
- ROM listing 88 chunkのstub address文字列literal参照は別chunkで未検出。pointer word-pair／relative-offset table／RAM動的登録の可能性は未解決。
- **次:** ROM全域のbig-endian word pair・relative table候補、共通dispatcherと初期化時table生成を調査。record base/indexとPART＋／PART－の関係は実行時traceが必要になる可能性がある。
- 詳細は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.64。


## 2026-12-08 追加進捗 Round 7 — tail target chainを追加確認

- `0x0012CF98`は独立entryではなく`0x0012CF96 RTS`のdelay slot。独立helper開始は`0x0012CF9A`。
- `0x0012CFC8 → 0x0012B6F8 → 0x0005337E`、`0x0012CFCE → 0x0012B704 → 0x00053208`のtail-jump chainをlistingで確認。
- CFB8は`byte[base+0xF6]`を`0x000D0C40`へ、CFC0は`byte[base+0xF7]`を`0x000D0BA4`へ渡す。
- これらの命令列だけでは共通selector、descriptor/table、選択条件、record base/index、上位callerは確定しない。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 8 — 近接64-record loopを分離

- `0x0012CF26..0x0012CF96`は`0x00428D64` base、stride `0x134`、64 records（index 0..63）を2件ずつ処理する別routine。loop counter R13は2ずつ進む。
- このloopの間接JSR先は`0x00132150`と`0x00134644`。`0x0012CF96 RTS`で終了し、CF9A以降のstub群にはfall-throughしない。
- よって`0x00428D64`は有力な別record table候補だが、dispatch stub群のbaseとは未同定。関連づけない。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 9 — candidate record F6/F7 RAM照合

- `0x00428D64 + index*0x134` の64 recordsについて、RAM snapshot 7点を比較。全件の`+0xF6`／`+0xF7`は全snapshotで`0x00`。
- よってこの64-record tableをCFB8/CFC0のselector byte sourceとする根拠は弱い。CF26 loopのrecord tableであることとstub群のrecord baseであることを分離する。
- 詳細・snapshot SHA：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 10 — RAM absolute pointer search

- 7 RAM snapshotsで対象stub 5 entryとCFC8/CFCEの中継点2件を、32-bit BE／word-swap／LE形式で走査。一致なし。
- 既存の0x001F系dump extractsも検索したが、対象stub addressの連続word pairは未検出。`0x001F41C0`の既知12 callback tableは`0x0012D5C0`系を指す別descriptor。
- dynamic registrationやrelative/tagged descriptorは未調査。詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 11 — `base+0xBC` descriptor cursor候補

- `0x00121A6C`は`long[base+0xBC]`をdescriptor pointerとして読み、`long[descriptor+4]`をcallback addressとして`JSR @R3`。delay slotでR4=record baseを渡す。
- `0x00121E48`はdescriptor+4のcallbackとdescriptor+8のindexを読み、`long[base+index*4]`へcallback pointerを登録する。`0x00122038`／`0x00122130`はbase+BC cursorを16 byte進める。
- 7 RAM snapshotsの`0x00422028+0xBC`は全て`0x001E1E84`。同baseの+F6/+F7/+DD/+DEは現snapshotでは0。
- したがって`0x00422028`／`0x001E1E84`はstub descriptor chainの有力候補。ただし同baseが121A6C callerのR4であること、descriptor+4が対象stubであることは未確認。
- 現private-data treeに`0x001E1E84`のdumpなし。次に必要なdumpは`0x001E1E80-0x001E1F80`。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 12 — descriptorのrecord layoutと継続条件

- 16-byte descriptorは少なくとも`+0x00`前処理callback、`+0x04` callback、`+0x08`登録slot index、`+0x09` flags、`+0x0C`継続／終了flagを持つ。
- `0x001221C8`はdescriptor+9 bit0=1の間、descriptor cursorを16 byte進めて走査。bit0=0で終了しcountをbase+0xD2へ保存。
- `0x001220E8`はdescriptor+0をcall、`0x00121E48`で+4 callbackをbase+index*4へ登録。descriptor+12 bit7=1で終了、それ以外はcursor+16。
- `0x00121D74`はdescriptor+9上位nibbleとbase+0xD2／A8／E4-E7を使うpre-dispatch gate。
- generic dispatch機構は確認できたが、descriptor table `0x001E1E84`の中身が未取得でstubごとの順番・index・flagは未確定。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 13 — descriptor二段callbackモデル

- `0x001220E8`はdescriptor+0をcallし、`0x00121E48`でdescriptor+4 callbackをdescriptor+8 indexのslotへ登録。descriptor+12 bit7=1で終了、0ならcursor+16。
- `0x00121A6C`はdescriptor+4を`JSR @R3`し、R4=baseを渡す。`0x00121ED0`→`0x00121D74`→`0x00121A6C`のpre-dispatch chainも確認。
- RAM snapshotの候補work base `0x00422028`では`long[base+BC]=0x001E1E84`が7点で一致。最有力候補はbase=00422028、descriptor cursor=001E1E84、stride=0x10。
- ただしR4=00422028のcaller chainとdescriptor+4実値は未確認。descriptor dataのdumpが必要。
- program ROMは0x000000-0x3FFFFFだが、現在のsplit listingは0x15FFFFまで。必要extract：`0x001E1E80-0x001E1F80`。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 14 — B8 object dispatcherとF6/F7下流

- `0x001222FE`は`long[base+0xB8]` objectの`+4` callbackを呼ぶ。`0x001223E0`経由でD7==2、`0x0012233A` return==1、callback non-nullの条件がある。
- `0x00124F48`は同じB8 objectの`+8` callbackを最大4回呼ぶ。
- RAM snapshot 7点でbase候補`0x00422028`の+B8=`0x001E485C`、+BC=`0x001E1E84`、D7=2が一致。B8 objectとBC descriptor cursorは別系統として扱う。
- `CFB8 → D0C40 → 0x0042158F`は0..65のselector-state入力、`CFC0 → D0BA4 → 0x0042158D`は0..2の16/32/64 display mode入力。F6の下流役割はselector update経路と確認。
- ただしCFB8等がB8 object+4/+8またはBC descriptor+4のどこに入るか未確定。必要dump：`0x001E1E80-0x001E1F80`、`0x001E4850-0x001E48A0`。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 15 — work base 32/33/34の対応

- wrapper `124D50/124D7A/124DA4`は共通`124DCE`を、それぞれbase `00422028/00422278/00422150`に適用し、+F5へ32/33/34を設定。
- 7 snapshot全てでbase `00422028`はB8=`001E485C`／BC=`001E1E84`、base `00422278`はB8=`001E47F8`／BC=`001E1850`、base `00422150`はB8/BCとも0。
- 32/33のwork baseごとに別B8 object／BC descriptor chainがある可能性。B8/BC pointerの初期設定元は未特定。
- 必要ROM範囲を個別4箇所から一括`0x001E1800-0x001E4900`へ整理。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 16 — work baseからB8 callbackまで

- `124D50`はR4=`00422028`を設定して`124DCE`を呼ぶ。`124DCE`はD7=2を設定し、`1223E0`をR4=baseで呼ぶ。
- `1223E0`はD7==2かつ`12233A` return==1の場合、`1222FE`へ進む。`1222FE`は`long[base+B8]` objectの+4 callbackを呼び、R4=baseを渡す。
- よってwork type32ではbase=`00422028`、B8 object=`001E485C`が上位caller chainで接続。type33は`124D7A`→同じ`124DCE`でbase=`00422278`、B8 object=`001E47F8`。
- object32 +4/+8とobject33 +4/+8に4 stubが2×2で配置される仮説を記録。ただし実pointer未取得。
- B8/BC pointer setterは未特定。詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 17 — 多段selectorとobject index確定

- `0x0012233A`はB4 type descriptorの3 table (`+0x0C/+0x10/+0x14`)を使い、F2→DB→DDの3段lookup。`0xFF`はno-selection、bit7=1は次level、bit7=0はfinal index。
- final object tableは`0x001E4618`、stride `0x14`。`base+B8=table+index*0x14`、`base+BC=long[object+0]`。
- work base `00422028`はB8 object `001E485C`→index 29。work base `00422278`はB8 object `001E47F8`→index 24。命令列strideとsnapshot pointerから算術的に確定。
- selected object layout: +0 BC descriptor pointer、+4 callback、+8 second callback、+10/+11 property bytes。対象stubの実際のslotはROM data未取得。
- 必要ROM extractを`0x001E1800-0x001E4E00`に統合。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


- 7 RAM snapshotsのlookup inputs: base `00422028` は F5=32/F2=0/DB=0/DD=0/DE=0/D7=2、base `00422278` は F5=33/F2=0/DB=15/DD=0/DE=32/D7=2。table bytesがないためfinal selectorがlevel1/2/3のどこで決まるかは未確定。


## 2026-12-08 追加進捗 Round 15 — ROM coverage再確認

- `ram-dumps/0x00000000-0x160000.txt`（24,087,035 bytes）を全文取得し、`1E1E84`／`1E485C`などの対象文字列を検索。該当なし。
- ただしrepositoryには個別extract `ram-dumps/0x001E4400-0x240.txt`（blob SHA `0dd853514aefb0ffdfb29e8a8a96b48649b5ab0c`）が存在し、1E領域の資料が皆無というわけではない。
- 現在見つからないのはdescriptor `0x1E1E80-0x1E1F80`とB8 object `0x1E4850-0x1E48A0`。この2範囲を同じROM dump元からextractする必要がある。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 16 — stub body再確認

- `12CF98`はR4=baseから+DE/+DD/+F6を読み、値を合成して`0CA0D0`へtail-jump。ただしentry先頭はstack restoreで通常prologueではなくcaller境界未確定。
- `12CFB8`は`base+F6` byteをR4に渡し`0D0C40`へtail-jump。`12CFC0`は`base+F7` byteをR4に渡し`0D0BA4`へtail-jump。
- `12CFC8 → 12B6F8 → 5337E`、`12CFCE → 12B704 → 53208`。後者はR0 byteと`0040C36E`のword比較・更新。両者は現時点でrecord base field dispatcherと断定できない。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-08 追加進捗 Round 17 — stub address literal xref検索

- 元listing全文で対象5 address（12CF98/12CFB8/12CFC0/12CFC8/12CFCE）の文字列を検索。定義行以外のliteral参照は検出なし。
- pointer tableがbinary data領域にある場合、listing文字列検索でxrefが出ない可能性がある。次の焦点は1E1E84 descriptor列と1E485C B8 objectの実データ。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。

## 2026-12-08 追加進捗 Round 18 — selector→object→callback chainを命令列で接続

- `0x0012233A`の3段selector lookupを再確認。type descriptor `base+0xB4`の`+0x0C/+0x10/+0x14`が3 selector table、`+0x08`が20-byte object table base。selector inputは`base+0xF2/+0xDB/+0xDD`。
- `0x001223B0-0x001223D2`でselected objectを`base+0xB8`へ、selected object `+0`を`base+0xBC`へ設定する命令列を確認。object indexはtype32=29、type33=24でsnapshot pointerとstride `0x14`が一致。
- `0x001223E0`の`D7==2` pathはselector成功後に`0x001222FE`を呼び、object+4 callbackがnon-nullならR4=baseでJSRする。
- 別経路`0x00124F48`はobject+8 callbackをnon-nullかつ`!=0x00121252`の場合に呼び、`base+0xC4`の継続条件で最大4回まで反復する。
- BC descriptor chainはB8 object+0から設定される別層。`0x001220E8`のdescriptor+0 callback、`0x00121E48`のdescriptor+4/index登録、`0x00121A6C`のdescriptor+4 dispatchを区別する。
- **未確定:** object+4/+8およびdescriptor+4の実pointer値が未取得のため、4 stubの登録slot mappingはまだ確定しない。selector table実byte、record baseの最上位caller、indexと実イベントの対応も未解決。
- 必要dumpは`0x001E1800-0x001E4E00`。現行manifest/treeには対象範囲を含む連続extractがない。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 12。

## 2026-12-08 追加進捗 Round 19 — type32/33/34の2系統wrapperを照合

- `0x00124D50/0x00124D7A/0x00124DA4`はwork base `00422028/00422278/00422150`を使い、共通`0x00124DCE`後に`0x001156B4`へ進む（base+F5=32/33/34）。
- 別系統`0x00124EAA/0x00124ED6/0x00124F04`も同じwork baseとtype値を使うが、`0x00124F48`後に`0x0011568A`へ進む。前処理は`0x00115658`、family A側は`0x0011569C`。
- よってtype32/33/34ごとの固定work areaはROM codeから独立した2系統で参照される。family A/Bの処理を同一dispatch pathと仮定せず、別々に追う。
- 未確定：wrapperの最上位caller／実UIイベント、各object slotとdescriptor+4のstub pointer mapping。
- 次は`0x0011569C`、`0x001156B4`、`0x00115658`、`0x0011568A`の実体・caller chain、および`0x001E1800-0x001E4E00`のROM data取得。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 13。

## 2026-12-08 追加進捗 Round 20 — family AのSR割込みマスク区間を確認

- `0x0011569C`はSR.IMASK[7:4]をR4へ退避し、IMASKを`0xB`へ設定する。`0x001156B4`はR4下位4 bitをIMASKへ設定する。
- family A wrapper（`124D50/124D7A/124DA4`）は処理前に元IMASKを保存し、`124DCE`と後段callback後に元のIMASKを復元する。従ってwork処理はIMASK=0xBの区間内。
- family Bの`115658`は`42384`戻り値を2と比較して`42240`を条件呼出し、`11568A`は入力`-1`を0へ正規化して必要時`42240`を呼ぶ。family Aの割込みマスクhelperとは別物。
- 影響：family A/Bを分離して追跡する根拠が増えた。`42384/42240`とhelper上位callerの製品上の意味は未確定。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 14。

## 2026-12-08 追加進捗 Round 21 — family BのVBR indirect dispatch

- `0x00042384`はSR.IMASK field（`SR & 0xF0`）を検査し、条件に応じてVBR-8またはVBR-4に置かれたlongwordをfunction pointerとして読み、間接jumpする。
- `0x00042240`はVBR-4のlongwordを読み、function pointerへindirect jumpする。
- family Bの`0x00115658`は`0x42384`の結果を比較し、条件に応じて`0x42240`を呼ぶか-1を返す。`0x0011568A`は-1を0へ正規化し、それ以外で`0x42240`を呼ぶ。
- family AはSR.IMASKを0xBへ設定して元値復元、family BはSR状態とVBR由来dispatchを利用する。CPU状態/vector管理との関係を持つが、VBR entryの意味は未確定。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 15。

## 2026-12-08 追加進捗 Round 22 — helperの直接callerを複数確認

- family B helper pairのcallerを確認。`0x001251C0`はwork base `0x00422028`／type32、`0x00125244`は`0x00422278`／type33を使い、`0x001223E0`→`0x001216D8`後に`0x0011568A`へ進む。
- `0x001250A4`も同じfamily B helper pairを使うが、R14をwork record baseにする別経路。`0x001080DC`はbyte==16条件で`0x00115658`→`0x000CF044`→戻り値別処理→`0x0011568A`。
- family Aでは`0x0011DB08`がIMASK save/set/restoreを使い、`0x0013B216`等をloop内で呼ぶ。`0x0013AE96`も入力を1..2にclampして`0x0011DF10`を2回呼び、IMASKを復元する。
- 重要：両helper pairとも複数routineで共有される汎用CPU状態helperであり、利用だけでは対象stub群との直結を証明しない。
- 次は`0x001216D8`、`0x001219C4`、`0x001213F8`、`0x0013B216`、`0x0011DF10`を追い、対象stubへ到達する経路を絞る。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 16。

## 2026-12-08 追加進捗 Round 23 — selector後段callbackを分離

- `0x001216D8`はBC descriptor flags（descriptor+0x0C bit6）とrecord fieldsを検査し、一時buffer条件に応じて`0x001218CC`／`0x001217B8`へ分岐。type33以外では`0x000432E0`も呼ぶ。
- `0x001219C4`はR4=record baseを渡しながら最大42個のcallback pointerを走査し、null／sentinel `0x00120144`をskipして非null callbackを実行。
- `0x00121A6C`はBC descriptor+4 callback path。`0x00121EDE`等のwrapperからrecord field-specific routineへ接続する。
- これらはB8 object+4/+8 callbackとは別レイヤー。現時点で対象stub群がどの配列／descriptor slotに登録されるかは未確定。
- 次は`0x001217B8`、`0x001218CC`、`0x00121D74`、`0x0012F57C`を追う。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 17。

## 2026-12-09 追加進捗 Round 22 — dump所在のbranch横断確認

- private-dataの`data/split-rom-dump-0x4000` manifestは`[0x000000,0x160000)`。対象`0x162BBC`は範囲外。
- `main`／`docs/ram-dump-index`の旧式`ram-dumps/`も確認。個別extractは`0x1471A8`付近から`0x1CD664`へ飛び、対象84 byteを含むfileは見つからない。
- `analysis/recomposer95-disasm`には`ram-dumps/`がなく、analysis-outputはRC30GS/RC30PL static-hit filesのみ。
- 注意：`0x014000-0x017FFF` chunkは`0x14000-0x17FFF`であり、対象`0x162BBC`（`0x162BBC`）とは別address帯。
- 現時点で確認できたrepository内のdump所在からはentry値を取得できない。未調査フォルダ内の別形式データの可能性までは否定しない。
- 次の必要入力は`0x00162BBC-0x00162C0F`の84 byte、または当該範囲を含むraw image。stub最終接続は未確定。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 22。


## 2026-12-09 追加進捗 Round 26 — callback slotと別table baseのaddress重複

- `0x00134BE6`は入力2 byteから`(byte0<<7)+byte1`のindexを作り、mapped indexに応じて16-byte-stride record addressを返す。
- その一方のpathは`0x001F55A0 + mapped_index*0x10`をrecord addressとして生成する。
- Round25の`0x00130ADC` callback tableではselector 7のslot addressが`0x001F5584 + 7*4 = 0x001F55A0`。同じ数値addressが別routineでrecord table baseとしても使われることを確認。
- **重要な未解決点:** 同一物理memoryの同時利用か、bank/overlay/時間的再利用かは未判定。これだけでcallback table説を肯定・否定しない。
- 必要な次の入力は`0x001F5584-0x001F5600`のdump／memory map。並行して`0x00134BE6` callerと`0x00130ADC`他caller・selector生成を追う。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 26。


## 2026-12-09 追加進捗 Round 27 — `0x00134BE6`のcaller xref

- `0x130000-0x133FFF` listing内で`0x00134BE6`へのcallsiteを4箇所確認：`0x00132444`、`0x00132CF4`、`0x001332F8`、`0x00133AA4`。
- callerはR4にrecord/base pointer候補（R11/R10/R9）、R5に関連objectの`+6` byteを渡す。
- 3箇所で戻り値R0を元objectの`+0x24`へ保存。`0x00132444`の格納先は未確定。
- `0x00134BE6`は複数上位処理で共有される。`+0x24`の意味はreader追跡まで命名しない。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 27。


## 2026-12-09 追加進捗 Round 28 — `0x00134BE6`の全4 callerで戻り値格納先を確定

- Round27で保留した`0x00132444` callerの直後に`MOV.L R0,@(36,R14)`を確認。戻り値は`R14+0x24`へ保存される。
- これにより、確認済み4 callerすべてで`0x00134BE6`の戻り値をcaller object `+0x24`へ格納することが確定。
- R5は各object `+6` byte、R4はcallerが選択したR11/R10/R9 pointer。
- pointerの具体的なrecord種別・用途は未確定。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 28。


## 2026-12-09 追加進捗 Round 29 — caller object +0x24 のreader候補

- `0x130000-0x133FFF` listingでlongword offset `+0x24`のstore/loadを抽出。Round28の4 caller以外にも複数store/loadが存在する。
- `0x00133BB8`系と`0x00133D02`系では、node `+0x24`をnext pointerとして読み、linked-list状に走査する。
- `0x00132068`系のrecord初期化では`+0x24`を0で初期化する。
- ただし、`0x00134BE6`の4 callerが扱うobjectとこれらnodeが同一型かは未確定。offset一致だけでnext pointerと命名しない。
- 同じchunk内で`0x00130ADC`の新規literal/callsiteは見つからず。private-data code searchも一致なしだが、index未収録の可能性があり全ROM不存在の証明ではない。
- 次は4 callerのobject base生成・返却pointerの後続使用、ならびに`0x00132068`／`0x00133BB8`のcaller chainを追う。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 29。


## 2026-12-09 追加進捗 Round 30 — record initializer caller

- `0x00132068`へのcallerを同一chunk内で7箇所確認（`0x0013142A`、`0x0013146C`、`0x00131602`、`0x00131676`、`0x001316C0`、`0x00131740`、`0x001317CC`）。
- routineはbase `0x00424364`のrecord群を初期化し、各recordの`+0x24`へ0をstoreする。record strideは`0x94`。
- Round29のlinked-list next pointer readerと整合するが、`0x00134BE6`の4 caller側objectと同一structかは未証明。
- 次はpointer provenanceを追い、4 caller objectと`0x00424364` record群の関係を調べる。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 30。


## 2026-12-09 追加進捗 Round 31 — 4 callerの第2引数object

- `0x00134BE6`を呼ぶ4関数のprologueを確認。全4箇所で保存先object pointerは関数entryの第2引数R5由来。
- 保存先registerはcallsiteごとにR14またはR13へ退避されるが、4箇所すべて同じくそのobjectの`+0x24`へ戻り値R0をstoreする。
- `0x00132238`等でobject/node `+0x24`をnext pointerとして読むlinked traversalを確認。4 caller側fieldも同系統のlink fieldである可能性が高いが、同一型・同一意味は未確定。
- 次は`0x001322CC`の上位callerと、`0x00134BE6`に渡されるR4 selected record／R5 owner objectの生成元を追跡。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 31。


## 2026-12-09 追加進捗 Round 32 — `0x001322CC`の直接caller

- `0x130000-0x133FFF`内で`0x001322CC`への直接callsite `0x00132B08`を確認。
- caller関数`0x00132AA8`ではentry R4→R14、entry R5→R12を保存。call時R4はR14（元entry R4）、R5は元entry R5を保持。
- `0x001322CC`はentry R5をR14へ保持し、`0x00132444`で`0x00134BE6`戻り値をR14+0x24へstore。
- したがってRound31の第2引数objectは`0x00132AA8` entry R5までcaller chainを遡れた。さらに上位callerとlist rootは未確定。
- 次は`0x00132AA8`のcaller xrefを探し、entry R4/R5の生成元および`+0x24` linked traversalのrootを追う。


## 2026-12-09 追加進捗 Round 33 — `0x00132AA8`の上位参照検索

- private dump listingの`0x000000-0x017FFF`と`0x100000-0x15FFFF`を検索したが、`0x00132AA8`を指す明示的xref候補は見つからなかった。
- `0x00132A20`近傍の`BRA 0x00132AA8`は内部branchであり、上位callerとは区別する。
- **未走査:** `0x018000-0x0FFFFF`。computed dispatch／table経由の参照も未除外。
- 次は未走査範囲を検索し、必要に応じて`0x00132A20`の上位callerとdispatch tableを追う。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 33。


## 2026-12-09 追加進捗 Round 34 — AA8 xref残存範囲・RAM image照合完了

- 未走査範囲0x018000-0x0FFFFFを検索。AA8／A20のaddress文字列、標準absolute pointer pairは0件。
- low-word候補2AA8／2A20は33件一致したが、すべて実命令（MOV.B R2,@R10／TST R10,R10）でありtable dataではない。
- Round33と合わせ、連続listing [0x000000,0x160000) 全域の明示的AA8 xrefは未検出。
- 既存11 RAM imageで0x00132AA8、0x00132A20、0x001F5584、0x001F55A0の4 endian形式を照合したが、全imageでpointer byte-patternは0件。
- private-data repositoryの5 branch treeを確認したが、0x001F55xx extractまたは未収録ROM後半raw imageは見つからなかった。
- **判断:** 同形式のstatic xref探索は現存listing範囲で一巡。computed dispatchを否定はできず、次は0x001F5564-0x001F5620 dump／memory map取得、または0x00130ADC selector 7の実行時traceが必要。
- **次の作業:** table[7]の実値とbank／overlayを確認し、A20接続を確定する。併せて0x0043FB28+0x24のreaderを追い、0x00134BE6返却pointerの用途を確認。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 34。
