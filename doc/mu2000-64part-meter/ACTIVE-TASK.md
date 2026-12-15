# 現在の作業 — 64パートメーター調査

<badge>現在の作業</badge>

最終更新: 2026-12-15  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`

## 現在の焦点（Round 98 — 2026-12-15）

**64パートmeterの動的検証を継続する。** Round 98では、private-data branch `data/split-rom-dump-0x4000` のROM disassembly listing全126 chunk（`0x000000–0x1F5FFF`）を対象に、`0x00402DD8`、`0x0043E240`、`0x0043E282`の完全な直接literal表記を追加監査したが一致は検出されなかった。

この結果は直接literal xrefの不検出に限定され、reader／writer不存在の証明ではない。次はSH系命令列のRAM base pointer生成・保持とbase+offset／computed accessを追跡する。並行して実機またはemulatorのRAM capture手段を特定し、Note On/Off時系列を取得する。詳細は [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md) と [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md)。

Round 97のsnapshot再抽出では、6件のPART+系列に限り`0x00402DD8`の16 bytesは同一かつ12 bytes nonzero、`0x0043E240`／`0x0043E282`の各66 bytesは全zero、64件record blockも全件同一だった。一方、4件のlegacy boot/play snapshotでは`0x00402DD8`が変化している。採取条件不明のため、Note On／meter更新との因果関係は未確認。いずれも演奏中captureではない。

**重要:** 前回回答の解析進捗率（75%／35%／25%／60%）は定義済みの分母に基づかないため撤回。割合を再掲する場合は、対象範囲と完了条件を定義してから算出する。Round番号を完成率として扱わない。


## 旧焦点（Round 90時点の記録。Round 97が現行）

**Round 90 — secondary queue descriptorとnode+16 quantity。** system-table+88は静的に`0xFFFFF27C`を指すが、common initializer `0x041E94`はこのheaderを初期化しない。`0x0420B8`の数量配分処理からnode+16はreference countではなくdelta-encoded queue内のcountdown intervalと判断。次はheader初期化元、countdown intervalの上流単位、全writer／queue遷移を追う。詳細: [44-round90-secondary-queue-and-node16-quantity.md](44-round90-secondary-queue-and-node16-quantity.md)。

Round 70参照再走査: private-data listing `0x100000–0x17FFFF` 全64 chunkでsetter chain／clear path／`0x0014F414`のliteral・direct branch参照を再照合。`0x001514B4`への唯一の外部参照は `0x0014F416`→`JSR @R3`。`0x0014F414`上位caller、setter `0x0015251C` callerは同範囲で未検出。`0x15234A`の `[0x15251C]` loadはopcode bytes `0xD32C432B`の読出しであり、function pointerではない（[25 §15](25-round70-callback-registration-and-object-path.md)）。

Round 70追補: slot clear側の上位経路 `0x0014F414→0x001514B4→0x001526D0→0x00152836` を確認。`0x00152848` はR7=0を `0x01079CF0` にstoreする初期化処理であり、非zero callback登録ではない。`0x0014F414` の上位caller、setter `0x0015251C` caller、setter entry R4は引き続き未確認（[25 §14](25-round70-callback-registration-and-object-path.md)）。

Round 69までにsetter chain `0x0015251C→0x00153AEA→0x001540BA`、slot clear `0x00152848`、reader `0x001540F0`／callback call `0x00154108` は静的に確認済み。setterはentry R4をslotへそのまま保存するが、setter callerとR4値は未確認。既存RAM snapshotは `0x00420000–0x0045FFFF` の範囲であり、slot `0x01079CF0` は含まれない。

代替経路 `0x001486EC→0x00148724` はobject+0x0C callbackをbyte入力R4で呼ぶ。object+4/+8の局所更新は確認済み。同一chunk `0x148000–0x14BFFF` の単純な `MOV.L Rn,@(12,Rm)` store走査ではR15 stack spill以外の+0x0C writerを検出しなかったが、address先行生成型・別chunk・runtime writerは未確認。R6 object生成元も未確認（[25 §13](25-round70-callback-registration-and-object-path.md)）。既知の `0x0043E604` descriptor familyは型不一致のため再調査しない。

Round 70追補で、`0x001247E8` がR8へ `0x000423E8` をloadし、5 callsite `0x001248AC/0x0012490E/0x00124998/0x001249E4/0x00124A30` がdelay slot `MOV #20,R4` でVBR dispatchを呼ぶことを再確認。lower ROM `0x000000–0x07FFFF` のdecoded listingではVBR write命令を未検出（`0x0004F412`のraw `0x48FA`はdata-like sequence内で実行性未確認）。VBR runtime値・`[VBR+0xFC]` targetは未確定。

詳細結果: [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md)。既存経緯: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)、[24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md)。

**VBR監査の訂正（2026-12-12）:** 前回検索に使った `4nEA/4nFA` はVBR write opcodeではなかった。Renesas SH-2 manual準拠の `4n2E/4n27` でROM listing全126 chunk（`0x000000–0x1F5FFF`）を再検索済み。候補wordは複数あるが、現段階で実行可能なVBR writeと確定したものはない。`0x001550AA` は同chunk内direct BRA/BSR target未検出。11 direct BSRが `0x001550C8`（prologue-like entry）を指すため、1550AAはdata内opcode-shaped wordの可能性が高い。indirect/fall-throughは未否定。`0x0015E8C4`／`0x001D4B1A`等はASCII文字列、他候補もtable／record状データ。RAM-resident codeとruntime VBR値は未確認。詳細は [25 §9](25-round70-callback-registration-and-object-path.md)。

## Round 90時点の次に行う調査（履歴。Round 97の指示を優先）

1. **+88 descriptor header初期化元:** `0xFFFFF27C` のhead/tail（word+0/+2）がどこでzero初期化されるかを、startup RAM clear／別initializer／外部初期化契約に分けて確認する。`0x041E94`はこのdescriptorを初期化しない。
2. **node+16 countdown intervalの上流:** `0x041904`へ渡るR4 amountの生成元と、`0x0417F4`／`0x041880`等のwriterを追い、countdown intervalの単位・意味を特定する。全ROM範囲の+16 read/writeをnode pointerの由来と合わせて分類する。
3. **queue lifecycle:** `0x042124` insertion、`0x041C64` removal、`0x0420B8` quantity distribution、`0x041652` decrementを接続し、+88 queueのhead/tail更新とselector-list移行を全callsiteで検証する。
4. **conditional transfer branch:** `0x041C64`のnonzero +16 transfer branchについて、別entry／computed call／別chunk callerの有無を調べる。現時点で確認した唯一のdirect callsiteは+16==0後に呼ぶため、実行可能性は未確認。
5. **descriptor +4/+8:** `0x0415C0–0x0415D2`のcounter-like／accumulator-like fieldに入力するR9の生成元と読み手を特定する。意味を推測で命名しない。

**Round 73判定:** 既存listing／snapshotのcoverageからsetter callerとslot runtime値を新たに確定できない。通常の静的callerはRound 69/70監査で未検出のまま。外部/APIまたはcomputed dispatchは可能性に留まり未証明。詳細: [29-round73-setter-caller-capture-boundary.md](29-round73-setter-caller-capture-boundary.md)。

**Round 72判定（履歴）:** VBR=0時のROM default pathは `0x00040B18` → table index 14 → `0x000418A0`。R4=20は下位nibbleがzeroの分岐で `0x000420B8` へR3として渡され、table／record state処理に使われる。確認したhandler chain内にC4B0をcall targetとする箇所やRAM callback pointer callはない。R11経由のJSRは固定ROM helper target。実機VBR／vector値とC4B0接続は未確定。詳細: [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md)。

**Round 71判定（履歴）:** setter chainのR4保持とRAM slot／VBR dispatchの機構差は確認。setter caller、登録R4、slot runtime値、VBR runtime target、C4B0との接続は未確認。詳細は [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md)。

## 確認済みの足場

- `0x0012CFB8` → record `+0xF6` read → `0x000D0C40` の静的な命令経路。
- `0x0106AC00` が0x400-wordのsentinel付きslot tableとして初期化・割当され、`0x001396B4` が16-word groupを読み出して `+0xF6..+0x115` の32 byteを書き込む処理、および `0x0013A372` 内の条件付きcall（実際のJSRは `0x0013A3C0`、直前のliteral loadが `0x0013A3BC`）。
- 別writer `0x00139800` が `+0xF6/+0xF7` の2 byteを更新し、helper `0x001385B6`／table `0x01070884` をsource経路に使うこと。直接callsiteは `0x0013A3D2` 内の `0x0013A454`（JSR）。`0x0013A450` はliteral load。
- `0x00139570` が `+0xF6..+0xFA` を更新し、`0x0106BE04` の36-byte entryを参照すること。直接callsiteは `0x0013A246` 内の `0x0013A294`。
- `0x0013932A` が `+0xF6..+0xFC` を初期化・更新すること。直接callsiteは `0x0013A6A2` 内の `0x0013A6CA`。
- ROM listing `0x100000..0x17FFFF` の32 chunkを対象にした既知4 writer addressのabsolute literal xref監査。各writer addressのliteral表記は既知callerの1箇所ずつで、他chunkでは未検出。さらに既知caller 4 entryとdispatch reader `0x0012CFB8` をtargetとする直接BSRを同範囲で調べたが検出なし。relative/computed/indirect/callback経路は未監査。
- `0x0013A372` 内で `(byte[R4+0xD8] & 0xF0) == 0x20` のbranchに入り、`+0xDD` を更新した後、`0x0013A3C0` のJSR delay slotで `[R4+0xC0] = R4+0xF6` を保存してwriterを呼ぶ処理。`0x0013A32A` はoffset constant `0x00D8` でありroutine entryではない。
- `0x001359BA` が `0x0106AC00` から0x400 wordを `0x0FFF` で初期化し、`0x0013AA0E` が同じ0x400 word領域を空き値検索・登録に使う静的処理。
- `0x000D0C40` 内のhelper／入力範囲／state gateと `0x0042158F` store。
- PART+ snapshotで `0x0042158F` が `00 / 10 / 20 / 30 / 40 / 41` と観測されたこと。
- `0x000D3ED4` に別writerが存在し、既存PART+ snapshot値とは一致しないこと。
- 保存済み7 snapshotでは `0x00428D64` 基点の64 recordすべてで `+0xF6=00`。この配列をdispatch入力baseとする仮説は支持されていない。

## 現時点で確定していないこと

- PART+／PART-操作から `0x0012CFB8` へ至る動的caller chain。
- R4のrecord base／record index生成元。`0x0013A372` のR4と `0x0012CFB8` のR4が同一record系かも未確認。
- 4系統の+0xF6 byte writerおよび追加payload updater `0x001390BC` とdispatch readerのrecord base同一性、およびPART操作時の更新有無。
- `0x0042158F` の正式なbit field・製品上の番号体系。
- `0x000D3ED4` とPART操作時のselector更新との関係。
- `0x0004B83C` の製品上の役割、および元のstub groupとの正確な対応。

## 関連する現行資料

- [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現在有効な結論・確度・根拠資料
- [01-display-and-meter-core.md](01-display-and-meter-core.md) — selectorと16／32／64表示処理の全体像
- [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) — dispatch entry／descriptor／callback構造
- [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) — record pointerと別handler経路
- [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) — `+0xF6` writer候補と未解決caller chain
- [ACTIVE-TASK-history.md](ACTIVE-TASK-history.md) — 完了済みRound 1～67の旧記録をそのまま保存

## 完了済みRoundの扱い

完了済みRoundの詳細説明は上記履歴ファイルへ移管した。現在の作業判断には本書の「現在の焦点」「次に行う調査」「確定していないこと」だけを使用する。過去Roundの「次」「未解決」は当時の記録として読む。


## 追加調査結果 — 0x001132DE上位caller（2026-12-11）

- ROM listing `[0x100000,0x180000)` の32 chunkで `0x001132DE` のabsolute literal xrefを検索したが、routine entry自身以外は検出なし。
- routine entryではR12を変更せず `0x00138C34` をJSRする。従って `[0x01070604]` にstoreされるR12値は `0x001132DE` のentry時点で既に設定されている。
- `0x001132DE` は `0x00138C34` 呼び出し後も `0x0043E23A == 0x54` 条件に応じた処理を続ける。
- 上位caller／R12の設定元は未確定。absolute literal xrefなしはindirect dispatch／callback経路の不存在を意味しない。

**次:** `0x001132DE` へのindirect dispatch／callback registrationと、R12 entry値の生成元を追う。

- 追加監査: `0x001132DE` を直接targetとするrelative `BSR` はROM listing 32 chunk内で検出なし。absolute literal xrefもentry自身以外はなし。
- これらは上位caller不存在の証明ではない。register-indirect／BSRF・BRAF／trampoline／callback tableは未監査。

**次:** `0x001132DE` へのindirect dispatch／callback registrationを探し、entry時R12の設定元を特定する。
- 追加: adjacent halfword pair `0x0011, 0x32DE`（32-bit absolute pointer候補）も対象32 chunkで検出なし。relative-offset／encoded pointer／RAM callback registrationは未監査。


## 追加調査 — global [0x01070604] の複数store path

- `0x00138C88` 以外に、`0x00136892`（初期値 `0x01000000`）、`0x001377EE`（`0x0106BE04 + index*36 + 0x10` のword）、`0x001390B2`（record +0xF6..+0xFAをpackした値に `0x01000000` を加えた値）も `[0x01070604]` へstoreする。
- `0x001368E2`／`0x001368F2`／`0x00136900` は隣接global `[0x01070608]` と組み合わせてrange/current-end風の演算を行う。
- `0x001390BC` はglobal値から `0x01000000` tag/baseを戻してpayload byteへunpackする。
- globalは複数経路で使われるため、単一のsource pointerとは断定しない。各store pathのcaller／実行条件、`0x001132DE`との接続は未確定。

**次:** `[0x01070604]` の各store pathのcallerと状態条件を分離し、`0x001132DE`へのindirect dispatch／R12入力との接続を調べる。
- xref監査をROM listing `[0x000000,0x1F6000)` の126 chunkへ拡張。absolute literal `001132DE` はroutine entry行以外に検出なし、直接targetとなるrelative `BSR` も検出なし。
- register-indirect／BSRF・BRAF／computed address／callback tableは未監査。上位caller未特定。


## 追加調査結果 — Round 68-A caller xref（2026-12-11）

- `0x001377D6` の新規callsiteを `0x10D376` literal load／`0x10D378` JSRとして確認。直前の比較により `R5 == 16` のcaseでのみ呼ばれる。routine内Storeが無条件でも、このcaller経路にはcase gateがある。
- `0x00135994` のindirect callsiteを追加確認: `0x00131782`、`0x001317FE`、`0x001383E8`。さらに `0x001391DA` は `byte[R4+0xF6] != 0` のときだけ `0x00135994` へtail-dispatchする。
- `0x00138C34` の新規callerは `0x00137A96`。直前の `0x001368F2` return値とR12を比較した後の条件付きcall。
- 対象 `0x100000-0x13FFFF` の16 chunkでは `0x0013909E`／`0x001132DE` のabsolute literal xrefは検出なし。ただしindirect／computed／callback経路や範囲外は未否定。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §9。

- `0x001377D6` callerのcallsite `0x10D378` はroutine `0x10D10A` 内。entry R4の下位byteがR5へ引き継がれ、`byte[0x0043E23B]` が0/1/2以外、かつR5==16の場合にcallされる。上位callerとR4生成元は未確認。詳細は[22 §9.8](22-global-01070604-store-paths-and-dispatch-followup.md)。

- `0x00135994` の3つのJSR callsiteは暫定的にcaller routine `0x00131712`、`0x001317B2`、`0x001383E4` 内と切り分けた。4つ目の `0x001391DA` は `+0xF6 != 0` gate後のtail-dispatch（routine entry `0x001391B8` は暫定）。
- `0x001377D6` caller `0x10D10A` へのliteral xrefは `0x100000-0x13FFFF` では未検出。近傍にindexed `BRAF` dispatchがあるが接続は未証明。

- `0x001383E4` の上位caller edgeを追加確認：routine `0x10FDF2` 内の `0x10FEFA` literal load／`0x10FEFC` JSR。entry R4 low byteのcase選別と複数global-state gateの後に実行される。`0x10FDF2` の上位callerと引数生成元は未確認。

- `0x00131712`／`0x001317B2` の上位edgeとして `0x12E98C`／`0x12E992`（前者はR4を引き継ぎ、後者はR4=0）、および `0x12E988`（`0x12EA40` call後に `0x001317B2` へtail-jump）を確認。dispatch stubの上位選択元は未確定。
- `0x001383E4` の `0x10FEFC` callsite到達経路を精査。entry R4 low byte=16、`0x0043E1A8` bit7 set、`0x00421C50` byte=1、`0x0043E23B` byte=1、`0x0043E194` bit0 setの経路条件が静的に確認できる。ただし直前の `0x00132064` が状態を変更する可能性は別評価。
- `0x0010FDF2`／`0x0010D10A` のliteral xrefは `0x100000-0x13FFFF` の16 chunkでは未検出。indirect/table dispatchは未解決。

- `0x001317B2` の上位routineを `0x12C96C` まで追跡。`0x12C990` literal load／`0x12C992` JMP → `0x12E980`、同routineの `0x12E988` tail-jump → `0x001317B2`、さらに `0x001317FC`／`0x00131800` → `0x00135994`。`0x12C96C` の上位callerと別stubの到達元は未確定。

- `0x0012C96C` の上位callerとして `0x001169D6` を確認。`0x1169EE`／`0x1169F0` でcallし、その時点のR4は1。`0x1169D6` → `0x12C96C` → `0x12E980` → `0x1317B2` → `0x135994` のchainを接続。

- 上位caller候補のabsolute literal xref検索を `0x140000-0x17FFFF` の16 chunkへ拡張。`0x1169D6`、`0x12C96C`、`0x12E980`、`0x131712`／`0x1317B2`、`0x10D10A`／`0x10FDF2` は当該範囲で未検出。lower ROMとindirect/table dispatchは未監査。

- `0x0013909E` writerを再確認。entry R4をrecord baseとして `record+0xF6` を `0x139C40` でpackし、`0x01000000` tagを加えて `[0x01070604]` にstore。直後の `0x001390BC` はglobalをunpackして `0x139C00` へ渡すreader側helperだが、同一record／連続実行は未証明。
- literal xref検索範囲を `[0x000000,0x100000)` と `[0x180000,0x1F6000)` に拡張。`0x1169D6`、`0x12C96C`、`0x12E980`、`0x131712`／`0x1317B2`、`0x10D10A`／`0x10FDF2`、`0x13909E` は両範囲でabsolute literal参照なし。間接dispatch／callbackは未否定。

- `0x10D10A` 内のBRAF tableを実証。R5=entry R4 low byteをindexとして43-entry table `0x10D1C0` を参照し、`BRAF` でroutine内handlerへ分岐する。これは `0x001377D6` call pathとは別のglobal-state branch（BRAF側は `0x0043E23B==0`、Store caller側は0/1/2以外）に属する。詳細 [22 §9.17](22-global-01070604-store-paths-and-dispatch-followup.md)。

## 追加調査結果 — Round 68-A caller入力元の分離（2026-12-11）

- `0x00138C34` のdirect callerは少なくとも4箇所：`0x001132E2`、`0x001383A0`、`0x001383D6`、`0x00137A96`。従来の3 caller一覧を更新。
- `0x001382C6` callerはentry prologueでR12=0を設定し、callまで維持する。`0x001383BC` と `0x001132DE` はcall直前にR12を変更せずentry値を引き継ぐ。`0x00137A96` callerは `0x00137A86` で `R12=long[R13+0x14]` をloadし、`0x001368F2` の戻り値との比較後にcallする。
- `0x00138C34` はR13件数が1以上なら最後の `0x00138DA0` return値をR12へstoreする。zero iterationならcallerから入ったR12がstoreされる。
- `0x001377D6` のcaller `0x10D378` は `byte[0x0043E23B]` が0/1/2以外、かつentry R4 low byte由来のR5==16の経路。近傍の43-entry BRAF tableは `byte[0x0043E23B]==0` の別branchであり、このStore callとは別経路。
- `0x00135994` への既知4 edgeのうち、`0x001317B2` 経由は `0x001169D6` → `0x0012C96C` → `0x0012E980` → `0x001317B2` → `0x00135994` と接続済み。他edgeの上位callerと実行phaseは未確定。
- `0x001132DE` の上位dispatchは依然未解決。全126 ROM listing chunkでabsolute literal xref／relative BSR direct targetなし。既知generic descriptor callback機構との接続証拠も未確認。
- 詳細根拠: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10。


- 追加監査：`0x10D10A` は `0x10C000-0x10FFFF`、`0x10FDF2` は `0x10C000-0x10FFFF` と `0x110000-0x113FFF` のlistingでrelative BSR direct targetなし。indirect/table dispatchは未解決。詳細 [22 §10.7](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 追加調査 — descriptor tableの静的内容を照合

- 0x001E1800-0x3600.txtはROM listing extractであり、RAM snapshotではないことを明記した上で、0x001E1E84から16-byte strideの先頭32 record相当範囲をdecodeした。
- +0x00/+0x04 callback pointerは主に0x001208FC、0x00120144、0x0012090E～0x0012099C、0x00120C38／0x00120C72。Round 68対象entry（0x001132DE、0x00138C34、0x0013909E、0x10D10A、0x10FDF2、0x001377D6）はこの範囲にない。
- 既知generic descriptor機構と0x001132DEの接続は未確認のまま。今回の結果は先頭32 record範囲だけを除外し、別descriptor列／後続record／RAM-computed dispatchは除外しない。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.8、[08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) Addendum。


- 追加解析: descriptor table先頭側のcallback 0x0012090E/0x00120916/0x0012091E/0x00120926はR5へslot番号を設定し、共通helper 0x000ACC8Cへtail JMPするstub。後半callback 0x00120C72は別helper 0x000C502Eへtail JMPする。Round 68対象entryとの接続はない。詳細 [22 §10.9](22-global-01070604-store-paths-and-dispatch-followup.md)。


- 追加解析: descriptor iteratorはdescriptor+0x0C byteのbit7を終端判定に使う。ROM上の0x001E1FC4 control longwordは0x80000000で条件一致し、0x001E1E84～0x001E1FC4の21 recordsがchain候補。先頭pre-callback 0x001208FCはbase+0xA8を0..4へclampし、callback stub群はR5にslot番号、R4=3を設定して0x000ACC8Cへtail JMPする。詳細 [22 §10.10](22-global-01070604-store-paths-and-dispatch-followup.md)。


- 追加確認: generic dispatcher 0x00121A6Cはcallback呼び出し前に、base+0xA8からlong[base+0xBC]が指す領域へbyte列をcopyし、その後descriptor+0x04 callbackを呼ぶ。したがって0x001E1E84の静的listingとruntime descriptor内容は同一視できない。snapshot候補0x00422028+0xBCとのbase identity／実行時点／memory mapは未確定。詳細 [22 §10.11](22-global-01070604-store-paths-and-dispatch-followup.md)。


- 追加確定: 0x00121A6C→0x0012F57Cのcopy lengthはbyte[base+0xD2]の値そのもの（0..255 byte）。N>0ならN byte、0ならcopyなし。destination address space／runtime pointer identityは未解決。詳細 [22 §10.12](22-global-01070604-store-paths-and-dispatch-followup.md)。



- 追加caller調査（[22 §10.13](22-global-01070604-store-paths-and-dispatch-followup.md)）: generic dispatcher `0x00121A6C`への直接edgeとしてwrapper `0x00121ED0` の `0x00121EDC BRA` を確認。wrapperは `0x00121D74` を先に呼び、base R4を維持したままdispatcherへtail-branchする。前処理は `base+0xD2` とdescriptor `base+0xBC`、`base+0xA8`／`base+0xE4..0xE7`を使ってmetadataを検査・補正する。wrapperは `0x00121F68` のcallback選択stub群から指定される候補だが、最上位登録元・base生成元・実行条件は未確定。


- 追加確定（[22 §10.14](22-global-01070604-store-paths-and-dispatch-followup.md)）: `0x00121F68` はdescriptor+9をbase+0xF3へ保存してbit0を判定。bit0 setなら保存済みR5 callbackをcallし、stub `0x00121E9C` ではR5=`0x00121ED0`のためwrapper経路へ進む。bit0 clearならR6=`0x00122258`をcallする。descriptor+0x0C bit7は別途chain終端判定に使われる。stub選択元とruntime descriptor/baseは未解決。


- 追加確定（[22 §10.15](22-global-01070604-store-paths-and-dispatch-followup.md)）: helper `0x00121E48` はdescriptor=`long[base+0xBC]`の+4 callback pointerを+8 byte slot indexでbase内function-pointer slotへ登録する。callback `0x00120144` はsentinelとして登録をskip。callerは `0x00121EC0` と `0x00122114`。登録処理と `0x00121F68` のdescriptor+9 bit0によるR5/R6 callback選択は別段階。stub `0x00121E9C` の最上位選択元は未解決。


- 追加確認（[22 §10.16](22-global-01070604-store-paths-and-dispatch-followup.md)）: `0x00122114`は`0x001220E8` descriptor iterator内にあり、descriptor+0 pre-callback後に`0x00121E48`でdescriptor+4 callbackをslot登録する。descriptor+0x0C bit7 setでchain終了。stub `0x00121E94`が選ぶcallback `0x00121EBC`は、slot登録→`0x00121C2E` metadata補正→`0x00121A54`によるbase+0xA8からbase+0xC0へのcopyの順。別routine `0x0012217C`は`0x00121618`（base+0xC4 sentinel gate後）と`0x00124E32`からcallされ、base+0xDA/DC/DE条件で処理を分岐する。詳細 [22 §10.16](22-global-01070604-store-paths-and-dispatch-followup.md)。


- 追加確認（[22 §10.17](22-global-01070604-store-paths-and-dispatch-followup.md)）: global `0x01070604` writer `0x0013909E`はrecord+0xF6..FAの5 byte（先頭low nibble＋後続4個の7-bit field）をpackし`0x01000000`を加算してStore。reader `0x001390BC`はglobalから同offsetを減算して5 byteへunpack。全ROM extract内でreaderへのliteral xrefは`0x0013A138`のみ、呼出条件は`byte[base+0xD8] & 0xF0 == 0x20`。writer callerとwriter/readerの同一record実行順序は未解決。


### Round 68-A命令列再照合（2026-12-11）

- private-data listingの `0x110000-0x113FFF`、`0x134000-0x137FFF`、`0x138000-0x13BFFF` を再取得し、4 Store siteと `0x001132DE` entryをアドレス範囲で再確認。
- Store直前値／局所条件について既存分類と矛盾なし。新しい上位caller、R12生成元、readerとの実行順序を確定する証拠は得られず、Round 68-Aは未完了。
- `0x001132DE` はentry内でR12を設定せず `0x00138C34` をindirect JSRするため、R12生成元は上位caller側。indirect dispatch／callback登録元は引き続き未解決。
- 詳細根拠・再照合命令列: [22 §10.18](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 68-A追加調査 — `0x00138C34` callerとR12入力（2026-12-11）

- `0x00113244` → `0x00137A38` → `0x00137A96` → `0x00138C34` を接続。R12は `long[0x0106BE04 + signext16(36 * long[0x0043E1D0]) + 0x14]` 由来。`0x0043E1D0` はpointerではなく7-bit table index。`0x0043E1BC` は別indexとしてR5へ渡り、second entryのflag gateに使われる。両index writerとwrapper上位caller／runtime orderingは未確定。
- `0x00113286` → `0x001383BA` → `0x001383D6` → `0x00138C34` を接続。このchain内でR12は設定されずentry値を引き継ぐ。R12を設定する上位callerは未確定。
- `0x001132B2` → `0x001382C6` → `0x001383A0` → `0x00138C34` を接続。`0x001382C6` はR12=0を設定してから512-count loopを実行する。
- 上記3 chainと `0x001132DE` の接続は未確認。近傍にあることだけで同一dispatcher／callback chainと扱わない。
- 詳細根拠: [22 §10.19–10.20](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 68-A追加訂正 — 0x00137A38 index table計算（2026-12-11）

- §10.19.1の旧式 `long[long[0x0043E1D0]+0x14]` を訂正。`0x00137A38` はR4/R5をそれぞれ36-byte strideの `0x0106BE04` table indexとして変換する。
- R12はR4側entry `+0x14` のlongword。正確には `long[0x0106BE04 + signext16(36 * R4) + 0x14]`。wrapper `0x00113244` ではR4=`long[0x0043E1D0]`。
- `0x0010C4B0` はR4 byteを7-bit化し、3条件gateと `0x00137524` return !=16を満たす場合に `0x0043E1D0` へstoreする。
- `0x0043E1BC` は `0x0010AF1A` と `0x0010FF20` の2箇所にliteral-based Store siteを確認。各上位caller／runtime orderingは未確定。
- 詳細根拠: [22 §10.20](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 69候補 — 0x0010C4B0 caller xref監査（2026-12-11）

- private-data listing `0x10C000-0x10FFFF.txt`（SHA `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`）でentry命令列と近傍BRAF tableを再確認。
- 全ROM extract `[0x000000,0x160000)`（SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`）でabsolute literal `0010C4B0`、隣接halfword pointer `0010/C4B0`、BSR direct targetを検索。いずれも検出なし。BSRは7,547命令をdecode。
- 近傍 `0x0010C730` のBRAFはtable base `0x0010C738` を使う別dispatchで、`0x0010C4B0` callerとは確認できない。
- register-indirect／BSRF・BRAF／computed／RAM callback経路は未解決。上位caller不存在とは結論しない。
- 詳細: [22 §10.21](22-global-01070604-store-paths-and-dispatch-followup.md)。



### Round 69継続記録 — 近傍BRAF dispatchの切り分け（2026-12-11）

- private-data listing `0x10C000-0x10FFFF`（SHA `a9a4f38ea3cfc6823430b4f12e44e95a23727d5d`）で `0x0010C4B0` entryと近傍dispatchを再照合。
- `0x0010C4B0` はentry R4のbyteを直接読み、7-bit化する。R4入力の上位caller・生成元は依然未確認。
- 近傍 `0x0010C730` のBRAFは `0x00421F08`／R9由来indexで選択される36-entry table（base `0x0010C738`）。table branch先は `0x0010C7D4-0x0010C9B8` のhandler領域で、`0x0010C4B0` へのcallerではない。
- **進捗:** 新しいcaller edgeは未発見。直接literal／BSR監査に加えて、少なくとも近傍BRAF候補1系統を除外した。ROM/RAM全体のindirect dispatch／callbackを網羅したわけではない。
- 詳細: [22 §10.21.1](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 69継続 — 全ROM範囲とcallback候補の追加監査（2026-12-11）

- caller xref監査を `[0x000000,0x1F6000)` に拡張。absolute `0010C4B0`／隣接halfword pointer候補と、direct BSR/BRA targetは未検出。
- 低位側BRAF 158 site中、151 indexed-table形式をdecodeし、残り7 siteも個別確認。target `0x0010C4B0` となるtable entryは確認できず。実コードの `0x00145F86` computed tableも別helper内branch。
- 既知generic descriptor chain `0x001E1E84..0x001E1FC4` の静的callback pointerにも `0x0010C4B0` は確認できず。ただし対象ファイルはROM listing extractで、runtime RAM slot値までは示さない。
- **Round 69は未完了:** `BSRF`／register-indirect `JSR/JMP` のRn dataflow、runtime callback slot、R4生成元が未解決。
- 次は実コードに限定してindirect callのRn生成元とslot writerを追い、runtime RAM dump／register traceが利用できる場合はcallback tableとR4を同時照合する。詳細 [22 §10.21.2](22-global-01070604-store-paths-and-dispatch-followup.md)。


- 追加検証: low listing上のBRAF 158／BSRF 440 siteごとに `0x0010C4B0` 到達に必要な32-bit PC-relative offsetを算出し、隣接word pairを照合。2件の数値一致は双方とも実際のbranch table参照先と不一致。BSRFの固定offset table経路からのcaller evidenceなし。runtime register値は未解決。詳細 [22 §10.21.3](22-global-01070604-store-paths-and-dispatch-followup.md)。


- 高位側38 chunkのBRAF 190／BSRF 1,237 siteも32-bit相対offset候補を調査。低位全listing＋siteを含む最大9 chunk群に一致pairなし。ただしchunk群をまたぐ表は未照合で、runtime Rn生成元は未解決。詳細 [22 §10.21.4](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 69追加確認 — writer gate snapshot照合（2026-12-11）

- manifest内10 snapshotと追加の `baseline-before-part-01.bin` を確認。全11点で `0x0043E23A=00`、`0x0043E23B=00`、`0x0043E1A8=0000`、`0x0043E1D0=00000000`。PART+系列の `0x0042158F` は `00/10/20/30/40/41` と既存値に一致。
- snapshotではE23A=0のためE23A gateだけが不成立。E23B=0とE1A8 bit0 clearは必要条件を満たす。helper return値とsnapshot間の一時状態は未確認。
- `0x0043E23A` は既存履歴とROM listingの照合で、`0x000D0C92` の戻りrecord pointer `+1` byteを `0x000F9F4C` がstoreするstate byteと確認。fieldの意味と `0x3A` の設定条件は未確定。
- 詳細: [22 §10.21.5–10.21.6](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** caller探索の主軸を変更せず、実コードの `JSR/JMP @Rn`／`BSRF` target register dataflowとcallback slot writerを追う。並行して `0x0043E23A` に `0x3A` を供給するmode別record fieldのwriterを特定する。


### Round 69追加調査 — `0x0043E23A=0x3A` の静的生成条件

- `0x000D0C92` mode 5分岐で、`byte[0x0043DFFA]=6` をindexとして `0x001D26FC + 6*12 = 0x001D2744` を選ぶ。
- `0x001D2744` の先頭wordは `0x003A`。return pointer+1を `0x000F9F4C` が `0x0043E23A` に保存するため、mode5/index6で `0x3A` を生成できる。
- **確認済み:** 静的分岐・stride計算・table entry・store経路。
- **未確認:** 実機のmode/index状態、DFF8/DFFAのwriter、上位caller、record fieldの製品上の意味。詳細 [22 §10.21.7](22-global-01070604-store-paths-and-dispatch-followup.md)。
- 次はDFF8/DFFA writerとindirect callerを並行追跡する。R4入力元と `0x0010C4B0` upper callerは未解決。


### Round 69追加調査 — DFFA writerと入力元

- `0x00107196`: parameter code 16のとき `byte[0x00421574]` をDFFAへstore。
- `0x0010893E`: parameter code 16のとき `byte[0x00421C51]` をDFFAへstore。
- `0x000F5E7A`: parameter code 16のとき `byte[0x0042156D]` をDFFAへstore。後続でDFF8=1/DFFA=5ならDFF8=2へ遷移。
- `0x000D4830`: helper return==3でR13=0をDFFAへstoreするreset path。
- 11 snapshotのDFFAは全点0。上記source値も0または4で、index6は未観測。
- 詳細 [22 §10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md)。上位callerは未確定。
- 次はE23Bのwriterと供給元、およびDFF8/DFFA writerの上位callerを追跡する。


### Round 69追加調査 — E23B nonzero path（2026-12-11）

- `0x00109D50` は `0x00109C82` 内でE23Bを0→1へincrementする候補。入口byte=17、`0x0043E194` bit0 set等のlocal gateがある。E23Aを直接条件にしない。
- `0x00111F84` は `long[0x0043E194+4]==0`、`long[0x0043E1A8+8]` が0/0x00010001、helper `0x000B1F6E` return==1でE23B=2。
- `0x00111782` もE23B=2だが、E23A==0x49が前提なのでE23A==0x3Aとは別状態。
- reset/decrement sitesも複数確認。E23Bは固定flagではなくstate byteとして扱う。詳細 [22 §10.21.9](22-global-01070604-store-paths-and-dispatch-followup.md)。
- 次は `0x00109C82`／`0x00111EF8` の上位caller・入力生成元、E23B writerとE23A=0x3A区間の実行順序を調べる。 `0x0010C4B0` caller／R4 sourceも引き続き未解決。


### Round 69追加調査 — E23B writerのdirect caller監査

- `0x00109C82`／`0x00111EF8` の印字address／direct BSR/BRA targetをROM listing `[0x000000,0x174000)` の93 chunkで検索。routine entry行以外の一致なし。
- `[0x174000,0x1F6000)`とregister-indirect／BSRF／callback dispatchは未照合。caller不存在とはしない。
- 詳細 [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md)。上位caller・event inputは未解決。
- 次は `0x0043E194`／`0x0043E198`／`0x0043E1A8` writerと、E1A8 bit0 gateの生成元を追う。


### Round 69追加確認 — DFFA setter source（2026-12-11）

- `0x00107168`: argument code 16で `byte[0x00421574]` を `0x0043DFFA` にstore。
- `0x0010891C`: argument code 16で `byte[0x00421C51]` を `0x0043DFFA` にstore。
- DFF8は独立mode byte。現時点の部分的writer例は0/1のみで、mode5のwriterは未特定。
- 11 snapshotでDFFA/DFF8は全点zero。PART+系列の `0x00421574=04` は採取時点の値であり、writerの実行証拠ではない。
- 詳細 [22 §10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** DFF8=5のstore source、DFF8/DFFA両writerのindirect caller、R4引数コード16の生成経路を追う。



### Round 69追加確認 — DFF state record copier

- helper 0x000FA1C4はR4 base／R5 index（0..20）から4-byte stride recordを読み、DFF8–DFFBへfield単位で適用する。0xFF fieldはskip、DFF8は0xFE以上をskip。
- 固定base callsiteを複数確認したが、今回見たROM table先頭entry群はDFF8=00またはFF skip。mode5を供給する根拠は得ていない。
- 詳細 [22 §10.21.9](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** callerのR5 index生成元と全21 entryを照合し、mode5を含むrecordの有無を確認。indirect caller／R4 sourceおよび0x0010C4B0 caller探索は継続する。



### Round 69追加確認 — 0x000FA1C4固定source table全件scan

- 0x000FA1C4を指す35 literal callsiteを3 chunkで確認。29 fixed base × 21 entry = 609 recordを展開し、DFF8 source byte=05は0件。
- 従って、今回確認した固定ROM source table群はmode5供給元ではない。DFFA側のbyte=05とDFF8を混同しない。
- 詳細 [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** 0x000FA1C4以外のDFF8 writerを直接Store／memory copyに分けて監査。0x0010C4B0のregister-indirect caller探索も独立に継続。



### Round 69追加確認 — 0F帯DFF8 writer

- 0x000F3B14/0x000F3B6A: local R11=1をDFF8へstore。DFFAは0x00421563由来。
- 0x000F5F2E: DFF8==1かつDFFA==5のときDFF8=2へ遷移。
- 0x000F9758/0x000F975A: 0x00421570==0ならDFFA=4、DFF8=1。
- 3経路ともDFF8=5の生成元ではない。詳細 [22 §10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** DFF8=5の直接writer／可変値writerを探す。DFFA=5の供給元も別途追跡する。



### Round 69追加確認 — 10C–10F帯DFF8 writer register def-use

- 多数のDFF8 store siteはlocal prologueでR11/R12/R13/R14を1に初期化した後のstoreであり、値1と確定できた。
- 例: 0x0010C78C、0x0010D7A8/0x0010D7EA/0x0010D874、0x0010DA64、0x0010DD5E/0x0010DD72、0x0010DF42、0x0010E244/0x0010E574/0x0010E61E/0x0010E926、0x0010E9FC/0x0010EA3E、0x0010F2BE/0x0010F35C、0x0010FCA8。
- これらはmode5 writerではない。未判定siteは引き続き保留。詳細 [22 §10.21.12](22-global-01070604-store-paths-and-dispatch-followup.md)。



### Round 69追加確認 — 0x0010C4B0 R4 input

- R4はpointerではなく、下位byte値。calleeは0x0010C4B8でstackへ保存、0x0010C4BCで0x7F maskし、0x0010C4E6でhelperへunsigned byteを渡す。
- gate後に0..127をlongとして0x0043E1D0へstoreする。
- 詳細 [22 §10.21.13](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** R4下位byteを設定する上位caller／register-indirect dispatchを特定する。



### Round 69追加確認 — 16-bit relative offset候補

- 11 RAM snapshotすべてでC4B0、04B0、B0C4の隣接byte一致は0件。
- module-relative callback offset説は未立証。snapshot間のruntime生成や別encodingは未排除。
- 詳細 [22 §10.21.14](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** 0x00137524の入力／returnを調べ、0x0010C4B0が処理するbyte値の意味を絞る。



### Round 69追加確認 — 0x00137524 helper

- 0x00137524はR4をindexとして36-byte stride table 0x0106BE04を参照。
- entry+2 bit6がclearならreturn 16、setなら8-byte field copy後に別statusを返す。
- 0x0010C4B0はreturn !=16をE1D0 Storeの条件にするため、選択entryのbit6 setが必要。
- 詳細 [22 §10.21.15](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** R4 indexを設定するupper caller／register-indirect dispatchのdef-useを特定する。



### Round 69追加確認 — 0x0010C4FA／0x001DCA74

- 0x0010C4FAはR4入力byteをR8/R9に保持し、exitで0x001DCA74と入力byteを0x000FA1C4へtail-callする別routine。
- 0x001DCA74 index0..5はDFF8=00、DFFA=FF。index6..20はFF sentinelで、mode5 entryはなし。
- 0x0010C4B0 callerとは接続していない。詳細 [22 §10.21.16](22-global-01070604-store-paths-and-dispatch-followup.md)。

**次:** 0x000FA1C4へのhelper callsiteを他chunkも含む全ROM範囲へ拡張。0x0010C4B0 indirect caller探索は独立に継続する。


### Round 69追加 — DFFAの直接writer

- `0x00107174` は引数16のとき `byte[0x00421574]` をDFFAへstore。
- `0x0010891C` は引数16のとき `byte[0x00421C51]` をDFFAへstore。
- 次は両routineのcallerと引数16の供給条件、両source globalのwriter、DFF8 mode byteのwriterを追う。詳細 [22 §10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 69追加 — DFF8 writer値の確定

- `0x001084DE` writerはR13=`0x420B0009`の下位byteをstoreするためDFF8=09。mode5 sourceではない。
- `0x0010C790`はR11=1をDFF8へstoreする（`0x0010C526`で設定、storeまで再定義なし）。このroutineは`0x0010C4FA`開始であり、`0x0010C4B0`とは別。
- `0x0010C4B0` のcaller／R4 producer探索を最優先で継続。詳細 [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md)。


### Round 69追加 — DFF8 writer 0x0010C790の値確定

- `0x0010C4FA` routine内で `0x0010C526` がR11=1を設定し、以降0x0010C790まで再定義なし。
- `0x0010C790` はR4==0経路でDFF8=1をstore。0x001084DEはDFF8=9。いずれもmode5 writerではない。
- 次はDFF8=5の別writer探索。ただし最優先は0x0010C4B0 caller/R4 producerの特定。詳細 [22 §10.21.10–10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md)。

### Round 69追加 — 0x00113244 callback dispatchの接続

- `0x001DCE4C` の35-entry／12-byte-stride tableでindex 28のcallbackが `0x00113244`、index 31が `0x001132DE` と確認。
- `0x001124FC` は `byte[0x0043E195]` をselectorとして同tableをdispatchする。`0x001169AC` の `0x001169BC` が直接caller。
- `0x00113244` はE1D0/E1BCをindexとして `0x00137A38` をcall。E1D0 writer `0x0010C4B0` との静的data dependencyは確認できるが、runtime ordering／同一イベント性は未確認。
- 当該35-entry tableに `0x0010C4B0` は含まれない。これは別dispatch／RAM callback slotの可能性を除外しない。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** `0x0043E195` のwriterと `0x001169AC` loopの上位起動元を調べる。`0x0010C4B0` のindirect caller／R4 producer探索は独立して最優先で継続する。


### Round 69追加 — 0x0043E195 selector writer候補

直接store site候補を確認: 0x0010895C=34、0x001091B2=15、0x0010A478=15、0x0010A4CC=15、0x0010AF32=31、0x0010BD6A=33、0x00111142=9。複数siteでE194 bit0をsetしてからE195を書き換える。

次は各writer routineのentry／上位callerと、selectorが0x001124FCに消費される順序を追う。これは0x0010C4B0のcaller証拠ではない。R4 producer／indirect caller探索を並行継続する。詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### Round 69追加 — selector writer候補の拡張

0x00110596=4、0x0011081A=12、0x001108AC=10、0x0011098E=14、0x00110B70=0を追加確認。合計12 store site。現時点の固定値一覧に28はないため、callback index 28の生成元は未発見。全ROM網羅ではなく、computed store／別経路の可能性を残す。次は各routineの上位callerとselector消費順序を追い、並行して0x0010C4B0のindirect caller／R4 producer探索を継続。


### Round 69追加 — 0x10C000-0x10FFFFのselector store探索

0x0043E195への直接storeを14 site追加確認（値29,4,23,23,23,23,23,22,25,22,25,23,4,32）。既確認と合わせ26 site。固定値28は依然未検出だが、対象範囲は全ROMではない。次は残りROM chunkの同形式store探索に加え、writer routineの上位callerを特定する。0x0010C4B0のindirect caller／R4 producerも独立して追跡する。


### Round 69追加 — ROM listing literal横断scan

0x100000–0x17FFFFの32 listing chunkで `0043E194` の明示literalは0件、`0x0010C4B0` を指す明示関数ポインタliteral／直接xrefも未検出。これは文字列検索の範囲に限られ、register-indirect call／RAM callback slot／computed targetを除外しない。次は `JSR @Rn`／`JMP @Rn` のcallsiteからRn def-useとtable／slot loadを追う。selector writer探索と0x0010C4B0 caller探索は別系統として扱う。詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### Round 69追加 — indirect call scan pilot

0x10C000–0x10FFFF chunkで `JSR @Rn`／`JMP @Rn` を256箇所抽出。近傍確認では `0x0010C4E4` がC4B0からhelper `0x00137524` を呼ぶsiteであることを再確認したが、C4B0へのcallerではない。別のR13 indirect callもtarget=C4B0とは確認できていない。次はcallsiteごとにtarget registerのdef-use／table／RAM slotを追う。現時点でcaller特定は未達。詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### Round 69追加 — C4B0 literal再確認

0x108000–0x10BFFF、0x10C000–0x10FFFF、0x110000–0x113FFFの3 chunkで明示literal `= 0010C4B0`／`.word 0010C4B0` は未検出。次はindirect call target registerのtable／RAM slot def-useを追う。literal不在をcaller不在の証拠にはしない。詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### Round 69追加 — indirect-call targetの部分追跡

256件中の代表例でPC-relative literalから固定targetを取得する経路を確認。R11の例では0x0013768E／0x0013762C。いずれもC4B0ではない。全件解析ではないため、次は未解決register・table/RAM経由targetを調査。

### Round 69追加 — R8/R10/R13 target追跡

R8=0x001361D6、R10=0x0013B08A、R13=0x0013AF14の固定target callsite群を確認。これらはC4B0 callerではない。残りのindirect callを引き続き調査。

### Round 69追加 — R9/R12/R14 target確認

対象chunkではR9 indirect call 1件（target 0x000C91F8）、R12/R14 target callなし。C4B0 caller未特定。詳細は23-round69メモ。

### Round 69追加 — 隣接chunkパイロット

0x100000–0x103FFF / 0x110000–0x113FFFで間接callを走査。確認したR12/R13の固定targetは0x000CF3EC、0x000CED52、0x000CF044。いずれもC4B0ではない。0x100C80近辺は未解決。C4B0 caller未特定。

### Round 69追加 — 0x100C80 R13解決

0x100BF4開始関数の0x100C0EでR13=0x000CED52。0x100C80等のJSR @R13はこのtarget。C4B0 callerではない。0x100C32–0x100C3AのBRAF相対分岐テーブルは別系統として調査。

### Round 69追加 — BRAFテーブル解析

0x100C3AのBRAFテーブルを解決: index 0–9 -> 0x100C6C, 0x100C70, 0x100C74, 0x100C7C, 0x100C8A, 0x100CA4, 0x100CB2, 0x100CC0, 0x100CCE, 0x100D2E。10以上は0x100D40。第2テーブル0x100EA0はindex 0–9 -> 0x100EC0, 0x100EC4, 0x100EC8, 0x100ECC, 0x100EDC, 0x100EEC, 0x100EF0, 0x100EF6, 0x101002, 0x101018。C4B0経路は未確認。

### 次の調査追加 — 0x104000–0x107FFF

- [ ] 333箇所のJSR/JMP @Rnを関数単位に整理し、境界をまたぐレジスタ定義も含めてターゲット追跡。
- [ ] 特に冒頭のR12 indirect call群は定義元が前chunkにある可能性があるため、0x103xxx側へ遡る。
- [ ] 明示リテラル不在だけでC4B0経路なしと結論しない。


## 2026-12-12 Round 69 continuation — indirect caller audit

- `0x001DCE4C` 12-byte callback table dispatcher（`0x001124FC`）の `0x0011267A/0x0011269A` を再照合。index 28は `0x00113244`、index 31は `0x001132DE`。35-entry tableに `0x0010C4B0` はないため、このdispatcherはC4B0 caller候補から除外。
- 新規に `0x0043DADC` global callback slotを発見。`0x00116D18/0x00116D64` がslot値をregister-indirect callするが、唯一確認できたliteral writer `0x00042570` の4 caller中、nonzero登録値は `0x000AEF54` のみ。3 callerはzero clear。したがってこのslotの直接targetはC4B0ではない。
- `0x0043DADC` のabsolute literal xrefと `0x00042570` のabsolute literal callerを全126 ROM chunksで監査。6 PART+ snapshotでもslotは全てzero（RAM base 0x00400000を既知byte `0x0042158F` で照合）。
- 追加で `0x0011AABC/0x0011AAC8` のcomputed dispatch table `0x001DDEFC` をdecode。index 0..32のtargetは `0x00117968`～`0x0011AFA4` のROM routinesで、C4B0は含まれない。
- `0x0010C4B0` のcallerとR4 producerは未特定。今回の除外は上記2 dispatcher／callback機構に限り、別のRAM slot、encoded pointer、computed dispatchを否定しない。

詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)

**次:** 他のmemory-derived register-indirect callsite／callback registrationを探索し、targetがC4B0になる経路を特定する。targetが見つかった場合はcall直前のR4生成元と条件を同じCFG pathで追跡する。

- 追加callback slot `0x0043DAD8` も照合。reader `0x000425C8 JSR @R0`、writer wrapper `0x00042562`。全126 chunkで確認した2 callerは `0x000AE4F4`（R4=`0x000AE5FC`）と `0x000AF3C8`（R4=`0x000AF344`）。6 PART+ snapshotのslot値はbig-endian `0x000425DE`（RTS no-op）。このslotも既知targetはC4B0ではない。
- 詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### Round 69追加 — 0x118000–0x11BFFF indirect-call pilot

- chunkから `JSR @Rn`／`JMP @Rn` を487箇所抽出。全件def-use完了ではない。
- `0x00118022` routineのR12/R14 targetは `0x000C7CE6`／`0x000C7C90`。`0x00118106` routineのR12 targetは `0x0011C03C`。確認したcallsiteはC4B0ではない。
- `0x001186E4` routineではR13=`0x00042D94`、R14=`0x00042E5C`。`0x0011879E` のstack loadは該当call pathで実行されず、R13 callのtarget定義ではない。R4はR15（context pointer）。
- 詳細 [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** 0x118000 chunkの未解決indirect callを関数境界・branch path込みで整理し、stack-passed callbackとRAM/table-derived targetを分離する。C4B0 caller／scalar R4 producerは未特定のまま維持。


### Round 69追加 — 0x11C000–0x11FFFF indirect-call pilot

- `JSR/JMP @Rn` 151箇所を抽出。135箇所は直近PC-relative literal targetを確認し、C4B0一致なし。
- 13箇所は単純な100行後方探索でtarget defを得られず、未解決。
- 3箇所（`0x0011EA6E/0x0011EAD4/0x0011EAE0`）は線形上のstack restore誤認をCFGで解消。case branchはrestoreを通らず、R11=`0x000ACC8C`。C4B0ではない。
- 詳細 [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** 未解決13 siteのfunction entry／prologueを追い、stack/table/RAM-derived targetとchunk境界を確認する。C4B0 caller未特定を維持。


### Round 69補足 — 0x11C000 chunkのR11 callsites解決

前項で100行以内の探索では未解決だった13 siteをfunction prologueまで追跡。`0x0011E23E`（R11設定 `0x0011E24C`）と `0x0011E350`（R11設定 `0x0011E360`）の2 routine内のR11 callはすべてtarget `0x000ACC8C`。delay slotのR4は18または19。従って0x11C000–0x11FFFF chunkのpilotでC4B0 targetは確認されていない。詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** 0x11C000 chunkの他のPC-relative indirect call群は今回のtarget抽出結果を保管し、次のchunkへ進む。C4B0 caller未特定を維持。


### Round 69追加 — 0x120000–0x127FFF indirect callback / VBR追跡

- 0x120000 chunkのrecord/descriptor callback候補は既存08-dispatch-stub-registration-followup-history.mdのBC/B8 callback解析と重複するものが中心。重複調査を避ける。
- 0x124000 chunkのR8 callは9箇所。前半4箇所はR8=0x00134FA8。後半5箇所はR8=0x000423E8、R4=20。
- 0x000423E8はVBR+0xFCのlongwordを読み、そのpointerへJMPする。従ってVBR+0xFC実値が0x0010C4B0なら間接callerとなる可能性があるが、現時点では未確認。
- 詳細 [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md)。

**次:** ROM全域のVBR writeと初期化元を追い、VBR+0xFCのruntime pointerを解決する。C4B0 caller／R4 producerは未確定。


### Round 69補足 — VBR+0xFC vector target follow-up

`0x000423E8`は `long[VBR+0xFC]` を読む（MOV #-4後のEXTU.Bによりoffsetは0xFC）。低位vector tableの `0x000000FC` は `0x00040B18`。VBR=0ならそこへdispatchし、handlerはsecondary table index 14から `0x000418A0` を選ぶ（Round72で訂正。`0x000414F0`はindex13）。VBR=0はruntime未確認。Round70で正しいopcode `4n2E/4n27` による全126 chunk VBR write auditを完了し、実行可能と確定したVBR writeは未検出（候補wordの実行性は未確定）。詳細 [25-round69-vbr-fc-vector-followup.md](25-round69-vbr-fc-vector-followup.md)。


### Round 69補足 — VBR vector handlerの二次dispatch

VBR=0の場合の候補pathをさらに追跡。vector slot 0xFC→0x40B18、handler secondary table index 14→0x414F0、0x414F0→0x41BD0。0x41BD0はR13-based state/descriptor arrayを更新し、調査したbody内でC4B0 callなし。VBR=0自体は未確定。詳細 [25-round69-vbr-fc-vector-followup.md](25-round69-vbr-fc-vector-followup.md)。


## Round 69追加進捗（2026-12-12）

- `0x128000-0x12BFFF` のindirect call/jump 125箇所、`0x12C000-0x12FFFF` の135箇所を抽出。
- `0x0012CE30 JSR @R11` はR11=`0x000BE1C0` の固定ROM targetと確定。R4はR14 loop counter由来で、C4B0 callerではない。
- 今回の2 chunkでC4B0 callerは未発見。全siteのCFG-aware def-use完了とは扱わない。
- 詳細・chunk SHA・確認範囲: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** `0x130000-0x133FFF` を同じ手順で監査し、memory/table/RAM-derived target候補を優先して追う。C4B0 targetが確定するまでR4 producerを推測しない。


## Round 69追加進捗 — memory-derived callback候補（2026-12-12）

- `0x00130B46 JSR @R1` は `0x001F5584 + 4*R9` のROM pointer tableを介するmemory-derived callback。
- tableの確認済み7-entryは `0x00132A16`、`0x00132A20`、`0x00130A86`、`0x00130A50`、`0x001309E2`、`0x001309CE`、`0x00130998`。C4B0は含まれない。
- call時R4は `0x00428D64 + index*0x134` のrecord pointerで、C4B0のscalar byte入力とは異なる。上位callerとR9範囲は未確認。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** `0x138000-0x13FFFF` の残るmemory-derived callsiteをCFG-awareに解決し、次に `0x140000-0x143FFF` を監査する。


## Round 69追加進捗 — RAM callback table照合（2026-12-12）

- `0x00142950/0x00142A08/0x00142A84/0x00142B00/0x00142B90` はRAM table `0x0043FDD8+R12` 経由のindirect call。R4=R13はstack buffer pointer。
- `0x00142CF8/0x00142D18` は `0x0043FDEC+R0` 経由のindirect call。R4=R13はstack buffer pointer。
- 6つのPART snapshotで `0x0043FDD8-0x0043FDFC` の10 longwordは全て0。snapshot時点限定の観測であり、runtime tableの不在を一般化しない。
- `0x00145524` はcopy routine内の16-entry jump table。C4B0 targetではない。
- `0x00130ADC/0x001F5584` はRound 09既存課題の再照合。新規caller扱いしない。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

**次:** `0x148000-0x14BFFF` 以降のindirect callを抽出し、R4がscalarとなるmemory/table-derived callsiteを優先する。


## Round 69最優先候補 — 0x00148724（2026-12-12）

- `0x00148724 JSR @R0` はR0=`long[R14+12]`、R5=`long[R14+4]`、R4=delay slotの`MOV.B @R11+,R4`。
- R4 byte、R5 buffer pointerのargument shapeがC4B0と一致。signature-compatibleな最優先候補だが、target R0がC4B0である証拠は未取得。
- 次はR6 objectのproducerとobject+12 writer、object+4 buffer pointerのproducerを追う。C4B0確定まで断定しない。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


## Round 69候補の静的pointer検証（2026-12-12）

- 全126 ROM chunksでbig-endian adjacent word pair `0010 C4B0` と `0014 86EC` を検索、いずれも0件。
- 10 RAM snapshots全byte offsetで32-bit value `0x0010C4B0`／`0x001486EC` を検索、いずれも0件。
- `0x00148724` はsignature-compatibleだが、target R0とR6 object producer、object+12 writerは未解決。C4B0 callerと断定しない。
- 次はdynamic registration／table pathとobject+12、+4のproducerを追う。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


## Round 69最優先 — 0x00154108 / callback registration（2026-12-12）

- `0x00154108 JSR @R3` は `R3=long[0x01079CF0]`、R4=`byte[@R14+]`（R14=`0x01079CCD`）、R5=R13（R13=`0x01079A25`）で呼び出す。R13は各回20 byte進む。
- `0x01079CF0` は `0x00152848` でzero初期化。
- setter chain: `0x0015251C → 0x00153AEA → 0x001540BA`。最後のRTS delay slot `0x001540BE MOV.L R4,@R2` がcaller R4を `[0x01079CF0]` に保存。
- setterのcallerとR4の実値は未解決。C4B0のR4 byte / R5 output-buffer signatureと強く一致するが、登録値がC4B0である証拠はまだない。
- 次は `0x0015251C` のexternal/API caller、またはruntime `0x01079CF0` 値を確認する。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


## Round 69 — callback R4 byte producer（2026-12-12）

- `0x0015405A` is the append/reset routine entry (`0x0015405C` is its first prologue instruction): nonzero entry R4 appends caller R5 byte to `0x01079CCD + count`, then increments count at `0x01079CEF`; zero entry R4 resets count. Count is capped at 34.
- `0x00154108` later loads that byte into callback R4 via `MOV.B @R14+,R4`.
- Thus callback R4 immediate producer is known: external append caller R5 → `0x0015405A` → input buffer → `0x00154108` R4. The external append caller remains unknown.
- Callback target R3 is separately set through `0x0015251C→0x00153AEA→0x001540BA`; setter caller R4 remains unknown.
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


## Round 69 — index 28 / E195 audit（2026-12-12）

- New event-code-28 producers: `0x0011214E` and `0x001121E2` have conditional paths that set R4=28 and tail-jump to `0x000C91F8`. That routine updates event bitmaps `0x0043DE44/DE40` and stores payload at `0x00421094 + 4*28 = 0x00421104`. This is event-code 28, not proven to be selector E195.
- Event consumer `0x000CDD94` reads `0x0043DE3C` and the payload table, then dispatches via `0x000C93B0`; event 28 reaches `0x000C97D4`. No E195 write found in this path.
- Index-28 selector record: `0x001DCF9C` (+0=`0x00113244`, +4=`0x001121E2`, +8=`0x01000000`). Dispatcher calls pre-handler `0x00115BD2`, primary callback `0x00113244`, then post-handler `0x00115BF0` when selector=28 and final state gates pass.
- Final gates: E194 bit0 clear, E196=0, E195<35; additional preflight uses `0x0103F7D4`, hardware word `0x00008380` bit8, and flags at `0x0043E236`.
- All 10 supplied snapshots show E194=0 and E195=0. Expanded full-ROM reference scan found more readers/adjacent state updates but no new E195=28 store. Actual E195 writer remains unresolved.
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


## Round 69 — C4B0 → E1D0 confirmed Store（2026-12-12）

- `0x0010C4B0` masks incoming R4 to 7 bits. If `byte[0043E23A]=58`, `byte[0043E23B]=0`, and `(word[0043E1A8]&1)==0`, it calls `0x00137524` with R5=SP+4 local buffer. If return !=16, it stores R14 to `[0x0043E1D0]` at `0x0010C4F0`.
- C4B0 ignores incoming R5; the helper's 8-byte output is local. Corrected previous note that treated caller R5 as the helper destination.
- `0x00113244` reads `long[0043E1D0]` into R4 and `long[0043E1BC]` into R5, then calls `0x00137A38`. Thus the static data dependency C4B0→E1D0→113244→137A38 is confirmed; execution ordering still depends on selector E195=28 and dispatcher gates.
- Candidate indirect callers: `0x00154108` (registered callback slot, R4 byte from 15405C input buffer) and `0x00148724` (object+12 callback, R4 byte from caller input buffer). Actual target registration remains unknown.
- Snapshots show E1D0=0 and E1BC=0 in all ten captured states.
- 詳細: [23 Round 69](23-round69-10c4b0-caller-recheck.md)。

- Gate polarity recheck: SH-2 `TST #1,R0; BF` means E1A8 bit0 must be **clear** for the C4B0 Store path. The earlier “set” wording was incorrect and is superseded.

- R4 provenance for candidate callback path: external input byte is appended by `0x0015405A` (incoming R5) to `0x01079CCD`; `0x00154108` reads each byte into R4 and calls `long[0x01079CF0]`. Setter: `0x0015251C→0x00153AEA→0x001540BA` stores setter-entry R4 unchanged; the caller and R4 source are unknown. No direct literal xref to `0x0015251C` was found in all 126 ROM chunks; no split-halfword pair or direct BSR target was found either.


## Round 69追加調査 — callback invoker caller監査（2026-12-12）

- `0x001540E4`のstatic callerは`0x00153314`、`0x00153A06`、`0x00154738`。各caller routineは`0x00153274`、`0x0015351A`、`0x00154688`。
- `0x001540E4`は`long[0x01079CF0]`をcallback targetとして読み、input buffer `0x01079CCD`のbyteをR4、output cursor `0x01079A25`（20-byte stride）をR5としてcallbackを呼ぶ。count `0x01079CEF`は処理後zeroへ戻る。
- setter chain `0x0015251C→0x00153AEA→0x001540BA`はR4を変更せず、`0x001540BE`のRTS delay slotで`[0x01079CF0]`へstoreする。setter caller／登録値は未解決。
- append/reset routineのentryは`0x0015405A`。`0x0015405C`はprologue先頭命令。static callsiteは8箇所（6 literal-load＋2 direct BSR）、caller routineは7個。上位callerとR5 byte sourceは未解決。
- 対象ROM listing `[0x100000,0x180000)`の32 chunkで`0x001540E4`のliteral referenceは3箇所。`0x0015251C`への明示literal／split-halfword pairは未検出。これはindirect／RAM registrationを否定しない。
- C4B0は引数形の合うcallback候補に留まる。`0x01079CF0`の実値が得られるまでcaller確定としない。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

## Round 69追加調査 — append/reset caller全件再照合（2026-12-12）

- `0x0015405A`へのliteral-load callsiteは6箇所：`0x001532CA`／`0x0015330E`／`0x0015353C`／`0x001546B6`／`0x00154D84`／`0x00154E38`。
- direct BSR callsiteは2箇所：`0x00154260`（caller `0x00154204`）と`0x00154380`（caller `0x00154304`）。どちらもentry R4由来のR13に6を加えてR4へ渡す。R5はrecord `+0x2C` wordが3かどうかでそれぞれ2/0、3/1に分岐する。
- 追加2 direct BSRを含め、合計8 callsite／7 caller routine。`0x00154D84`（R5=4）と`0x00154E38`（tail JMP、R5=5）はhelperがR4をclobberし得るため、append/resetの実際の分岐は未解決。
- 全126 ROM chunkで`0x0015251C` literal／`0015 251C` pair／direct BSRを未検出。setterのcallerはdynamic registration等のruntime経路に残る。
- slot lifecycle: `0x001514B8`→`0x001526D0`→`0x00152836`→`[0x01079CF0]=0` (`0x00152848`) のclear pathを確認。setter store `0x001540BE`、invoker read `0x001540EE`とは別段階。`0x001514B4`上位callerとclear後のsetter実行順序は未解決。
- 詳細と各callsiteのR4/R5は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

## Round 69追加追跡 — R4 provenance refinement（2026-12-12）

- `0x0015351A` callers `0x00152030`／`0x00152092` のR4は `0x00153ADA→0x00155ED4` 経由で `0x0107A010`。155ED4はglobal内容でなくアドレスliteralを返す。15351Aはそれを `long[long[0x0107A00C]+4]` にStoreし、初期化後は `long[0x0107A014]=0x0107A010`。state pointer設定でありC4B0 callback targetの証拠ではない。
- `0x00153274` caller `0x0015195A` のR4はstack localからの `0x010781CC`、R5は上位caller由来。
- `0x00154688` callersは `0x001524F6`／`0x00152504` とtail-JMP stub `0x0015342A`。154688は15405AをR4=R5=0でresetし、1540E4を呼ぶ。
- `0x00153274` caller entry `0x00151940`を確認。callsite `0x0015195A`でR4=`0x010781CC`、R5=entry caller由来を渡す。`0x00151940`のupper callerとR5 sourceは未解決。
- `0x0015251C` のliteral xrefと誤認しかけた `0x0015234A` commentは、[15251C]にある命令word `D32C432B` の表示でありpointer値ではない。exact `0015 251C` pairは `[0,0x100000)` でも未検出。既存監査の `[0x100000,0x180000)` と合わせ、static referenceは未発見。
- `0x001540BA` のRTS delay slot `0x001540BE` がslot `[0x01079CF0]` へ保存するのはincoming R4。object+4からロードしたR0ではない。
- 次は `0x0015251C` callerのdynamic R4 source／slot writer lifecycleを追う。詳細は23-round69 memo。


## Round 69 — RAM snapshot pointer audit（2026-12-12）

- 11保存RAM画像（baseline 2、PART+ 5、boot 1、play 3）の全byte offsetでBE32検索。`0x0015251C`、`0x001540BA`、`0x0010C4B0`はいずれも0 hit。
- 画像は`0x00420000`基点の256 KiB範囲で、`0x01079CF0` callback slotを含まない。したがってruntime slot値の確認には使えない。
- 次はsetter callerのdynamic registration元、またはslotを含む`0x0107xxxx` RAM captureを得る経路を追う。詳細は23-round69 memo。


## Round 69 — 1486EC descriptor writer type check（2026-12-12）

- `0x0010244E`／`0x001031B2`は16 descriptor（base `0x0043E604..0x0043E85C`, stride `0x28`）の`+12`に`0x00102488..0x00102500` flag-clear handlerを設定。
- descriptor `+4`は`0x000CEE76`戻り値`0x0043E098`のlow byte `0x98`、`+8`はbyte state。`0x001486EC`が使うbuffer pointer/offset/callback objectとは`+4`の意味が一致しない。
- `0x0010244E`側R9、`0x001031B2`側R8はいずれも`0x000CEE76`で、1486ECではない。literal pool中の見かけ上の`MOV.L Rn,@(12,Rm)`を実Storeと誤認しない。
- このdescriptor familyは1486EC object writer候補から除外。R6 object producerと同型の+12 writerは未解決。
- 詳細は23-round69 memo。次は+4が実際にbuffer pointerとなるwriterとR6 provenanceを追う。


## Round 70追補 — callback input byteのrecord-field producer上位経路（2026-12-12）

- `0x001541CC→0x00154204→0x00154260` は `0x001543B0` のreturn pointerをrecord baseとして使い、`word[record+0x2C]` が3ならbyte 2、そうでなければbyte 0を `0x0015405A` へ渡す。record pointerがnonzeroの経路に限る。
- `0x001542CA→0x00154304→0x00154380` は `0x00154628` のreturn pointerをrecord baseとして使い、同じfieldが3ならbyte 3、そうでなければbyte 1を渡す。record pointerがnonzeroの経路に限る。
- 両系統のrecord table baseは `0x010787FE`、strideは46 bytes、entry数は最大50。offset `+0x2C` は16-bit field。field値3の製品上の意味は未確定。
- `0x00154F00` はliteral pointer経由で `0x001542B0` と `0x0015412E` をindirect callする。従って `0x0015412E` のROM内callerは確認できたが、`0x00154F00` の上位callerと引数起点は未解決。
- これはcallback input byte生成経路であり、setter `0x0015251C` の登録R4とは別dataflow。C4B0登録を示すものではない。

詳細: [25-round70-callback-registration-and-object-path.md §13](25-round70-callback-registration-and-object-path.md)。


Round 70追補: lower ROM `0x000000–0x07FFFF` の32個の0x4000-byte listing chunkを追加走査。setter trampoline `0x0015251C/0x00153AEA/0x001540BA`、clear helper `0x001514B4`、C4B0 `0x0010C4B0` のaddress文字列と隣接halfword pair（`0015/251C`、`0010/C4B0`）は全chunkで未検出。computed/indirect/RAM dispatchは対象外であり、caller不存在の証明ではない（[25 §16](25-round70-callback-registration-and-object-path.md)）。


Round 70追補: ROM vector table相当領域で `0x0000FC:0004` / `0x0000FE:0B18` を確認。従ってVBR=0なら `long[VBR+0xFC]=0x00040B18`。0x40B18はhandler-like code entry。VBR=0時のVBR dispatch routeはC4B0を指さないが、実機VBR値は未確認のため条件付き結果に留める（[25 §17](25-round70-callback-registration-and-object-path.md)）。


Round 70追補: boot path `0x040100` はSRを設定し、初期化routine群の後 `0x00040C5C` へjumpする。RAM clear／ROM table copyも確認したが、この範囲にVBR writeはない。`0x00040B18` は `0x00040770` のstateを参照し、R8値に応じてROM tableからindirect dispatchするdispatcher-like entry。VBR=0時のconditional targetという§17の結論は維持し、実機VBR値は未確定（[25 §18](25-round70-callback-registration-and-object-path.md)）。


## Round 70更新 — SH7043 VBR reset仕様の確認（2026-12-12）

- Renesas SH7040–SH7045 Hardware Manual §5.2.1により、power-on resetでVBR=0。§5.2.2ではmanual resetも同様に扱う。
- 同manual §5.1.3 Table 5.3でvector offset 0xFCはvector #63（Trap instruction / user vector）。Table 5.4は通常exceptionのvector addressをVBR+offsetと定義。
- 0x000423E8はR0=0xFCを生成してVBR+0xFCを読み、targetへjumpする。ROM vector値は0x00040B18。
- 全126 ROM chunkの正しいVBR write opcode auditで実行可能なVBR writeは未確認。startup 0x040100–0x0401A0にもVBR writeなし。標準reset boot後のVBR=0は強く支持され、0x423E8のtargetは0x40B18と判断できる。ROM外runtime overwriteは未確認。
- 0x40B18はvector #63 handlerのentryであり、その内部の下流dispatchにC4B0が含まれるかは未解決。次はR8=0xFC経路とstack/register frameを解析する（[25 §19](25-round70-callback-registration-and-object-path.md)）。


## Round 70更新 — vector #63 handler selectorの訂正とtable dispatch（2026-12-12）

- `0x423E8` wrapperはR0=0xFCでVBR+0xFCを読むが、jump直前の `0x423F8 MOV.W` がR0を0xFEF1へ上書きする。handler entry時R0/R8は0xFFFFFEF1であり、0xFCではない。
- `0x40B18` のtable selectorは `0xFEFF - 0xFEF1 = 0x0E`。table `0x40664` entry 14（`0x4069C`）は `0x000418A0`。
- `0x418A0` は `0x41A44` を呼び、R13+0x58のstate値を検査。その後のR4/R12/R13依存state logicとC4B0の接続は未確認。
- §19末尾の「R8=0xFC経路」は撤回。正しい次工程はR4/R12/R13の入力由来とstate field writerの追跡（[25 §20](25-round70-callback-registration-and-object-path.md)）。


Round 70追加: vector #63 pathのR13=0x40770、R12=long[0x407A4]=0xFFFFF170。handlerはR12+9/+10をbyte readし、long[R12]のpointer+0x0Cへstack pointerを書き込む。下流`0x41A44`はlong[0x407C8]=long[0xFFFFF27C]を読む。MMIO register名／用途は未照合。既知callsiteからR4=20、R0/R8 selector=0xFFFFFEF1で`0x418A0`へ到達（[25 §21](25-round70-callback-registration-and-object-path.md)）。


Round 70訂正（Renesas SH7043 manual §9）: `0xFFFFF170`／`0xFFFFF27C`は周辺MMIO registerではなく、cache address array `0xFFFFF000–0xFFFFF3FF`内のaddress。cache未使用時はこのarrayをon-chip RAMとして利用可能。ROMの`0x4220C–0x42216`は`0xFFFFF170`をfield付きRAM structureとして初期化し、`0x4221C`は+8をpollする。§21のMMIO分類を撤回し、§22で訂正。power-on reset CCR=0だがmanual reset/standbyではCCR保持。CCR `0xFFFF8740`のROM writerとruntime enable stateは未監査。詳細: [25 §22](25-round70-callback-registration-and-object-path.md)。


Round 70追加確認: ROM table `0x40770`の+0x34は`0xFFFFF170`、+0x58は`0xFFFFF27C`。前者は`0x4220C–0x42216`でfield初期化され、`0x4221C–0x42222`でpollされるRAM structure。後者は`0x41A44`が`0xFFFFFFFF` sentinel checkするRAM fieldとして使われる。cache address array RAM overlayの解釈を補強するが、F27Cのwriter／意味は未特定。


Round 70 CCR audit status: Renesas manualのCCR address `0xFFFF8740`について、ROM listing `0x000000–0x17FFFF`の96 chunkをliteral／隣接halfword pair scanし、hitなし。残り`0x180000–0x1F5FFF`の30 chunkは未走査。computed address／RAM codeは対象外のため「CCR writerなし」とは未確定。cache-array RAM overlay accessの間はcache disabledが必要。runtime CCR stateは引き続き要確認（[25 §22.E](25-round70-callback-registration-and-object-path.md)）。


## Round 71 — setter R4とVBR dispatchの分離（2026-12-13）

- `0x0015251C → 0x00153AEA → 0x001540BA` はR4を変更せず、`0x001540BE` delay slotで `[0x01079CF0]=R4` を保存する。setter callerとentry R4の生成元／実値は未確認。
- `0x0015234A` は `0x0015251C` のアドレスをfunction pointerとして読む命令ではなく、同位置の命令word `0xD32C432B` をR8へloadする。
- RAM callbackは `long[0x01079CF0]` をtarget sourceとし、VBR dispatcher `0x000423E8` は `long[VBR+0xFC]` をtarget sourceとする。indirection sourceが異なるため、同じ登録機構と扱わない。
- VBR dispatch callsite 5箇所のR4=20は確認済みだが、vector targetは未取得。R4形の互換性だけでは `0x0010C4B0` callerと確定できない。
- Round 70のROM全域xref結果は再利用し、Round 71では同一xref scanを再実行していない。
- 詳細根拠: [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md)。


## Round 74追補 — return gate flag条件の再確認（2026-12-13）

- byte[0xFFFFF17A]の判定極性をlistingで再確認。==1がcallback path、1以外がcallback skip／context restore側。0x00041D5Eと0x00041E30の2判定はphaseが異なるため分けて扱う。
- default startupは0x00041EA4でflag=0を設定し、descriptor +104/+108のsentinelによりflag=1 setupへ進まない。default +100 callback targetも0xFFFFFFFF。
- 次の最優先: 実機captureでVBR、long[VBR+0xFC]、byte[0xFFFFF178]、byte[0xFFFFF17A]、descriptor target（defaultならlong[0x000407D4]相当）、context status wordを同時取得し、どのgateを通ったか照合する。default以外のdescriptorを使う場合はdescriptor baseも記録する。
- 静的listingの再走査は不要。既存Round 72/74の命令根拠を使い、runtime stateの欠落を埋める。
- 詳細: [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) §9。
 

## Round 75 — VBR context+8 gate（2026-12-13）

- Round 74で確定したbyte[0xFFFFF17A]==1 callback gateの前段にあるbyte[0xFFFFF178]を追跡する。
- 確認済み: startup 0x41EA2が+8=0、0x41EA8が+9=1、0x41EACが+11=0を設定。helper 0x41BD0はR2=long[context+0]（node/state object pointer）を受け、R2+11 byteをindexとしてstatus bit 0x10条件下でrecord/listを更新し、R4<=word[context+6]の条件で+8=1をstoreする。
- return dispatcher 0x41D24は+8を最初に検査し、nonzeroならclearしてrecord/context selectionを進め、その後+10 callback gateを判定。0x41E22も+8==1を検査する。
- helper R2+11をcontext+11と混同しない。word[context+8]のlow nibble（byte+9側）とbyte[context+8]（+8 gate）は別々に扱う。word readとbyte readを混同しない。
- 次の最優先: 0x41BD0 callerのR2/R4由来、status bit 0x10のwriter、descriptor +28/+40/+56/+60/+64/+84/+88/+92の配列構造とwriterを追跡。
- 詳細: [30-round75-vbr-context-plus8-gate.md](30-round75-vbr-context-plus8-gate.md)。


## Round 76 — node status wordとshared record helper（2026-12-13）

- **重要訂正:** handler 0x418CCが読むstatus wordはword[long[0xFFFFF170]+8]。word[0xFFFFF178]ではない。0xFFFFF178はreturn dispatcherがbyteで読む別のcontext gate。
- 0x41BD0はROM内6 callsite（0x40E06、0x40F24、0x41518、0x417DE、0x4186A、0x418EC）を持つshared helper。VBR handler専用ではない。
- 0x42010も6 callsite（0x40F30、0x410C2、0x41222、0x412B0、0x41358、0x4167A）を持ち、条件付きでcontext byte 0xFFFFF178を1にする。従って+8 gate writerは少なくとも二つ。
- VBR handlerの0x41BD0 call条件: word[long[context+0]+8] low nibble==0、R4!=0、同status word bit 0x10 set。
- 次の最優先: node status word bit 0x10をsetするwriterと上位callerの特定。続いて0x42010 callerのR2/R4 provenance、+8 gate clear path、descriptor +56/+60/+64 layoutを追う。
- 詳細: [31-round76-node-status-and-shared-record-helpers.md](31-round76-node-status-and-shared-record-helpers.md)。


## Round 77 — node status bit 0x0010 writer候補

- 0x040000–0x043FFF listing内でword[object+8]へ0x0010をORする5箇所を確認: 0x410BC、0x4121C、0x412AA、0x41354、0x41674。すべて0x42010 callに続く。
- 0x410BC/0x4121C/0x412AA/0x41674はmask 0x8040を検査。0x41354はmask 0x8000を検査。
- これは当該chunkの結果でありROM全域の完全一覧ではない。
- 次は残りROM listingで同じstatus writer patternを探し、0x42010 callerのR2/R1/R4 provenanceとobject identityを追う。
- 詳細: [32-round77-node-status-bit10-writers.md](32-round77-node-status-bit10-writers.md)。


## Round 78 — original target 0xFFFFF17A

- 0xFFFFF17A is context+10, distinct from context+8 (0xFFFFF178) and context+9 (0xFFFFF179).
- Return dispatcher 0x041D24 first checks context+8 at 0x041D28; after consuming it, checks context+10 at 0x041D5E. If +10==0 it restores registers and executes RTE; if +10==1 it diverts to callback/continuation processing instead of direct RTE.
- Confirmed +10 readers: 0x040AAA, 0x040B52, 0x041D5E, 0x041E30, 0x0421C8. Confirmed set: 0x041E88 writes 1. Reset: 0x041EA4 writes 0.
- The set occurs after construction/linking of an associated stack/context structure. Exact semantic label (nested-interrupt guard vs broader continuation mode) remains unproven.
- Detailed analysis: [33-round78-context-plus10-return-mode.md](33-round78-context-plus10-return-mode.md).
- Caller chain follow-up: 0x040C9C directly calls 0x041E50 with R12 holding the 0xFFFFF170 context pointer. The surrounding setup then writes context+9=1 at 0x040CBC and jumps to 0x041D24. This ties the +10 set to a broader initialization/setup path; exact external trigger remains open.


## Round 79 — alternate return callback slot

- Return dispatcher alternate path loads callback from [R13+100] at 0x041DA4 and calls it; R1 carries operation selector 2 or 3. Same shared slot is used by service paths with R1=1 (0x040AF8, 0x040BEA), R1=4 (0x041E3C), and R1=2 (0x0421F8).
- With R13=0x00040770, static slot address is 0x000407D4 and contains 0xFFFFFFFF. No direct `MOV.L Rn,@(100,R13)` writer found in the 0x040000–0x043FFF listing chunk. Runtime installation remains unknown.
- 0x041E50 links/initializes an object using system-table offsets +104/+108, allocates a 36-byte structure, then sets context+10 at 0x041E88. Object semantic role unresolved.
- Detail: [34-round79-alternate-return-callback-slot.md](34-round79-alternate-return-callback-slot.md).


## Round 80 — system-table map for 0xFFFFF1B4 / 0xFFFFF27C

- System table base 0x40770 +64 points to 0xFFFFF1B4; VBR return dispatcher selects a record with 20-byte stride and reads record+12 as saved stack/frame pointer.
- System table +88 points to 0xFFFFF27C; initializer 0x041E94 treats it as 8-byte entries, clears longwords at entry+0 and entry+4, count from system-table+18.
- 0x041E94 is central RAM initializer; it also initializes +56 (0xFFFFF17C), +64 (0xFFFFF1B4), +68 (0xFFFFF288), +72 (0xFFFFF240), +76 (0xFFFFF258), +84 (0xFFFFF26C), +88 (0xFFFFF27C) pointer targets.
- Field semantics and writers after initialization remain open. Do not assume these are same object family as node status objects.
- Detail: [35-round80-system-table-record-list-layout.md](35-round80-system-table-record-list-layout.md).


## Round 81 correction and next priority

- Round 80's +88 interpretation is superseded: +88 -> 0xFFFFF27C is a state structure (at least 20 bytes accessed; total size unknown); +92 is a separate optional pointer to a count(+18) 8-byte-entry array (static sentinel 0xFFFFFFFF).
- 0xFFFFF1B4 record+16 is decremented at 0x041652. On zero, 0x041C64 transfers selector/counter fields between the 20-byte record array and the +88 state object. Zero selectors choose the state object; nonzero selectors choose records.
- Next: find runtime writer for system-table+92; trace producers of record+0/+2/+16 and source of count +18.
- Detail: [36-round81-vbr-record-counter-and-state-object.md](36-round81-vbr-record-counter-and-state-object.md).


## Round 81 refinement

- Do not call 0xFFFFF27C a 12-byte structure of known total size: initializer clears fields through +10, but 0x041C64 accesses longword +16. Total extent unknown; +12/+14 semantics unknown.
- 0x041CC4 clears a longword at source record+0, therefore clearing both selector halfwords +0/+2.
- No direct R13-relative store to system-table+92 was found in the 0x040000–0x043FFF chunk; computed/indirect paths and other regions remain open.


## Round 82 — record+12 saved stack pointer writer chain

- record+12 is written with R15 at 0x040AE8, 0x040B66, and 0x0414C4. In each path, R0 is loaded from long[context+0], so the destination is the currently selected 20-byte record in 0xFFFFF1B4.
- Each path then sets context+9=1 and transfers to the common return dispatcher 0x041D24. Dispatcher 0x041D5C reads record+12 into R15 before restoring registers/continuing.
- These are confirmed writer sites in the 0x040000–0x043FFF chunk; they establish the runtime lifecycle of record+12 as saved stack pointer.
- Detail: [37-round82-record-stack-pointer-writers.md](37-round82-record-stack-pointer-writers.md).


## Round 83 — compare record+12 writer entry conditions

- Paths A/B (0x040A70→0x040AE8 and 0x040B24→0x040B66) both first test context+10 callback mode, saved-status mask 0xF0, and context+9. Their alternate branches differ and must not be collapsed into one vector identity.
- Path C (0x041430→0x0414C4) uses a different sequence: saved-status checks, context+9, context+8, then context+4; it sets context+9=1 before conditionally saving R15.
- Preserve distinction: +8=0xFFFFF178, +9=0xFFFFF179, +10=0xFFFFF17A.
- Detail: [38-round83-record-save-path-comparison.md](38-round83-record-save-path-comparison.md).


## Round 84 — context byte inventory

- +8 (0xFFFFF178): pending-work/dispatch gate; read by 0x041D28/0x041E22/0x042070/0x04221E; set by 0x041C46/0x04207E; cleared by 0x041D30/0x041DBA/0x041EA2/0x04220E.
- +9 (0xFFFFF179): entry/dispatch state byte; read by entry paths 0x040ADC/0x040B5E/0x041452; set by 0x040AEC/0x040B6A/0x040CBC/0x040E9A/0x0414BA/0x041EA8; cleared by 0x040D24/0x041D5A/0x042210.
- +10 (0xFFFFF17A): callback/continuation mode selector; set by 0x041E88 and cleared by 0x041EA4; readers include 0x040AAA/0x040B52/0x041D5E/0x041E30/0x0421C8.
- Wider R12-relative hits are not attributed to this context without proof that R12=0xFFFFF170.
- Detail: [39-round84-context-byte-access-inventory.md](39-round84-context-byte-access-inventory.md).


## Round 85 — context+8 producers and context+6

- Helper 0x041BD0 sets context+8=1 at 0x041C46 when node index R4 is not above context+6; if descriptor word is zero it also sets context+6=-1.
- Helper 0x042010 sets context+8=1 at 0x04207E and stores current node index R4 into context+6 when R4 is below the current context+6 limit. Existing +8 suppresses repeat update except when context+6 is -1.
- Thus +8 is tied to node-index processing and context+6, not an unqualified boolean. Exact context+6 semantics remain open.
- Detail: [40-round85-pending-work-gate-producers.md](40-round85-pending-work-gate-producers.md).


## Round 86 — context+6 dispatch selector

- Dispatcher 0x041D32 reads context+6; -1 branches to no-selector handling, otherwise it indexes the system-table+60 table (one-based index), reads the mapped record index, then selects a 20-byte record from system-table+64 and installs it at context+0.
- 0x041E2A writes a value computed from the pending-vector bitmap scan into context+6. 0x041C50 may set it to -1; initialization 0x041E9E and reset 0x042216 also set -1; 0x041DC2 resets it to -1 after dispatch.
- 0x042082 can write a node index into context+6. Thus best current label is dispatch selector/index with -1 sentinel; precise domain/range still needs confirmation.
- Detail: [41-round86-context-plus6-dispatch-selector.md](41-round86-context-plus6-dispatch-selector.md).


## Round 87 — system-table+60 selector map layout

- System-table+60 points to 0xFFFFF19C. Initializer 0x041EC8–0x041EDA uses system-table+6 as entry count and clears two halfwords per entry, advancing 4 bytes.
- Each map entry is 4 bytes: word+0 and word+2. Dispatcher 0x041D42 reads word+0 as the mapped record index; helpers 0x041BD0/0x042010 read and update both fields.
- Keep distinct: context+6 is the selector index into this map; system-table+6 is the map's entry count.
- Detail: [42-round87-selector-map-entry-layout.md](42-round87-selector-map-entry-layout.md).


## Round 88 — bitmap producers and selector-domain discrepancy

- Helpers 0x042010 and 0x041BD0 set/clear bits in system-table+56 target 0xFFFFF17C. They derive byte offset from node byte+11 >>3 and bit mask from index &7; set masks are 80/40/20/10/08/04/02/01, clear masks are 7F/BF/DF/EF/F7/FB/FD/FE.
- 0x041DCE–0x041E2A scans this bitmap and stores computed R10 in context+6. The scan loop uses bound 0xE0 and 32-bit steps; it can inspect seven longwords (offsets 0..24), while initializer clears eight longwords (0..28).
- **Unresolved mismatch:** static system-table+6 at 0x40776 is 6, and initializer 0x041EC4–0x041EDA clears six 4-byte entries at 0xFFFFF19C. Yet bitmap scan computes selector values in a much larger range (starting at 32); dispatcher uses context+6-1 to index this same +60 table. Do not assume the bitmap result and six-entry map index are reconciled until runtime patching/relocation or the scan path is fully explained.
- Detail: [43-round88-bitmap-and-selector-domain.md](43-round88-bitmap-and-selector-domain.md).


## Round 89 — bitmap scanner domain and R13 provenance (2026-12-13)

Source: `pikachu364/S-MU2000-private-data`, branch `data/split-rom-dump-0x4000`, listing `ram-dumps/chunks-0x4000-0x00000000-0x00080000/0x040000-0x043FFF.txt`, blob SHA `7c5a4f43c8a279cf7466f9462821438d64b96034`.

### Confirmed
- **Round 88 correction:** the scanner reads all eight initialized bitmap longwords. At 0x041DCC it branches to 0x041DD6 with the delay-slot initialization R10=0; the first read is bitmap+0. After a zero longword, 0x041DDA branches to 0x041DD0, increments R10 by 32, and 0x041DD2 tests 0xE0 >= R10. Equality is accepted, so reads occur for R10=0,32,64,96,128,160,192,224 (bitmap offsets 0,4,...,28). It exits only after R10 becomes 256.
- The 0x041DDC–0x041E1C decision tree maps the most-significant set bit of each longword to an MSB-first bit index: 0x80000000 -> 0, 0x40000000 -> 1, ..., 0x00000001 -> 31. Combined with the 32-step longword base, scanner output spans 0..255 and corresponds to the same bit numbering used by the producer mask table.
- **R13 provenance is confirmed at the relevant setup paths:** 0x040C5C loads R13 from literal 0x00040770 before calling initializer 0x041E94 at 0x040C84. The same setup reloads R13=0x00040770 at 0x040CAE before dispatch to 0x041D24. Other observed dispatcher entry paths also load 0x00040770 into R13 (including 0x040AA6, 0x040B4E/0x040BB4, 0x0414B4, 0x0415B2/0x04161C, and 0x042204/0x042224).
- The scanner output is not an independently invented selector encoding: producers 0x041BD0 and 0x042010 read node byte+11 as R4, use R4>>3 and R4&7 to set/clear the bitmap, and address selector-map entries with 4*(R4-1). Thus byte+11 is used both as the bitmap's one-based bit number and as the selector-map's one-based entry number.
- Dispatcher 0x041D32 then uses context+6 as one-based selector-map index (subtracts one, multiplies by four), confirming the intended domain is shared across producer, bitmap scanner, and dispatcher.

### Correction to prior conclusion
- Round 88's claim that only seven longwords are reachable was incorrect; the CMP/HS equality case allows the eighth longword at +28. The corrected scan covers 256 bits.
- The earlier claim that scanner's arithmetic itself necessarily conflicts with the six-entry map was too strong. The scanner has a theoretical output range 0..255, but the set producers only set bits corresponding to values actually present in node byte+11. If those values are constrained to 1..6, the six-entry map is consistent. That input-domain constraint is not yet proven.

### Still unresolved
- Prove the runtime domain of node byte+11 (especially the writer at 0x040F2E, which stores R5 to object+11, and the other object constructors/updates). Need establish whether valid values are exactly 1..6 and whether 0 or values above 6 can reach the shared helpers.
- Check whether the bitmap can retain stale bits outside the six valid selector indices, and whether the clear paths guarantee cleanup before dispatch.
- Do not infer that the six-entry count is a bitmap bound: it is specifically the selector-map entry count at system-table+6.

### Next
1. Trace all writers and constructors of node byte+11, starting with 0x040F2E and its R5 source, then all 0x042010 callsites.
2. Establish caller-side bounds for values passed to 0x041BD0/0x042010 and check the -1/0 sentinel cases.
3. Compare bitmap set/clear lifecycle against dispatcher scan timing to rule out stale out-of-domain bits.


### Round 89 addendum — node byte+11 validation path

- 0x040EC8–0x040EDE validates R4 via 0x041984 and R5 via 0x041944 before resolving the node record. 0x041944 rejects negative R1 and values greater than system-table+6; it accepts the inclusive range 0..count. Thus it does **not** by itself prove a 1..6 domain.
- In 0x040F14–0x040F1C, R5=0 is replaced with byte[object+10]. At 0x040F2E (or the no-helper branch 0x040F3E), R5 is stored to object+11. The helper call 0x042010 at 0x040F34 is only taken when object status word+8 has bit 0x0010 set; otherwise the field is written without this bitmap/map update.
- Constructor/clone loop 0x041AB8–0x041AE4 copies source entry word+2 into both object byte+10 and byte+11. This is another concrete producer of the node index field and must be traced back to its source entry population.
- The six observed 0x042010 callsites are 0x040F30, 0x0410C2, 0x041222, 0x0412B0, 0x041358, and 0x04167A. They all pass the node object in R2; the helper itself uses byte[R2+11] as the index.
- Therefore the domain mismatch is narrowed: scanner arithmetic and helper arithmetic are consistent, but static bounds validation allows zero and the copied word+2 source is not yet proven to be 1..6. The remaining question is whether only nonzero 1..6 values can reach set/clear helpers, and whether stale bits can survive object lifecycle transitions.


## Next investigation — node index source and lifecycle (2026-12-14)

1. Trace the source table referenced by system-table+28 and counted by system-table+8. Constructor 0x041A5C–0x041AE4 copies source entry word+2 into node byte+10/+11; identify every writer and establish its value range.
2. Audit object word+8 bit 0x0010 set/clear lifecycle. All six 0x041BD0 callsites in the 0x040000–0x043FFF chunk gate the call on this bit, while 0x042010 has six callsites and five observed paths OR the bit immediately before calling.
3. Prove or disprove the invariant that helper-reachable node byte+11 is always nonzero and within the selector map's valid range. Neither 0x041BD0 nor 0x042010 performs an initial range check; both derive map address as 4*(index-1).
4. Trace node removal/destruction and verify whether 0x041BD0 clears each bitmap bit before the node or its map entry is discarded. Check for stale bits before dispatcher scan at 0x041D24.

Round 89 addendum 2 records the confirmed constructor, zero-initialization, writer, and helper-gating facts. Do not mark the 1..6 invariant as confirmed until the source-table and status lifecycle are closed.


## Follow-up refinement — static selector source table

- Confirmed constructor source: system-table+28 at 0x0004078C points to 0x0004061C; system-table+8 at 0x00040778 is 7. Seven 8-byte entries are read by 0x041AB0–0x041AE4.
- Their word+2 values are 4,2,3,5,4,4,6, all within selector map range 1..6. This closes the static constructor's index range, but not all runtime writers.
- Next: verify object provenance for 0x040F's zero-to-byte+10 fallback; audit 0x040D20's R4 source; prove no later writer corrupts byte+10/+11; then inspect teardown/bitmap clear completeness.


Clarification: context+11 writes at 0x040D20/0x040E96 are not node-object+11 writes. Keep them separate from node index inventory. Node byte+11 writers confirmed here: 0x041AE4 constructor, 0x041EF8 per-node initialization, 0x040F2E/0x040F3E update.


## Next investigation — selector-map unlink and last-reference lifecycle (2026-12-14)

1. Treat the node selector index range as supported for the seven-node pool: constructor word+2 values are 4,2,3,5,4,4,6; node +10 is not changed by normal updates; 0x040F accepts 1..6 directly or substitutes valid +10 when input is zero.
2. Focus on the semantics of shared helpers: 0x042010 sets bitmap only when selector-map entry word+2 is zero; 0x041BD0 clears bitmap only when selector-map entry word+0 is zero after record-link updates. Determine the precise reference/link state represented by the two map words.
3. Audit every node unlink/destruction path and confirm the old selector reaches 0x041BD0 before references are removed. In particular, trace paths through 0x0418A0, 0x0417CE, 0x04185A, and the update/release paths around 0x04165E–0x041684.
4. Confirm the bitmap bit remains set while any node/record still references a selector, and is cleared only after the final reference is removed. This is the remaining lifecycle correctness question; do not describe 0x041BD0 as an unconditional clear.


## Next investigation — prove selector-list membership lifecycle

- Current model: per-selector doubly linked lists. Selector map word+0=head, word+2=tail; node word+0=next, word+2=previous. Bitmap bit means list non-empty. 0x042010 inserts/appends and sets bitmap on first insertion; 0x041BD0 unlinks and clears bitmap on last removal.
- Audit every path that sets or clears node word+8 bit 0x0010. Confirm set-helper insertion and clear-helper unlink stay synchronized, especially around 0x0414F0–0x041520, 0x0417CE–0x041800, 0x04185A–0x04188C, 0x0418C0–0x041928, and 0x04165E–0x041684.
- Confirm node teardown/reinitialization cannot discard a linked node without 0x041BD0, and that selector-map head/tail and bitmap remain consistent after single, head, tail, and interior removals.


## Follow-up — secondary list at system-table+88

- Continue from 0x041C64 (only observed call at 0x04165E). It manipulates node link pair +0/+2 and 20-byte record array at system-table+64, but uses a separate header pointer at system-table+88 (0xFFFFF27C), not selector map +60 (0xFFFFF19C).
- Determine what the +88 list represents and whether 0x04165E transfers nodes from that list into a selector list via 0x042010. Check all +88 pointer writers/initializers and all callers of 0x041C64.
- Preserve flag sequencing nuance: 0x041358 calls 0x042010 before storing node status bit 0x0010, but both operations are inside the SR-protected section. Other observed insertions store the bit first. Replacement path 0x040F30 keeps the bit set while moving selectors.


## Next investigation — queue descriptor provenance and +16 semantics

- System-table+88 points to 0xFFFFF27C. Header usage suggests +0=head, +2=tail, +4=count, +8=status/accumulator. 0x041C64 unlinks records from this queue; 0x04165E invokes it after node+16 decrements to zero, then may insert the node into selector list via 0x042010 when 0x8040 is set.
- Find who initializes/owns system-table+88 and the descriptor at 0xFFFFF27C. Trace all readers/writers of header fields +0/+2/+4/+8 and determine whether queue insertion/removal is balanced.
- Determine the meaning of node+16: it is decremented at 0x041652–0x04165A and, in one 0x041C64 branch, transferred to the next record's +16 before unlinking. Avoid naming it a reference count until all writers/uses support that interpretation.
- Confirm all paths moving a node between +88 queue and selector lists use the shared link pair consistently and preserve the selector bitmap's non-empty invariant.


## Round 91 — queue insertion control-flow follow-up

- Do not describe `0x0420B8` as proven to walk successive nodes: head+16 < R7 path subtracts the head interval, checks bit `0x0200`, and retries from descriptor head without a visible next-link load.
- Determine bit `0x0200` semantics and whether retry relies on concurrent queue-head advancement or another state transition.
- Audit word stores to node+16 at `0x040E1C`, `0x0417F4`, `0x041880`; confirm pointer identity and value range. The +16 queue helpers also use longword accesses.
- Identify the source/unit of R4 passed to `0x0420B8` and R9 accumulated into descriptor+8.
- Find +88 descriptor head/tail initialization outside `0x041E94`.

- Additional Round 91 finding: the known `0x041904` caller sets node+8 mask `0x0220` before `0x0420B8`; thus the new-node `0x0200` gate at `0x042110–0x042114` returns on the head+16 < input interval branch. Investigate other callers and the meaning of bit `0x0200` before inferring a general insertion algorithm.

- Lower-ROM provenance scan found no direct literal-text matches for `FFFFF27C`, `000407C8`, `000420B8`, or `00041C64` in the 16 chunks `0x000000–0x03FFFF`. Continue by testing broad RAM clear ranges and computed/relative references; do not infer nonexistence from this scan.

## Round 92 — secondary queue parameter/data-width follow-up

1. Trace the upstream caller of the `0x0418A0` path and identify the source and unit of R4 passed to `0x0420B8`; preserve the observed R4==0 and R4==-1 special cases. Separately resolve the argument mapping of the preceding `0x041A44` call.
2. Resolve the table-indexed roles of R5 in the `0x040E1C` and `0x0417F4` paths and R4 in the `0x041880` path. Do not assume these word values are timer intervals merely because the same node+16 field is used by the +88 queue countdown code.
3. Prove the upper-16-bit invariant for node+16: the three setup paths write only a word, while queue operations read/write a longword.
4. Continue auditing node word+8 status transitions to determine whether bit `0x0200` is set or cleared outside the known `0x041902` path, and what state it represents.

## Round 93 — secondary descriptor initialization / pointer-map correction

1. Treat the +88 descriptor `0xFFFFF27C` as explicitly initialized by `0x041E94` at `0x041F8A–0x041FA0`; investigate the meaning of its initialized word+10 field and later updates, rather than searching for a missing initializer.
2. Preserve the startup clear evidence: `0x00000C1C` calls `0x040100`, which calls `0x040192` to clear `0xF000–0xF3FC`; this is additional to the dedicated descriptor initialization.
3. Use the corrected pointer map: system-table+64 -> `0xFFFFF1B4` (20-byte record array); +72 -> `0xFFFFF240` (distinct table/target). Re-audit any old +64 references to `0xFFFFF240`.
4. Determine the role of system-table+72 target `0xFFFFF240` and descriptor word+10. Keep +4/+8 units unresolved.

## Round 93 follow-up — system-table +72 target

1. Treat `0xFFFFF240` as a distinct +72 pointer target, not the record pool. Its paired +68/+72 initializer loop uses count system-table+10, which is statically zero; the dedicated loop is skipped. It is still cleared by the broad `0x040192` RAM clear.
2. Correct the initializer count mapping: +68 and +72 use count +10; +76 uses count +12. Do not assign +12 to +72.
3. The +80 and +92 pointer slots are static `0xFFFFFFFF` sentinels in this table image.
## Round 94 — guarded +72 mask-table investigation

1. Resolve whether system-table+10 can be changed through computed/aliased writes or by an initialization source outside the scanned code. Current value is zero, so `0x0419E4` rejects all positive indices.
2. If +10 can become nonzero, trace the +68 word table and +72 longword mask table together. Current observed operations are word lookup plus mask clear/set/test; bit meanings are unknown.
3. Do not treat `0xFFFFF240` as the active selector bitmap. Its observed access paths are gated and unreachable under the current +10=0 descriptor state.

## Round 95 — guarded +72 R13 provenance follow-up

1. Enumerate callers of `0x040F82` / its enclosing routine, `0x041198` / its enclosing routine, and `0x04178C` / its enclosing routine. Trace the incoming R13 value at each call, rather than assuming it is always `0x00040770`.
2. Continue searching for writes to system-table+10 (`0x0004077A`) through computed or aliased pointers. Distinguish R13-based writes to the known system-table base from writes to stack-local or unrelated structures.
3. Preserve the conditional conclusion: if R13=`0x00040770`, current +10 is zero and the validator rejects every positive index. Do not promote this to an unconditional reachability claim until caller provenance is established.
4. If a nonzero count is found on any valid path, analyze the +68 word table and +72 longword mask table together.

- Detail: [44-round95-r13-provenance-at-guarded-accesses.md](44-round95-r13-provenance-at-guarded-accesses.md).


## Round 96 — guarded-table caller/R13 provenance

1. Find direct and indirect callers of `0x040F6C`, `0x041174`, and `0x04173C`. Trace the incoming R13 at each call boundary.
2. Determine whether callers establish `R13=0x00040770` or pass a different descriptor base. Do not assume the current static +10 value applies until this is proven for the relevant invocation.
3. Continue searching for computed/aliased writes to system-table+10 (`0x0004077A`).
4. Keep the +68/+72 structures classified as a guarded word/longword table pair with unknown semantics; do not equate +72 with the selector bitmap.

- Detail: [44-round96-guarded-table-routine-entry-and-r13.md](44-round96-guarded-table-routine-entry-and-r13.md).
