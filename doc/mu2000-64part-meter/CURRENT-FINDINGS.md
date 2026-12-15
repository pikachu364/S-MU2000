# 現在有効な調査結果

最終照合日: 2026-12-15  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`

この文書は、現時点で有効な結論と、現在も結論が出ていない事項をまとめる。調査ラウンドごとの経緯、命令列、blob SHA、詳細な証拠は各リンク先を参照する。過去の調査時点の記録と現状が異なる場合があるため、現状判定にはこの文書末尾の一覧を使用する。

## 1. 確認済みの事実

### 1.1 表示モード

RAM `0x0042158D`（短縮表記 `0x42158D`）の値とPLAY表示モードは次の対応。

| 値 | 表示モード |
|---:|---|
| 0 | 16パート |
| 1 | 32パート |
| 2 | 64パート |

このアドレスはPLAY操作で循環する表示モード値として確認済み。`0x0042158F`とは別の状態byteである。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.51、§21.20～§21.21。

- **確度:** 高 — PLAY操作で循環するmode byteと値の対応をFirmware処理から確認。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.51、§21.20～§21.21。

### 1.2 GUI上のMIDI入力とパート範囲

S-MU2000 GUI文書上の入力対応は次のとおり。

| MIDI入力 | パート範囲 |
|---|---:|
| A | 1～16 |
| B | 17～32 |
| C | 33～48 |
| D | 49～64 |

これはGUIの入力ルーティング仕様であり、Firmware内部index・音量配列index・LCD表示位置との一致を意味しない。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.51。

- **確度:** 高（GUI仕様）／内部Firmware indexとの同一性は未確認。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.51。

### 1.3 S-MU2000 C++ Native／Firmware fallback meterの16パート制限

- Native Note OnがNativeで受理される場合、`m_ndrv.note_on()`からNative event queueへ進み、Firmware fallback meter記録を通らない。
- 25ms更新の呼び出しは`fill_meter(m_meter_lv, 16)`。`fill_meter()`は`s.part >= n`を除外するため、内部index 16～63のNative slotは集計されない。
- S-MU2000 C++側でNative処理からFirmware fallbackへ委譲されたNote Onも、`m_fw_meter[16]`／`m_fw_meter_at[16]`への記録条件が`part < 16`であり、内部index 16～63を記録しない。これはNative slot集計とは別経路であり、元MU2000 ROM Firmwareの64件表示処理とは区別する。
- `m_meter_lv[16]`、`m_meter_smooth[16]`、平滑化ループ、`draw_meter()`は16値を前提とする。`draw_meter()`は8列×左右2値でsmooth index 0～15のみを参照し、16～63を直接描画しない。
- `native_driver::fill_meter()`はNative slotごとの`meter_of(part,vel)`をpart単位で最大化する。`meter_of`は`(velocity * (PART_GAIN-1)) >> 7`を127でclampする。これはNative側のvelocity×part-gain由来levelであり、波形sample peakそのものではない。
- `m_meter_cell[16]`は論理音量値ではなくLCDセル描画状態・所有権の配列。音量配列と同じ意味で64要素へ拡張してはならない。

**判定:** B入力が内部index 16～31へ割り当てられる条件では、S-MU2000 C++ Native集計の16要素上限がB側メーター不動の直接原因。内部index 16～63も同じ条件で集計対象外。ただし元MU2000 ROM Firmwareには64件走査・表示写像が存在する。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.66～§21.24.67、[10-native-b-side-meter-path.md](10-native-b-side-meter-path.md)。

- **確度:** 高 — C++ sourceの配列長・呼出引数・境界条件・描画loopを直接確認。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.23～§21.24.67、[10-native-b-side-meter-path.md](10-native-b-side-meter-path.md)。

### 1.4 Firmwareの16／32／64パート処理とLCD位置

- 32パート表示の`0x000D16A0`は、`0x0042158F`からpart offset 0／32を選び、R14=0～31を走査する。part indexは`R14 + offset`、表示buffer indexは`floor((R14+1)/2)+17`。
- 64パート処理`0x000D1F04`はindex 0～63を走査し、index 0～31をbuffer 17～33、index 32～63をbuffer 0～16へ格納する。
- `0x001D02BC`の40byte位置テーブルとの照合により、buffer 0～16はLCD 1行目1～17列、buffer 17～33は2行目1～17列と確認した。32モードは選択した32件を2行目へ、64モードは32件ずつ上下2行へ配置する。
- 16モードの`0x000D136A`は`0x0042158F`からbank offset 0／16／32／48を選ぶ。64件recordのmapping tableを介してsource byteをlocal bufferへ展開し、選択bankの16件を表示処理へ渡す。
- mapping table `0x001F528C`の先頭64byteは0～63のpermutationで、各16値bank内の並び替えを行う。固定C++ sourceの`ram::part_base(p)`が使うchannel10-firstのphysical record配置（logical p→bank*16+slot）と同じ順序であることをRound 97で照合した。続く64byteは`40 41`および`7F`×62で、64以上をrejectするreaderのsentinel領域と整合する。
- 16モードのLCD lookup table `0x001D2860`／`0x001D2981`は各289byte（17×17）。`selector*17+slot`で参照し、upper-row／lower-row用byteとしてLCD source bufferを更新する。
- index 64／65の補助処理は64件のMIDIパート走査とは別ルーチンであり、66パートを意味しない。

詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.16～§21.19、§21.24.67～§21.24.75、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)。

- **確度:** 高 — ROM listingのloop、table data、buffer index変換を確認。表示ラベルの製品上の意味は一部未確定。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.16～§21.19、§21.24.67～§21.24.75、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)。

### 1.5 Firmware側の64件レコードとmeter source

- `0x00428D64`を基点とする64件・stride `0x0134`のrecord配列を確認。`+0xEC`はmapping、`+0xED`はindex、`+0x12E`はmeter scale inputとして使われる。
- 16-mode pathの`0x001291BE`はmapping table `0x001F528C`を介して各recordの`+0x131` byteを64件local bufferへ展開し、選択partのsource byteとして`0x0043E240`へ渡す。
- `0x0012924A`はrecord `+0xD7`をgateとして読み、zeroなら`+0x131`をzeroにし、nonzeroなら関連fieldとobjectを使って`+0x131`を計算する。`0x001292D4`は64 record全件の`+0x131`をzero clearする。
- `+0xD7`はnode registration／lifetimeに対応するcounter、`+0xD6`はそれより先に解除され得るphase counterと考えられる。partial cleanupとfull cleanupで解除経路が異なることを確認した。
- record `+0xDB`は複数のpopulation pathでsource object先頭byteから設定され、mapping tableのlookup indexとして使われる。
- PART+ snapshot 6点では64件すべての`+0xD7`と`+0x131`がzero。旧boot/play snapshot 4点でも同fieldは全件zero。保存snapshotでnonzero gate branchは観測されていない。

詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.57～§20.58、§21.24.72、[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)、[12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md)、[16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md)、[17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md)、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)。

- **確度:** 高 — record base／stride／field reader・writerとcounter gateをROM listingで確認。meter値の製品上の意味・単位は未確定。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.57～§20.58、§21.24.72、[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)、[12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md)、[16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md)、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)。

### 1.6 40byte表示バッファとLCD転送

40byte表示バッファindexとLCD DDRAMアドレスの対応を確認済み。これは転送位置の対応であり、各セルの表示内容・パート番号・メーター値の意味がすべて確定したことを意味しない。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.8、LCD/CGRAM詳細は [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md)。

- **確度:** 高 — buffer indexとLCD DDRAM位置の対応をtableおよび転送処理と照合。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.8、[02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md)。

### 1.7 本体Firmwareの表示値生成とプラグインボード

- `0x000D16A0`はPLG PartAssign判定`0x000C0BDA`を使う。一致する有効slotがある場合、`0x000C0C18`で3 slotの`0x0042104E + slot*16 + 12` wordの最大値を取り、`0x001294E8`でvoice record情報に応じた変換を行い、`0x0043E240 + index`へ書く。
- `0x0043E282 + index`は`0x0043E240 + index`の値との平均化に使われる。`0x000D1348`は`0x0043E282`から66byteを初期化する。66byteをそのままパート数と解釈しない。
- slot recordの`+12` wordは`0x000C0B96`がcaller入力byte×2で設定し、`0x000C3410`が8ずつ減衰、0未満は0へclampする。確認できた直接callerはMIDIイベント処理コード内にある。
- S-MU2000仮想マルチパートボードは`vb16_mix()`でdry左右ゲイン適用後のチャンネルピークを`vb_chan::peak`に保持する。`board_parts()`は`board_part.level`に返し、読み出しごとに内部値を0.6倍する。
- GUIのMaster Editor「Level」は`board_part.level`（仮想ボードの音声ピーク）を表示する。一方、Overview「VEL」は`note_ons`と`velocity`から作るノート活動表示であり、音声振幅ではない。
- 実機PLGについては、Firmware内でPartAssignから本体パート表示配列への接続が確認された。

詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.2～§3.8、[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) §6.1。

- **確度:** 高（Firmware内の値生成・GUI表示経路）／実機音声振幅との同一性は未確認。
- **根拠資料:** [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.2～§3.8、[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) §6.1。

### 1.8 本体・プラグインボード間の信号経路

- PLGとのSCI4 SysEx制御通信と、SWP30スレーブを通る音声ストリームは別経路である。SCI4ログだけでは音声入出力を観測できない。
- MAMEのMU2000構成定義では、SWP30スレーブMELO 18/19がPLG1～3のコネクター入力0/1へ接続される。PLGコネクター出力0は、PLG1がMELI 10/11、PLG2が12/13、PLG3が14/15へ戻る。
- S-MU2000の仮想ボードは実機のMELO/MELIコネクターrouteを直接再現せず、音源出力を`set_external_audio()`でSWP30のMEG入力へ加算する。
- PLG PartAssignから本体パート表示配列`0x0043E240`へのFirmware経路は確認済み。ただし、PLGのMELI音声振幅そのものがその表示値へ反映されることや、最終MEGルーティング、物理信号形式までは確認していない。A/D INPUTとPLGのMELI入力を同一視しない。

詳細: [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)。

- **確度:** 高（MAME構成定義とS-MU2000実装内の接続）／実機の物理信号形式・最終routingは未確認。
- **根拠資料:** [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)。

### 1.9 PART selector state `0x0042158F`

- PART+操作後の6 snapshotでは、`0x0042158F`が`00 / 10 / 20 / 30 / 40 / 41`となり、ユーザー報告の表示遷移（Aポート01、Bポート01、Cポート01、Dポート01、A/D1、A/D2）と対応した。
- `0x0042158F`はreset pathでzero化され、複数のreaderが64／65／66の境界値を比較する。別の処理では0～65の範囲を扱う。
- `0x000D0C8A`は`0x000D0C40`内のstoreで、dispatch site `0x0012CFBA`から間接JMPされる。delay slotでrecord `+0xF6`をR4へ渡し、helper戻り値=1、入力値<=65などの条件を満たすと`0x0042158F`へstoreする。
- `0x000D3ED4`にも`0x0042158F`への別storeがあり、式は`0xF0 + 16*byte[0x0043DE52] + byte[0x0043DE50]`。既存PART+ snapshot値とは一致せず、同じ操作経路とは扱わない。
- PART+ snapshotとの相関は確認できたが、保存snapshotは実行traceではない。値のbit fieldの正式な意味や、PART+／PART-操作からstoreまでの実行時caller chainは、相関だけで確定しない。

詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.74～§21.24.75、[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。

- **確度:** 中〜高 — snapshot上のselector値と表示遷移の相関、およびROM上のwriter内部は確認。PART操作からwriterまでの動的因果関係は未確認。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.74～§21.24.75、[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[ACTIVE-TASK.md](ACTIVE-TASK.md)。

### 1.10 Dispatch／callback経路

- `0x0012CF98`は独立stubではなく、`0x0012CF96 RTS`のdelay slotにあるR14復元命令。`0x0012CF9A`はrecord fieldを読み`0x000CA0D0`へtail-jumpするhelper。
- `0x0012CFB8`はrecord `+0xF6`をR4へ読み`0x000D0C40`へtail-jumpし、`0x0012CFC0`はrecord `+0xF7`をR4へ読み`0x000D0BA4`へtail-jumpする。
- work baseごとに異なるB8 object／BC descriptor chainがあり、selector tableを介してobject indexを選ぶ構造を確認した。type32／type33の候補baseとobject indexはRAM snapshotおよび命令列で照合した。
- `0x00130ADC`のcallback selectorは固定値ではなく、object `+0x0E`から生成される0～7の値。part-list indexは`(byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)`で0～63の範囲。
- receive ring buffer readerがobject `+0x0E`へ受信byteを反映し、buffer処理から64-entry part-record array `0x00428D64`へつながる経路を確認した。
- type32／33 BC callback wrapperがR4=3で`0x0004B946`へ到達し、dispatch table `0x00162BBC`のentry 3（`0x00162BC8`）から`0x0004B83C`へ間接dispatchすることを、後続archiveのROM listingで確認した。`0x0004B83C`の命令列も取得済み。

詳細: [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)。

### 1.11 record `+0xF6` writer候補

- private-data listing `0x138000-0x13BFFF.txt`（Git blob SHA-1 `cc02e9cb799c2251a643e485b1b779f3974789ca`）で、`0x001396B4` がR4基点の `+0xF6..+0x115` の32 byteを更新するloopを確認した。
- `0x0013A372` 内の `0x0013A3C0` が実際のJSR callsite。`0x0013A3BC` はR3へ `0x001396B4` をロードするliteral referenceで、delay slotでは `[R4+0xC0] = R4+0xF6` をstoreする。
- writer callは `(byte[R4+0xD8] & 0xF0) == 0x20` のbranch内にあり、call前に `[R4+0xDD]` を `[R4+0xB8]+0x10` のbyte値で減算更新する。routineの上位callerとPART操作との接続は未確認。
- listing coverage `[0x000000, 0x1F6000)` を走査したabsolute literal pair検索では、`0x001396B4`への参照はcaller内literal pool `0x13A47C-0x13A47E` のみで、`0x0013A372`へのabsolute literal xrefは未検出。RAM callback table・relative branch等の上位callerは未解決。
- writer `0x001396B4` は `+0xDB` をindex材料として `0x0106AC00` tableから16 wordを取得し、各wordを7-bit単位に分けて32 byteへ展開する。
- 別writer `0x00139800` は `+0xF6/+0xF7` の2 byteを更新する。caller `0x0013A3D2` は `((byte[R4+0xDA] & 0x0F) << 6) | byte[R4+0xDB]` を基礎に `+0xDD` bit 6を使ってindexを構成し、`0x1000` 未満および `(byte[R4+0xD8] & 0xF0) == 0x20` の条件でwriterを呼ぶ。writerはhelper `0x001385B6` を呼び、helperは `0x01070884` tableを参照する。直接callsiteは `0x0013A454`（JSR）。直前の `0x0013A450` はwriter addressのliteral load。
- writer `0x00139570` は `+0xF6..+0xFA` の5 byteを更新し、`+0xDA/+0xDB` 由来のindexを36-byte strideへ変換して `0x0106BE04` tableを参照する。caller `0x0013A246` は `(byte[R4+0xD8] & 0xF0) == 0x20` のstate gate後、`0x0013A294` でwriterをcallする。
- writer `0x0013932A` は `+0xF6..+0xFC` の7 byteを初期化・更新する。caller `0x0013A6A2` は `+0xDD` と `+0xC0` pointerを更新した後、`(byte[R4+0xD8] & R5) == 0x20` の条件で `0x0013A6CA` からwriterをcallする。R5 maskの生成元は未確認。
- これは `+0xF6` の静的writer候補を確認した結果である。R4が `0x00428D64` 基点の64件recordのいずれかであること、`0x0012CFB8` が同じrecordを読むこと、PART+／PART-からこのwriterへ到達することは未確認。
- 追加経路 `0x001390BC` はcaller `0x0013A0EC` の `0x0013A13A` から呼ばれ、R5=`record+0xF6` を基点としてtail helper `0x00139C00` が+0xF7..+0xFAへ4 byte storeする。+0xF6 byte自体はこのhelper内ではstoreされない。caller gateは `(byte[R4+0xD8] & 0xF0) == 0x20`、delay slotで `[R4+0xC0]=R4+0xF6`。sourceは `[0x01070604] + 0xFF000000`。global `[0x01070604]` は `0x00138C86` でliteral addressをloadし、`0x00138C88` でR12をstoreする。`0x00138C34` の直近callerは `0x001132DE`（`0x001132E0` literal load、`0x001132E2` JSR）と判明。R12はcall直前に変更されず引き継がれるが、`0x001132DE` の上位callerとR12の設定元は未確定。この追加経路のabsolute literal xrefも同じ32 chunkで検索し、`0x0013A138`（literal pool `0x0013A204`）1箇所のみ検出。indirect／computed／callback経路は未監査で、全caller監査は未完了。
- 4系統のwriter（`0x001396B4`／`0x00139800`／`0x00139570`／`0x0013932A`）について、ROM listing `0x100000..0x17FFFF`の32 chunkに対するabsolute literal xref監査を実施し、各entry addressのliteral表記は既知caller内の1箇所ずつのみ検出した。ただしrelative call、computed branch、RAM callback table／runtime registrationは対象外で、全caller監査は未完了。加えて同じ32 chunkで4 caller entryと `0x0012CFB8` への直接BSR targetを調べたが検出なし。`0x001390BC` のabsolute literal xrefは `0x0013A138` 1箇所。indirect／computed／callback経路は未監査。各writerのR4が同じrecord baseかも未確認。`0x0106AC00`／`0x01070884`／`0x0106BE04`／`0x01051A28` tableの論理構造・登録値の意味も未確定。
- `0x0106AC00` は `0x001359BA` により `0x400` word（0x800 byte）が `0x0FFF` で初期化され、`0x0013AA0E` が同領域を0x400 entryの空き値検索・R4登録に使う。`0x001396B4` は同領域を `+0xDB << 5` のbyte offsetで参照する。tableの論理構造・登録値の意味・`+0xDB`の有効範囲は未確定。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md)。

- **確度:** 高（4系統の+0xF6 byte writer命令列と各1件の直接caller、および追加payload updater 0x001390BCの静的caller関係）／dispatch入力recordとの同一性・各writerの全caller・PART操作との動的接続は未確定。
- **根拠資料:** private-data `ram-dumps/chunks-0x4000-0x00100000-0x00180000/0x138000-0x13BFFF.txt`、同directoryの0x100000..0x17FFFF全32 listing、[21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.15。

### 1.12 Round 97 — Native part mapping／meter formulaと既存snapshotの追加照合

固定source commit `4032712f56184d795e8d739036dd6b4915d524ab` の `src/xg/ram.h`、`src/xg/native_driver.h`、`src/mu2000.cpp`／`.h` と、private-data branch `data/split-rom-dump-0x4000` の既存RAM snapshotを再照合した。

- `native_driver::rcv_part(port,ch)` は `port*16+ch` を作り、logical part 0～63の `part_base(p)+0x04` assignment byteを走査する。一致1件ならlogical p、なしなら-1、複数なら-2。
- `part_base(p)` はRAM recordを単純なlogical p順に並べない。各16-part bank内でchannel10をphysical slot0、channel1～9をslot1～9、channel11～16をslot10～15へ置く。
- ROM mapping table `0x001F528C` の先頭64 bytesは各bankで `1,2,...,9,0,A,...,F`。C++ `part_base(p)` のphysical slot式と一致する。これはlogical part indexと `0x00428D64` record physical ordinalの対応を裏付けるが、GUI表示ラベルの意味まで確定しない。
- `src/xg/ram.h` は `METER_SRC=0x2DD8`（absolute RAM address `0x00402DD8`）を16パート分のmeter sourceとコメントしている。旧boot/play snapshot 4点では16 bytesに差分があるが、採取条件は不明。PART+ snapshot 6点では16 bytesが同一。従ってこの領域は追加追跡候補だが、Note On／meter動作との因果は未確認。
- 10件の既存snapshotすべてで、`0x0043E240`の66 bytes、`0x0043E282`の66 bytesは全zero。64件recordの`+0xD7`／`+0x131`も全件zero。これらは静止snapshotであり、演奏中の動的値生成を否定するものではない。
- 6件PART+ snapshotでは64件record block全体（64×0x134 bytes）がbyte単位で同一で、主な変化は`0x0042158F`のselector値。4件boot/play snapshot内でもrecord blockは同一。異なるsnapshot系列間ではrecord blockが異なるため、同一初期条件の比較と混同しない。
- 既存C++診断ログ `SMU2000_METER_DBG=1` は25ms周期で`m_meter_lv[0..15]`／`m_meter_smooth[0..15]`をstderrへ出す。16件のbaselineには利用できるが、index16～63、Firmware RAM E240/E282、`rcv_part`結果は記録しない。

詳細とsnapshot hash・抽出値: [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md)。この追加照合では製品ソース・Firmware・snapshotを変更していない。

## 2. 誤解防止の注意

- `0x0042158D`は16／32／64表示モード値、`0x0042158F`はPART selector stateとして扱われる別byte。両者を混同しない。
- 64件recordがあることだけで、64件すべてが常時meter値を保持すると結論付けない。
- buffer indexからLCD物理位置への写像が確認済みでも、LCD上の表示内容・MIDIパート番号・A/B/C/Dラベルの意味まで確定したわけではない。
- index 64／65の補助処理を66 MIDIパートと解釈しない。
- 命令列で確認した計算結果と、その値の製品上の意味を区別する。
- snapshotで観測されなかった動作を、実行時にも発生しないと一般化しない。

## 3. 未解決事項

以下だけを、現時点で結論が出ていない事項として扱う。本文中の確認済み事実に未解決項目を繰り返し挿入しない。各項目の詳細な調査履歴・根拠・必要資料はリンク先を参照する。

- **確度:** 高（静的dispatch entry・table entry値・target code）／PART操作から上位callbackまでの接続と製品上の役割は未確定。
- **根拠資料:** [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)、[ACTIVE-TASK.md](ACTIVE-TASK.md) Round 67履歴。

### 2.1 PART selectorの意味と操作経路

- `0x0042158F`の値とPART+表示遷移の対応は観測できているが、値の正式なfield構成、0始まり／1始まりの製品上の解釈、PART+／PART-操作から実際のwriterへ至る動的caller chainは確定していない。
- `0x000D0C8A`の上位caller、record pointer生成元、record `+0xF6` writer、およびPART+／PART-との実行時対応。
- `0x0042158F`の別writer `0x000D3ED4`と、実機PART操作で観測された値との関係。

詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.74～§21.24.75、[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。

- **確度:** 未確定 — 静的writer／dispatch siteは確認済みだが、操作からの動的接続がない。
- **根拠資料:** [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.74～§21.24.79、[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[ACTIVE-TASK.md](ACTIVE-TASK.md)。

### 2.2 表示ラベル・内部index・lookupの製品上の対応

- mapping table `0x001F528C`と16-mode LCD lookup table `0x001D2860`／`0x001D2981`の実データおよび参照方法は確認済み。
- mapping順序・bank 0～3とGUI A/B/C/D、MIDI channel、panel part番号との製品上の対応。
- LCD lookup tableのbyte値とCGRAM glyph形状・画面上の表示内容との対応。
- index 64／65の補助処理が実機画面のどの表示項目に対応するか。

詳細: [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)。

- **確度:** 一部確認済み — table dataとreaderは確認済み、製品UIラベル・glyphとの対応は未確定。
- **根拠資料:** [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)。

### 2.3 Firmware meter値の意味と全データ経路

- record `+0x131`が製品上どの値を表すか。D6／D7 counterが実際に何のactivityを数えるか。
- `0x000C0B96`の上位callerがR6へ渡す値の製品上の意味（note velocityか、別のevent intensityか）。
- `0x0043E00C`のfield意味・生成元、`0x0043E098` lookup gateの製品上の意味、`0x0043E240`／`0x0043E282`の全writer／readerと各値の製品上の意味。
- `0x00428D64`の各record fieldとmeter値の意味、およびMELI音声振幅そのものがCPU側表示値へ含まれるか。
- 実演奏中のnonzero source、D7>D6 cleanup branch、D7 zero transitionと`+0x131` clear timingの動的観測。

詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.66～§21.24.75、[05-plugin-board-volume-path.md](05-plugin-board-volume-path.md)、[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)、[17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md)。

- **確度:** 一部確認済み — 静的なfield処理・writerは確認済み、meter値の意味と演奏中の動的変化は未確定。
- **根拠資料:** [11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)、[12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md)、[17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md)。

### 2.4 Dispatch／callback tableの最終接続

- dispatch stubを実際に登録するtable／descriptor slotと、対象callback addressとの対応。
- `0x0004B83C`の製品上の役割、およびtype32／33 BC callback経路と調査対象stub groupとの正確な対応。
- callback object／descriptor fieldのwriter、global gate `0x010730D4`の製品上の意味と各callerの到達条件。
- AA8／A20上位callerとcallback tableの実行時接続、およびR5／R6引数の製品上の意味。

詳細: [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)。

- **確度:** 未確定 — 16要素制限と現行描画構造は確認済み、64値UIの設計判断は未実施。
- **根拠資料:** [10-native-b-side-meter-path.md](10-native-b-side-meter-path.md)、[01-display-and-meter-core.md](01-display-and-meter-core.md) §1.4。

### 2.5 実機信号経路

- PLGのMELI音声振幅が本体Firmwareの表示値へ反映されるか。
- 実機の最終MEGルーティングと物理信号形式。

詳細: [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)。

- **確度:** 一部確認済み — MAME接続定義と仮想実装は確認済み、実機の物理信号経路は未確認。
- **根拠資料:** [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)。

### 1.12 `0x0106AC00` shared slot table

- `0x001359BA` は `0x0106AC00` から0x400 halfword（1024 word、0x800 byte）を `0x0FFF` で初期化する。呼び出し元は `0x00135994` 内の `0x001359A2`。
- `0x0013AA14` は同じ1024-word領域を走査し、最初の `0x0FFF` slotへR4を保存してslot indexを返す。空きがなければ `0xFFFFFFFF`。
- `0x001396B4` は `byte[R4+0xDB] * 32` をtable baseへ加え、16 halfwordを読み出してrecord `+0xF6..+0x115` へ展開する。1024-word tableは16-word ×64-groupとして読めるが、`+0xDB` の実際の値域0～63は未確認。
- `0x000B8520`、`0x00134C4E`、`0x00136EFC`、`0x0013ACA8`にも同tableのreader／更新経路がある。
- これは `0x0106AC00` table内部の64-group構造に関する確認であり、`0x00428D64` 基点の64-entry record arrayとの同一性・対応を示すものではない。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.6。

- **確度:** 高（初期化範囲、sentinel、allocator動作、writerのgroup読み出し）／`+0xDB`の有効範囲と製品上の用途は未確定。
- **根拠資料:** private-data `0x134000-0x137FFF.txt`、`0x138000-0x13BFFF.txt`、`0x0B8000-0x0BBFFF.txt`。


### 追加調査: payload source pointer setup caller

- `0x001132DE` は `0x00138C34` をindirect JSRし、R12を変更せずに引き継ぐ。callee `0x00138C34` はそのR12をglobal `[0x01070604]` へstoreする。
- ROM listing `[0x100000,0x180000)` の32 chunkで `0x001132DE` のabsolute literal xrefはroutine entry自身以外に検出されなかった。
- したがってR12値は `0x001132DE` のentry以前に設定されるが、その上位caller／設定元は未確定。indirect dispatch／callback tableは未監査。
- `0x001132DE` はsetup call後に `[0x0043E23A] == 0x54` の条件判定と関連処理を続ける。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.18.4。

- `0x001132DE` へのrelative `BSR` direct targetは対象32 chunk内で検出なし。absolute literal xrefもentry自身以外は検出なし。
- indirect call／callback table経路は未監査であり、上位callerは未確定。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.18.4–§2.18.5。
- 隣接halfword `0x0011, 0x32DE` として格納された32-bit absolute pointer候補も対象32 chunkでは検出なし。relative-offset／encoded pointer／RAM callback registrationは未確定。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.18.6。


### global `[0x01070604]` の追加確認

- `0x00136892` は `[0x01070604]` を `0x01000000` で初期化し、`[0x01070608]` を `0x01100000` で初期化する。
- `0x001368E2`／`0x001368F2`／`0x00136900` は両globalを組み合わせてrange/current-end風の演算を行う。
- `0x001377EE` は `0x0106BE04 + index*36 + 0x10` のwordを `[0x01070604]` へstoreする。
- `0x001390A0`／`0x00139C40` はrecord +0xF6..+0xFAを32-bit値へpackし、`0x001390B2` で `0x01000000` を加えてglobalへstoreする。逆方向の `0x001390BC`／`0x00139C00` はtag/baseを戻してpayloadをunpackする。
- したがって `[0x01070604]` は複数の処理経路から更新される共有状態であり、単一用途のsource pointerとはまだ断定できない。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.18.7。
- `0x001132DE` のxref監査範囲を `[0x000000,0x1F6000)` の126 listing chunkへ拡張。absolute literalはroutine entry行以外なし、relative BSR direct targetもなし。
- register-indirect／computed／callback経路は未監査であり、上位callerは未確定。

詳細: [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) §2.18.8。


### 1.13 global `[0x01070604]` の4 Store経路（Round 68-A）

- `0x00136892`: routine `0x00136870` の512-count loop後にliteral `0x01000000` をstore。同時に `[0x01070608]=0x01100000` を設定し、近接routineが両globalをrange/current-end風に使う。`0x00135994` が `0x001359A8` で `0x00136870` をindirect callし、その直前に `0x001359BA` で `0x0106AC00` tableを初期化する。
- `0x001377EE`: routine `0x001377D6` が `0x0106BE04 + index*36 + 0x10` のwordを読み、globalへstoreする。
- `0x00138C88`: routine `0x00138C34` のloopで `0x00138DA0` が返す値をR12へ保持し、loop終了時にstoreする。既知の直接caller routineは `0x001132DE`、`0x001382C6`、`0x001383BC`、`0x00137A96` の4箇所（JSRは `0x001132E2`／`0x001383A0`／`0x001383D6`／`0x00137A96`）。
- `0x001390B2`: routine `0x0013909E` がrecord `+0xF6..+0xFA` を `0x00139C40` でpackし、`0x01000000` を加えてstoreする。`0x001390BC` はglobalをreadし、payload `+0xF7..+0xFA` をunpackする。
- 4経路はStore直前値と局所処理が異なる。globalを単一用途pointerとは断定できない。phase共有scratch／用途切替の可能性はあるが、排他・lifetime・実行時順序は未確認。
- `0x001132DE` はR12を変更せず `0x00138C34` をindirect JSRする。上位callerとR12設定元は未確定。126 listing chunk `[0x000000,0x1F6000)` でabsolute literal xrefとrelative BSR direct targetは検出なしだが、indirect dispatch／callback経路は未監査。

詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md)。

- **確度:** 高（Store値の生成命令・局所loop・既知3 direct caller）／globalの製品上の意味、各routineの上位caller、実行時の排他・時系列は未確定。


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

### 1.14 `0x00138C34` の4 callerとR12入力差

- `0x001132DE`：call直前にR12を変更せずentry値を引き継ぐ。entry値の生成元は未確認。
- `0x001382C6`：prologueでR12=0を設定し、`0x001383A0` callまで変更しない。
- `0x001383BC`：R12を設定せず、`0x001383D6` callまでentry値を引き継ぐ。
- `0x00137A96`：`0x00137A86` で `R12=long[R13+0x14]` をloadし、`0x001368F2` return値との比較後にcallする。ここでR13は `0x0106BE04 + signext16(36*R4)` として計算された36-byte stride table entry pointerであり、R4はwrapper `0x00113244` では `long[0x0043E1D0]`。

callee `0x00138C34` はR13件数が1以上ならloop最終iterationの `0x00138DA0` return値をR12へstoreする。R13=0ならloopを通らずcaller入力R12がそのままstoreされる。従って `0x00138C88` の値の意味はcallerと件数条件に依存する。

- **確度:** 高 — listing `0x138000-0x13BFFF.txt` の4 callsite、caller prologue、R12代入とcallee loopを確認。
- **根拠資料:** [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.2。


### 1.15 `0x10D10A`／`0x10FDF2` のrelative BSR監査

- `0x10D10A` をtargetとするrelative BSRは、到達可能範囲を含む `0x10C000-0x10FFFF` listingで未検出。
- `0x10FDF2` をtargetとするrelative BSRは、到達可能範囲を含む `0x10C000-0x10FFFF` と `0x110000-0x113FFF` listingで未検出。
- **限界:** literal-loaded JSR/JMP以外のindirect dispatch、BSRF/BRAF、table／descriptor、callback登録は未解決。上位caller不存在を意味しない。

詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.7。



### 1.16 0x001E1E84 descriptor table decodeとRound 68 dispatchの分離

- 既知generic descriptor機構のcursor候補0x001E1E84について、ROM listing [0x001E1800,0x001E4E00)から16-byte strideの先頭32 record相当範囲をdecodeした。
- 先頭範囲の+0x00/+0x04 pointersは0x001208FC、0x00120144、0x0012090E～0x0012099C、0x00120C38／0x00120C72。Round 68対象entryはこの範囲に存在しない。
- したがって既知descriptor cursor候補の先頭32 recordを0x001132DE等のdispatch sourceとする仮説は支持されない。ただし後続descriptor、別base、別dispatcher、RAM-computed pointerは未調査。
- 注意: 0x001E1800-0x3600.txtはROM listing extractであり、runtime RAM snapshotではない。snapshotで観測された0x00422028+0xBC=0x001E1E84との動的な対応は未確定。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.8。


### 1.17 descriptor callback stub群の機能範囲

- 0x0012090E、0x00120916、0x0012091E、0x00120926はそれぞれR5=0/1/2/3を設定し、0x000ACC8Cへtail JMPする。
- 0x00120C72はR4=0x0042DB71を設定し、0x000C502Eへtail JMPする別callback。
- これらは0x001E1E84先頭側descriptor群のcallbackの一部であり、Round 68対象entryとは一致しない。共通helperの製品上の意味は未確定。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.9。


### 1.18 descriptor chainの終端とcallbackの役割

- iterator 0x001220E8はdescriptor+0をcallし、+4 callbackを+8 indexのslotへ登録後、+0x0C byteのbit7を終端判定する。bit7 setなら終了、clearならcursorを16 byte進める。
- 0x001E1FC4のcontrol longwordは0x80000000であり、0x001E1E84からのchain候補は0x001E1FC4までの21 records。直後0x001E1FD4からの別patternはこのchainに含めない。
- 初期pre-callback 0x001208FCはbase+0xA8を0..4へclamp。callback 0x0012090E以降はslot番号をR5、R4=3として0x000ACC8Cへ渡す。
- Round 68対象entryとの直接一致はこのchain内で確認されない。別chain／別dispatcherは未解決。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.10。


### 1.19 generic dispatcherのdescriptor copy順序とsnapshotの未確定点

- 0x00121A6Cはbyte[base+0xD2]をlength/counterとしてR6へ読み、source=base+0xA8、destination=long[base+0xBC]として0x0012F57Cを呼ぶ。helperはbyte copyを行う。
- copy後にdescriptor+0x04をcallback pointerとしてJSRし、最後に0x000ACC8Cへtail JMPする。
- よってROM上の0x001E1E84 descriptor listingとruntime descriptor内容は別物として扱う。既存snapshotの0x00422028+0xBC=0x001E1E84が同じdispatcher/base/時点を示す証拠は未取得。
- pointerが実際にROM領域ならcopy storeとの整合にmemory map確認が必要。base identity、address-space属性、実行時bytesが未解決。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.11。


- 0x0012F57Cのcopy byte数はbyte[base+0xD2]のzero-extended値で、0..255 byte。N>0なら正確にN byteをcopyし、N=0ならcopyしない。destination mappingは未解決。詳細: [22 §10.12](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.21 generic dispatcherのwrapper callerとmetadata前処理

- `0x00121A6C`への直接edgeとして、wrapper `0x00121ED0` 内の `0x00121EDC BRA` を確認。
- wrapperは `0x00121D74` をBSRで呼び、R4=baseを復元してdispatcherへtail-branchする。
- `0x00121D74` は `byte[base+0xD2]` に応じ、`base+0xA8`、`base+0xE4..0xE7`、descriptor `long[base+0xBC]` とdescriptor+9 flagsを使ってbase内metadataを検査・補正する。
- `0x00121ED0` は `0x00121F68` に渡されるcallback候補の一つ。ただし最上位登録元、base R4生成元、実行条件は未確定。既知 `0x001E1E84` chainとの接続も未証明。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.13。


### 1.22 generic dispatcher wrapperのcallback選択条件

- setup routine `0x00121F68` はdescriptor+9 byteをbase+0xF3へ保存し、bit0を判定する。
- bit0 setならR5 callbackをcall。stub `0x00121E9C` はR5=`0x00121ED0`を設定するため、wrapperへ到達する。
- bit0 clearならR6 callbackをcall。同stubではR6=`0x00122258`。
- descriptor+0x0C bit7はchain終端判定であり、descriptor+9 bit0とは別の条件。
- 確定したのはstub `0x00121E9C` 経由の局所条件。stubのruntime選択元、descriptor内容、base生成元は未解決。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.14。


### 1.23 descriptor callback slot登録と実行選択の分離

- `0x00121E48` は `long[base+0xBC]` descriptorの+4 callback pointerを取得し、+8 byteをslot indexとしてbase+index*4へlongword登録する。
- callback pointerが `0x00120144` の場合は登録をskipするsentinel扱い。
- 直接callerは `0x00121EC0` と `0x00122114`。
- これはdescriptor callbackのslot登録段階。別段階の `0x00121F68` はdescriptor+9 bit0によりR5/R6のどちらのcallbackを実行するか選ぶ。
- `0x00121E9C` はR5=`0x00121ED0`、R6=`0x00122258`を渡す候補stubだが、最上位でstubを選ぶcaller／runtime descriptor identityは未解決。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.15。


### 1.24 descriptor iteratorとcallback 0x00121EBCの処理順序

- `0x001220E8`はdescriptor+0 pre-callbackを先にcallし、その後base metadataを更新してから`0x00121E48`でdescriptor+4 callbackをbase内slotへ登録する。
- `0x00122114`はこのiterator内の登録helper call site。descriptor+0x0C bit7 setでbase+0xC4へ`0x00121252`を設定してchain終了、clearならdescriptor cursorを16 byte進めbase+0xEC countをincrementする。
- stub `0x00121E94`はR5=`0x00121EBC`、R6=`0x00120144`を設定。descriptor+9 bit0 setなら`0x00121EBC`が選択される。
- `0x00121EBC`は`0x00121E48` slot登録、`0x00121C2E` descriptor+9 bit1に応じたmetadata補正、`0x00121A54`から`0x0012F57C`へのcopyを順に実行する。copy元はbase+0xA8、destinationはlong[base+0xC0]、countはbyte[base+0xEC]。
- 別routine `0x0012217C`は`0x00121618`（base+0xC4 != `0x00121252` gate後）と`0x00124E32`からindirect callされる。base+0xDA==3、base+0xDC<4、base+0xDE in [48,66]でreturn 1となり`0x00122200`へ、それ以外は`0x001221C8`へ進む。`0x001221C8`はbase+C0からbase+A8へcopyし、descriptor+9 bit0 setの間cursorを進めてloopする。
- `0x001220E8`のdescriptor+0x0C bit7終端判定と、`0x001221C8`のdescriptor+9 bit0 loop条件は別routine・別用途として扱う。
- Round 68対象entryへの接続は未確認。詳細 [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.16。


### 1.25 global 0x01070604 writer/readerの対称変換

- writer `0x0013909E`はrecord+0xF6..+0xFAの5 byteを`0x00139C40`でpackし、`0x01000000`を加算してglobal `0x01070604`へStoreする。
- 5-byte形式は先頭byteのlow nibble＋後続4 byteのlow 7 bits。reader側の`0x00139C00`はこれを逆変換する。
- reader `0x001390BC`はglobal値から`0x01000000`を減算し、record+0xF6..+0xFAへunpackする。
- 全ROM extract `[0x000000,0x160000)`ではreaderへのliteral xrefは`0x0013A138`の1箇所。呼出元`0x0013A0EC`は`byte[base+0xD8] & 0xF0 == 0x20`の場合にreaderをcallし、delay slotで`long[base+0xC0]=base+0xF6`を設定する。
- 同extractではwriterへのabsolute literal xrefおよび両entryへのrelative BSRは未検出。ただしindirect/computed dispatchは除外しない。
- writer caller、reader後の処理、同一recordに対するwriter/reader実行順序は未解決。詳細 [22 §10.17](22-global-01070604-store-paths-and-dispatch-followup.md)。


### 1.26 Round 68-A — `0x00137A38` callerのtable index source訂正

- `0x00113244` は `R4=long[0x0043E1D0]`、`R5=long[0x0043E1BC]` を設定して `0x00137A38` をcallする。
- `0x00137A38` はR4/R5を `0x0106BE04` baseの36-byte stride table indexへ変換する。R12はR4側entry `+0x14` のlongword、式は `long[0x0106BE04 + signext16(36*long[0x0043E1D0]) + 0x14]`。従って `0x0043E1D0` はpointerではなくindex。
- `0x0010C4B0` はR4 byteを7-bit化し、`byte[0x0043E23A]==58`、`byte[0x0043E23B]==0`、`word[0x0043E1A8]&1==0`、さらに `0x00137524` return low word !=16のgateを満たす場合に `[0x0043E1D0]` へstoreする。
- `[0x0043E1BC]` には少なくとも `0x0010AF1A` と `0x0010FF20` の2 Store siteを確認。後者はroutine `0x0010FDF2` のprologueでR11=0を設定した後のStoreで、このpathではglobalを0にする。`0x0010AF1A` は `0x0011044C` return値由来のR4をstoreする。`0x00113244` は同globalをR5へ読む。
- 上位caller、indirect/table dispatch、両index更新と `0x00113244` 実行の時系列、table field `+0x14` の製品上の意味は未確定。
- 以前の `long[long[0x0043E1D0]+0x14]` という式は誤り。詳細根拠・訂正経緯は [22 §10.20](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.27 Round 69 — writer gateとRAM snapshotの照合

- 11 snapshotでは `0x0043E23A=0x00` のためE23A gateは不成立。一方、`0x0043E23B=0x00` は必要条件を満たし、`word[0x0043E1A8]=0x0000` もbit0 clear条件を満たす。各点で `0x0043E1D0=0`。`0x00137524` のruntime return値とsnapshot間の一時状態は未確認。
- PART+系列の `0x0042158F` は `00/10/20/30/40/41` と既存解析どおりで、RAM base `0x00400000` のoffset読出しと整合する。
- 既存ROM解析との照合で、`0x0043E23A` は `0x000F9F40` から `0x000D0C92` を呼んだ戻りpointerの `+1` byteを `0x000F9F4C` がstoreするstate byteと確認。mode別record tableの選択まで確認したが、field値 `0x3A` の製品上の意味・設定条件は未確定。
- snapshotは離散時点であり、操作中の一時的gate成立やcallerの不存在を示さない。詳細・SHA・監査範囲は [22 §10.21.6](22-global-01070604-store-paths-and-dispatch-followup.md)。
- **Round 69未完了:** `0x0010C4B0` の上位caller、indirect call target registerのdef-use、R4生成元は未解決。



### 1.28 Round 69 — `0x0043E23A=0x3A` のmode/index供給候補

- `0x000D0C92` のmode 5分岐は `byte[0x0043DFFA]` をindexとして読み、table base `0x001D26FC` に `index*12` を加える。
- index 6の場合のreturn pointerは `0x001D2744`。private-data listingの先頭word `0x003A` はbig-endian上 `byte[pointer+1]=0x3A` となる。
- `0x000F9F4A`／`0x000F9F4C` がreturn pointer+1を `0x0043E23A` へ保存するため、mode=5/index=6で最初の `0x0010C4B0` gate値を生成できる静的経路を接続した。
- 実機でmode 5/index 6が成立する条件、DFF8/DFFAのwriter、recordの製品上の意味は未確認。これでcaller/R4生成元が判明したわけではない。詳細 [22 §10.21.7](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.29a Round 69 — DFFA writer siteとindex入力元

- DFFAのwriter候補4箇所を確認: `0x00107196` は `byte[0x00421574]`、`0x0010893E` は `byte[0x00421C51]`、`0x000F5E7A` は `byte[0x0042156D]` をparameter code 16時にstore。別経路 `0x000D4830` はhelper return==3時にR13=0をstoreするreset path。
- `0x000F6122`／`0x000F687E`／`0x000F71CE`／`0x000F9306` はDFFAから `0x0042156D` へcopyするread pathでありwriterではない。
- 11 snapshotではDFFA=全点0。供給元 `0x0042156D`=全点0、`0x00421574`=PART+系列6点とbaseline01で4、boot/play4点で0、`0x00421C51`=全点0。保存時の入力からindex6は観測されない。
- 上位caller・source fieldsの全writerは未確定。詳細 [22 §10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.30 Round 69 — E23B nonzero setterとreset/decrementの分類

- `0x00109D50` は条件成立時に `0x0043E23B` を0から1へincrementする。routine `0x00109C82` で入口byte=17、`0x0043E194` bit0 set等が必要。E23A=0x3Aを直接gateにしていないため、同stateとの重なりは未確認。
- `0x00111F84` は条件付きで定数2をE23Bへstore。条件は `long[0x0043E194+4]==0`、`long[0x0043E1A8+8]` が0または `0x00010001`、helper `0x000B1F6E` return==1。E23Aを直接検査しない。
- `0x00111782` も定数2をstoreするが、E23A==0x49を要求する。E23A==0x3Aのgateと同時成立する経路ではない。
- zero/decrement pathには `0x000DAA80`、`0x00109DDA`、`0x001112DA`、`0x001114F6`、`0x001117D0`、`0x0011181E`、`0x00111EEE`、`0x001121F4`／`0x0011223A`／`0x001123C2`、`0x001100EA`／`0x001110F2`／`0x00111A58` を確認。
- E23Bは複数routineから設定・increment/decrementされるstate byte。E23A=0x3AとE23B!=0の実機同時成立・実行順序は未確認。詳細 [22 §10.21.9](22-global-01070604-store-paths-and-dispatch-followup.md)。


### 1.31 Round 69 — E23B nonzero candidate caller xref

- `0x00109C82`／`0x00111EF8` を対象にROM listing `[0x000000,0x174000)` の93 chunkを検索。各entry行以外にaddress literal／direct BSR/BRA target表記は検出なし。
- `[0x174000,0x1F6000)`、BSRF/register-indirect/computed/RAM callback経路は未照合。caller不存在とはしない。
- E23B非zero writerのlocal gateは分かったが、上位caller／入力生成元／E23A=0x3Aとの同時成立は未確認。詳細 [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md)。
- 次は `0x0043E194`／`0x0043E198`／`0x0043E1A8` のwriterと、`0x0010C4B0` 第3gateの生成条件を追う。



### 1.29b Round 69 — DFF8 mode writerの値確定（DFFAとは別field）

- DFFA `0x0043DFFA` とDFF8 `0x0043DFF8` は別field。DFFAのwriter一覧・source・snapshotは直前の §1.29a に集約し、ここではDFF8の値解析のみを扱う。
- **DFF8 `0x0043DFF8` は別のmode byte:** `0x001084DE` はR13=`0x420B0009`の下位byteをstoreするため値は `0x09`。`0x0010C790` はroutine `0x0010C4FA` 内で `0x0010C526` が設定したR11=1をstoreするため値は `0x01`。どちらもmode=5 writerではない。
- 以前の `0x001084DE` をDFF8=0とした記録は、R13のprologue値だけを見た途中判定であり、実際のstore直前の再定義 `0x001084BA`（literal `0x420B0009`）を見落としていたため訂正する。
- `0x00109642`／`0x00109996`／`0x00109B40` 等の既存候補は別の部分writerとして保持する。DFF8=5の供給元はまだ特定できていない。
- 11 snapshotではDFFAとDFF8は全点0。保存時点でindex=6やmode=5が成立していた証拠はない。
- DFFAとDFF8は別fieldであり、writer・source・gateを混同しない。caller／source globalの上位writerは未解決。
- 詳細: [22 §10.21.8–10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md)。

### 1.30 Round 69 — DFF8–DFFB record copier 0x000FA1C4

- 0x000FA1C4はR4=source base、R5=index（0..20）として、R4+4*R5の4-byte recordをDFF8–DFFBへ適用する。field byteがFFなら該当fieldをskipし、DFF8はFE以上をskipする。
- 複数callsiteが0x001DB978、0x001DB9CC、0x001DBA20、0x001DBA74、0x001DBE14等の固定baseを使用する。
- 今回確認した固定ROM tableの先頭entry群ではDFF8 sourceは00またはFF skipであり、mode5を直接供給するentryは未確認。各R5の実行時indexと全tableの全recordは未確認。
- 詳細 [22 §10.21.9](22-global-01070604-store-paths-and-dispatch-followup.md)。DFF8=5 writer、0x0010C4B0 caller、R4入力元はいずれも未解決。



### 1.31 Round 69 — 0x000FA1C4固定source table全件scan

- 0x0F4000–0x0FFFFFの3 listing chunkで0x000FA1C4へのliteral xrefを計35箇所確認。35 callsiteは29種類の固定source baseを使用する。
- 各baseのindex 0..20、合計609 recordをbig-endian byteへ展開。record[0] == 0x05は0件で、確認した固定ROM table群からDFF8=5を供給するentryはない。
- DFFA側record[2]に05がある場合も、DFF8 sourceとは別fieldとして扱う。
- これは確認した35 callsite／29 fixed baseに限定した結果。全ROMの別writerやcomputed baseの不存在を示さない。
- 詳細 [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.32 Round 69 — 0x0F帯のDFF8 setterとmode遷移

- 0x000F3B14/0x000F3B6Aはroutine local R11=1をDFF8へstoreするmode1設定経路。DFFAにはbyte[0x00421563]をstoreする。
- 0x000F5F2EはDFF8==1かつDFFA==5のgate後にDFF8=2をstoreするmode遷移。
- 0x000F9758/0x000F975Aはbyte[0x00421570]==0の分岐でDFFA=4、DFF8=1を設定する。
- 今回確認した3経路はDFF8=5を生成しない。0FAD領域は再検索で直接store siteを確認できず、writer候補に含めない。
- 詳細 [22 §10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.33 Round 69 — 0x10C000–0x10FFFF帯DFF8 writerのprologue照合

- 0x0010C78Cはroutine prologueでR11=1、0x0010D7A8/0x0010D7EAはR14=1、0x0010D874もR14=1、0x0010DA64/0x0010DD5E/0x0010DD72/0x0010DF42はR13=1をstoreする。
- 0x0010E244/0x0010E574/0x0010E61E/0x0010E926はR12=1、0x0010E9FC/0x0010EA3EはR14=1。0x0010F2BE/0x0010F35Cと0x0010FCA8もprologue上1をstoreする。
- したがって上記siteはmode5 writerではない。未判定のR13/R12 storeを推測で1と分類せず、個別にdef-useを追う。
- 詳細 [22 §10.21.12](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.34 Round 69 — 0x0010C4B0 R4引数の型を明確化

- 0x0010C4B8はR4下位byteをstackへ保存し、0x0010C4BA–0x0010C4BCで読み戻してbit7をmaskする。
- 0x0010C4E0–0x0010C4E6でmasked byteをunsigned化して0x00137524へR4として渡す。
- 0x0010C4F0は0..127の値をlongとして0x0043E1D0へstoreする。
- callerはR4にpointerではなくbyte値を渡す。call直前のbyte生成元／意味は未解決。詳細 [22 §10.21.13](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.35 Round 69 — 16-bit relative function-offset snapshot scan

- manifest内10 snapshot＋baseline-before-part-01.binの全11点で、C4B0、04B0、byte-swapped B0C4のraw byte一致は0件。
- これは保存RAM像内の3候補patternの不在に限る。runtime生成、別base、別encoding、未採取時点のdispatch経路は否定しない。
- 詳細 [22 §10.21.14](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.36 Round 69 — 0x00137524 table lookupとreturn 16 gate

- 0x00137524はR4をindexとして、0x0106BE04 + signext16(36*R4) の36-byte entryを選ぶ。
- entry+2 byteのbit6がclearならR0=16でreturn。bit6がsetならentry+0x1C..+0x23の8 bytesをR5 destinationへcopyし、別status pathを返す。
- 0x0010C4B0はSP+4をR5に、7-bit化したR4 indexを渡し、return lowword !=16ならE1D0へ同indexをlong Storeする。
- よってE1D0 writerの追加gateは、選択されたtable entry+2 bit6がsetであること。製品上のbit名とentryの意味は未確定。
- 詳細 [22 §10.21.15](22-global-01070604-store-paths-and-dispatch-followup.md)。



### 1.37 Round 69 — 0x0010C4FA tail-callと0x001DCA74 source table

- 0x0010C4FAはR8=R4、R9=unsigned byte化した同値をイベントコードとして扱う別routine。
- exit 0x0010C9B8–0x0010C9D0でR4=0x001DCA74、R5=R8を設定し、0x000FA1C4へtail-callする。
- 0x001DCA74の21 entryは、index 0..5がDFF8=00／DFFA=FF、index 6..20が全FF sentinel。mode5 sourceはない。
- dispatchで列挙されたevent values 9/10/11/16/17はsentinel、39/40はhelper上限20を超えるため、この経路の実行分岐からDFF8=5は供給されない。
- 0x0010C4FAは0x0010C4B0とは別routine。caller関係は未確認。詳細 [22 §10.21.16](22-global-01070604-store-paths-and-dispatch-followup.md)。




### 1.38 Round 69 — DFF8 writerの値と分岐条件の追加確定

- `0x001084DE` は `0x001084BA` でR13=`0x420B0009` をロードした後のbyte storeであり、DFF8へ `0x09` を書く。storeはR0==1の条件経路。
- `0x0010C790` はroutine `0x0010C4FA` 内。R11は `0x0010C526` で1に設定され、storeまで再定義されない。R4==0経路でDFF8へ `0x01` を書く。
- よって、この2 writerはいずれもmode=5の供給元ではない。
- `0x0010C4FA` は `0x0010C4B0` とは別routineであり、caller関係を示す証拠ではない。
- 詳細: [22 §10.21.10–10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md)。

### 1.39 Round 69 — 0x00113244 callback tableと上位caller

- `0x001124FC` は `R14=0x0043E194` を使い、`byte[0x0043E195]` をindexとして `0x001DCE4C` の35-entry／12-byte-stride callback tableを選択する。
- table index 28の `+0x00` callbackは `0x00113244`。index 31は `0x001132DE`。index 35以上はcallbackをcallしない。
- record `+0x08` byteがnonzeroの場合はfallback `0x00115BD2` を先にcallし、その後 `+0x00` callbackをcallする。zeroの場合はcallbackのみ。
- `0x001169AC` 内の `0x001169BC` が `0x001124FC` の直接callsite。先に `0x0012C9CC`、`0x000BDE76` をcallする。routineは `0x001169A4` からloop内で反復される。
- `0x00113244` は引き続き `R4=long[0x0043E1D0]`、`R5=long[0x0043E1BC]` を `0x00137A38` へ渡す。従ってE1D0 writer `0x0010C4B0` との静的data dependencyはある。
- 今回decodeした35-entry tableの `+0x00`／`+0x04` pointerには `0x0010C4B0` は存在しない。このtableは `0x00113244` のcallerを説明するが、`0x0010C4B0` のcaller evidenceではない。
- `0x0010C4B0` のregister-indirect caller／R4生成元、`0x0043E195` writer、`0x001169AC` loopの上位起動元、両routineのruntime orderingは未確認。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.40 Round 69 — 0x0043E195 selector byteの直接store候補

- 0x0043E195への直接store候補を7 site確認: 0x0010895C=34、0x001091B2=15、0x0010A478=15、0x0010A4CC=15、0x0010AF32=31、0x0010BD6A=33、0x00111142=9。
- 複数siteでE194 byteのbit0をsetし、その後E195 selector byteを書き換える命令列を確認。
- これらはselector writer候補であり、製品イベント名・上位caller・dispatcher消費時点は未確定。
- selector writerの発見は0x0010C4B0のcaller発見を意味しない。R4 producer／indirect caller追跡を継続。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.41 Round 69 — selector writer追加5 site

0x0043E195の直接store siteを追加確認: 0x00110596=4、0x0011081A=12、0x001108AC=10、0x0011098E=14、0x00110B70=0。0x00110B70は0x00111164の戻り値がnonzeroの分岐経路でのみstoreする。

確認済みselector store候補は合計12 site。固定値28は現時点の12 siteに含まれない。index 28のwriterが未発見であることを示すだけで、全ROMに存在しないとはいえない。詳細は23-round69-10c4b0-caller-recheck.md。


### 1.42 Round 69 — selector store site追加14件

0x10C000-0x10FFFF listingから0x0043E195への直接storeを14 site追加確認: 0x0010C5A6=29、0x0010D73C=4、0x0010D7DA=23、0x0010D90E=23、0x0010DAA8=23、0x0010DDA4=23、0x0010DF86=23、0x0010E288=22、0x0010E5AE=25、0x0010E662=22、0x0010E99A=25、0x0010EA2E=23、0x0010EC0E=4、0x0010FE64=32。既確認12 siteと合わせ26 site。今回分にも固定値28はない。これは調査済みsiteに限る結果であり、全ROMの不在証明ではない。詳細は23-round69-10c4b0-caller-recheck.md。


### 1.43 Round 69 — ROM listing 0x100000–0x17FFFF literal横断scan

- 0x4000-byte listing chunk 32個（0x100000–0x17FFFF）で `0043E194` の明示literal検索は0件。
- 同範囲で `0x0010C4B0` を指す明示関数ポインタliteral／直接xrefは検出できていない。`C4B0` の他の一致は別listing address（例: 0x0012C4B0等）で、target pointerではない。
- これは明示literal検索の結果に限定され、register-indirect call、RAM callback slot、computed targetを否定しない。
- 既確認selector direct store siteは26件のまま。selector=28の固定値writerは未発見。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.44 Round 69 — indirect call scan pilot

- 0x10C000–0x10FFFF listingから `JSR @Rn`／`JMP @Rn` を256箇所抽出。
- `0x0010C4B0` 内の `0x0010C4E4` はR3=`0x00137524`へのhelper callであり、C4B0へのcallerではない。
- 近傍確認した他のindirect call（例: 0x0010D4B4／0x0010D4BC）はR13経由だが、targetがC4B0である証拠はない。
- このpilotではC4B0 targetと確定したsiteは0件。全256箇所のtarget def-use完了を意味しない。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.45 Round 69 — 近接chunkのC4B0 literal再確認

- private ROM listingの0x108000–0x10BFFF、0x10C000–0x10FFFF、0x110000–0x113FFFで `= 0010C4B0`／`.word 0010C4B0` は0件。
- この結果は当該3 chunkの明示literalに限る。table entry／RAM callback slot／computed targetは未調査。
- private-data repositoryのGitHub code search（default branch）でもC4B0表記は0件だったが、split-ROM branch全体の網羅検索とはみなさない。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### 1.46 Round 69 — indirect-call target部分def-use

0x10C000–0x10FFFFの256件から代表箇所を調査。0x10C01A/02C/036/068、0x10C868/896/9B4、0x10CA62はtarget registerがPC-relative literal由来で固定関数へ解決し、いずれも0x0010C4B0ではない。R11経由も0x10CEC4で0x0013768E、0x10CFC0で0x0013762Cをロードする例を確認。256件全体の監査ではなく、C4B0 caller未特定は維持。詳細は23-round69メモ。

### 1.47 Round 69 — R8/R10/R13 target追加解決

R8 callsite群（0x10C3B6/0x10C418/0x10C45E）はR8=0x001361D6、R10 callsite群（0x10D22A等）は関数内でR10=0x0013B08A、R13 callsite群（0x10D4B4/BC/56C/580）はR13=0x0013AF14と確認。いずれも今回追跡した経路ではC4B0ではない。256件全体の解析ではないためcaller未特定は維持。詳細は23-round69メモ。

### 1.48 Round 69 — R9/R12/R14 indirect-call確認

0x10C000–0x10FFFFではR9/R12/R14をtargetとするJSR/JMPはR9の0x10EBC6 1件のみ。R9は0x10EAC6で0x000C91F8をロードしておりC4B0ではない。R12/R14 target callは0件。対象chunk限定でありcaller未特定は維持。詳細は23-round69メモ。

### 1.49 Round 69 — 隣接chunkの間接callパイロット

0x100000–0x103FFFと0x110000–0x113FFFを走査。直接literal 0x0010C4B0は両chunkで不検出。確認したR12 targetは0x000CF3EC / 0x000CED52、R13 targetは0x000CF044で、いずれもC4B0ではない。0x100C80近辺のR13群はtarget未解決。全間接callのdef-use監査ではないためcaller未特定を維持。詳細は23-round69メモ。

### 1.50 Round 69 — 0x100C80 R13解決

0x100BF4開始の関数で0x100C0EがR13=0x000CED52を設定。0x100C80等の同関数内JSR @R13群はこの固定targetでありC4B0ではない。0x100C32–0x100C3AにはBRAF相対分岐テーブルがあり、関数ポインタJSRとは別扱いとする。詳細は23-round69メモ。

### 1.51 Round 69 — 相対分岐テーブル解決

0x100C3A BRAFのテーブル基点0x100C58、基準PC0x100C3E。index 0–9の分岐先は0x100C6C, 0x100C70, 0x100C74, 0x100C7C, 0x100C8A, 0x100CA4, 0x100CB2, 0x100CC0, 0x100CCE, 0x100D2E。index>=10は0x100D40へ。第2テーブル(0x100EA0 BRAF)は基点0x100EAC、基準PC0x100EA4、分岐先0x100EC0, 0x100EC4, 0x100EC8, 0x100ECC, 0x100EDC, 0x100EEC, 0x100EF0, 0x100EF6, 0x101002, 0x101018。C4B0への接続は未確認。詳細は23-round69メモ。

### 1.52 Round 69 — 0x104000–0x107FFF pilot scan

0x104000–0x107FFF listingにC4B0明示リテラル一致は0件。間接呼出し命令は333箇所抽出したが、全件のtarget def-use監査ではない。冒頭の一部ではR2=0x000CF044、R3=0x000D1060/0x001068A4、R11=0x000BED0Aを確認し、C4B0ではない。R12の初期定義はchunk境界前の可能性があり未解決。詳細は23-round69メモ。


### 1.53 Round 69 — 0x118000–0x11BFFF indirect-call pilot

- 0x118000–0x11BFFF listingからJSR/JMP @Rnを487箇所抽出。全件のtarget解決ではなく、個別routineの一部を確認。
- 0x00118022 routineのR12/R14は0x000C7CE6/0x000C7C90、0x00118106 routineのR12は0x0011C03C。今回確認したcallsiteはC4B0ではない。
- 0x001186E4 routineのR13/R14は0x00042D94/0x00042E5C。線形listing上の0x0011879E stack loadは該当call pathを通らず、R13 targetのreaching definitionではない。call delay slotでR4=R15となる。
- これらの個別確認は0x0010C4B0 callerを発見していない。未解決callsite、他chunkのcallback経路は残る。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.54 Round 69 — 0x11C000–0x11FFFF indirect-call pilot

- 151個のJSR/JMP @Rnを抽出。135箇所はPC-relative literal targetを抽出でき、C4B0一致なし。13箇所は100行以内の直近定義を得られず未解決。
- R11の3 callsite（0x0011EA6E/0x0011EAD4/0x0011EAE0）は線形上のstack restoreをreaching definitionと誤認しやすいが、branch pathはrestoreを通らず、R11=0x000ACC8C。C4B0ではない。
- 今回はpilotであり、全151箇所の全path def-use完了ではない。C4B0 caller／R4 producerは未特定。
- 詳細: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.55 Round 69補足 — 0x11C000 chunkのR11 callsites解決

前項の100行後方探索で未解決だったR11 callsite群をfunction prologueまで追跡。`0x0011E23E`（R11=`0x000ACC8C` at `0x0011E24C`）と `0x0011E350`（同target at `0x0011E360`）のroutine内でR11は再定義されず、callsitesのtargetは `0x000ACC8C`。R4 delay-slot valueは18/19。従ってこのchunkのpilotでC4B0 targetは確認されていない。詳細は [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.56 Round 69 — VBR+0xFC mediated indirect-call candidate

0x124000–0x127FFF chunkのR8 callを再抽出し9箇所に訂正。R8=0x00134FA8の前半4箇所は固定target。後半5箇所はR8=0x000423E8、R4=20。0x000423E8はVBR+0xFCからlongwordを読み、その値へJMPするため、VBR+0xFCが0x0010C4B0ならC4B0 caller経路となる可能性がある。VBR+0xFC実値は未取得で、現段階では仮説。詳細 [24-round69-120000-127fff-indirect-callback-audit.md](24-round69-120000-127fff-indirect-callback-audit.md)。


### Round 69補足 — VBR+0xFC vector target follow-up

`0x000423E8`は `long[VBR+0xFC]` を読む（MOV #-4後のEXTU.Bによりoffsetは0xFC）。低位vector tableの `0x000000FC` は `0x00040B18`。VBR=0ならそこへdispatchし、handlerはsecondary table index 14から `0x000418A0` を選ぶ（Round72で訂正。`0x000414F0`はindex13）。VBR=0はruntime未確認。Round70で正しいopcode `4n2E/4n27` による全126 chunk VBR write auditを完了し、実行可能と確定したVBR writeは未検出（候補wordの実行性は未確定）。詳細 [25-round69-vbr-fc-vector-followup.md](25-round69-vbr-fc-vector-followup.md)。


### Round 69補足 — VBR vector handlerの二次dispatch

VBR=0の場合の候補pathをさらに追跡。vector slot 0xFC→0x40B18、handler secondary table index 14→0x414F0、0x414F0→0x41BD0。0x41BD0はR13-based state/descriptor arrayを更新し、調査したbody内でC4B0 callなし。VBR=0自体は未確定。詳細 [25-round69-vbr-fc-vector-followup.md](25-round69-vbr-fc-vector-followup.md)。


## Round 69 candidate update (2026-12-12)

- Highest-priority signature-compatible indirect call: `0x00154108 JSR @R3`. R3 is loaded from runtime callback slot `0x01079CF0`; R4 is one input byte from `0x01079CCD`; R5 is output pointer `0x01079A25`.
- Callback slot setter: `0x0015251C → 0x00153AEA → 0x001540BA`; RTS delay slot at `0x001540BE` stores caller-supplied R4 into `[0x01079CF0]`. The setter caller and actual R4 value remain unknown.
- C4B0's R4-byte/R5-output-buffer signature matches, but registration of `0x0010C4B0` is not proven. Treat as strong candidate, not confirmed caller.
- Detailed evidence and next steps are in [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md).


- Additional R4 provenance for the `0x00154108` candidate: `0x0015405A` appends caller R5 byte to `0x01079CCD+count` (count at `0x01079CEF`, capped at 34); `0x00154108` reads that byte into callback R4. The external append caller remains unknown.


- Index-28 distinction: `0x0011214E` and `0x001121E2` can enqueue event code 28 through `0x000C91F8` (payload slot `0x00421104`); this does not write selector `0x0043E195`. The selector writer remains unknown.
- Dispatcher index 28 uses record `0x001DCF9C` (+0=`0x00113244`, +4=`0x001121E2`, +8=`0x01000000`); E194 bit0 must be clear, E196 zero, and E195 below 35. The nonzero +8 flag triggers `0x00115BD2` before and `0x00115BF0` after callback.
- All 10 RAM snapshots have E194=0 and E195=0.


- Confirmed Store: `0x0010C4B0` conditionally writes `R14=(R4&0x7F)` to `0x0043E1D0` at `0x0010C4F0`; gates are E23A=58, E23B=0, E1A8 bit0 clear, and `0x00137524` return !=16. C4B0 uses a local stack buffer for the helper and ignores caller R5.
- Confirmed consumer: `0x00113244` loads E1D0 into R4 and E1BC into R5, then calls `0x00137A38`. Static data dependency confirmed; execution order remains conditional on E195=28 and dispatcher gates.
- All ten snapshots have E1D0=0 and E1BC=0.

- C4B0 gate polarity corrected: `TST #1,R0; BF` requires E1A8 bit0 **clear**, not set.

- Candidate R4 producer path refined: `0x0015405A` appends caller R5 bytes to `0x01079CCD`; `0x00154108` reads them into R4 and calls `long[0x01079CF0]`. Callback registration chain is `0x0015251C→0x00153AEA→0x001540BA`; actual callback pointer and external caller remain unknown.


### 1.57 Round 69 — callback invoker 0x001540E4のcallerと登録経路

- `0x001540E4`への直接literal/JSR edgeをROM listing `[0x100000,0x180000)` の32 chunkで照合し、`0x00153312→0x00153314`、`0x00153A04→0x00153A06`、`0x00154736→0x00154738` の3 callsiteを確認。caller routine entryはそれぞれ `0x00153274`、`0x0015351A`、`0x00154688`。
- `0x001540E4`は`long[0x01079CF0]`のcallback pointerを読み、nonzeroなら`byte[0x01079CEF]`件のinput byteを`0x01079CCD`からR4へ渡す。R5は`0x01079A25`から始まるoutput cursorで、各iterationで20 byte進む。loop後にcountをzeroへ戻す。
- append/reset routineのentryは`0x0015405A`（`MOV #34,R2`）。`0x0015405C`はentry直後のprologue命令であり、従来のroutine entry表記を訂正した。full caller auditで8 callsite（6 literal-load＋2 direct BSR）、7 caller routineを確認。caller R5 byteをinput bufferへ追加し、R4=0の経路ではcountをresetする。詳細は§1.58。
- callback setterは`0x0015251C→0x00153AEA→0x001540BA`。`0x001540BA`のRTS delay slot `0x001540BE`がcaller R4を`[0x01079CF0]`へstoreする。2 trampolineはR4を変更しないため、登録値はsetter entry時のR4。setter callerとR4生成元は未解決。
- 32 chunkのliteral/halfword pair照合では`0x00153AEA`のreferenceは`0x0015251C`、`0x001540BA`のreferenceは`0x00153AEA`、`0x001540E4`のreferenceは上記3 callsite。`0x0015251C`を指す明示literal／`0015 251C` pairは未検出。register-indirect／RAM callback経路は未否定。
- `0x00154108`はinvoker内のcallback callsiteであり、`0x0010C4B0`へのcallerとは未確定。`0x01079CF0`のruntime valueが確認されるまでC4B0はsignature-compatible candidateに留める。詳細根拠は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### 1.58 Round 69 — 0x0015405A append/reset caller full audit

- `0x0015405A`へのstatic callsiteは計8箇所。literal-load経由が`0x001532CA`／`0x0015330E`／`0x0015353C`／`0x001546B6`／`0x00154D84`／`0x00154E38`、direct BSRが`0x00154260`／`0x00154380`。caller routineは`0x00153274`／`0x0015351A`／`0x00154688`／`0x001547AA`／`0x00154DE6`／`0x00154204`／`0x00154304`。
- `0x001532CA`と`0x001546B6`はR4=0、R5=0のcount reset path。`0x0015330E`はR4=R12、R5=6。`0x0015353C`はR4=R11、R5=R11。
- `0x00154260`はR4=entry R4+6、R5はrecord `+0x2C` wordが3なら2、それ以外0。`0x00154380`は同じくR4=entry R4+6、R5は同fieldが3なら3、それ以外1。
- `0x00154D84`はR5=4だがR4は先行helper callでclobberされ得る。`0x00154E38`はtail JMPでR5=5だが、R4は`0x00154EEE` helperで変更され得る。両pathのappend/reset区分は未確定。
- 全126 ROM chunkのliteral scanで`0x0015405A`の6 literal refsを確認。対象中間32 chunkのdirect BSR scanで2 siteを確認。runtime indirect/computed callerの不存在を意味しない。詳細は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### 1.59 Round 69 — callback slot initialization

- `0x001514B4`は`0x001514B8`で`0x001526D0`をindirect JSRする。`0x001526D0`は`0x001526E2`でinitializer `0x00152836`をBSRする。
- `0x00152836`は`0x00152848`で`long[0x01079CF0]=0`をstoreする。これはcallback slotのclear writer。setter storeは`0x001540BE`、invoker readは`0x001540EE`であり、3者を別々に確認した。
- `0x001514B4`の上位caller、slot clear後にsetterが実行される順序、runtime slot valueは未確認。slot clear pathはC4B0登録の証拠ではない。詳細は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### 1.60 Round 69 — callback candidate R4 provenance refinement

- `0x0015351A`の2 caller（`0x00152030`／`0x00152092`）へ渡るR4は `0x00153ADA→0x00155ED4` 経由の `0x0107A010`。155ED4はそのアドレスliteralを返す。15351Aは `long[long[0x0107A00C]+4]` へ保存し、初期化後のpointer関係では `[0x0107A014]=0x0107A010`。従って、この経路はstate pointer設定でありC4B0 callback targetの証拠ではない。
- `0x00153274`のcaller `0x0015195A` はR4=`0x010781CC`、R5は上位caller由来。
- `0x00154688` は `0x001524F6`／`0x00152504`／tail-JMP stub `0x0015342A` から到達し、`0x00154738`でcallback invoker `0x001540E4`を呼ぶ。slot実値は未確認。
- setter `0x0015251C→0x00153AEA→0x001540BA` が `[0x01079CF0]` に保存するのはsetter entry時のR4。object+4から取得したR0ではない。setter callerとR4 sourceは未解決。
- `0x0015234A` の `[0x0015251C]=D32C432B` はコードword表示であり、0x0015251Cへのpointer xrefではない。static ROM caller未発見は維持する。
- C4B0 callerは依然未確定。詳細根拠: [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


- 保存RAM画像11点の全byte offset BE32 scanで `0x0015251C`／`0x001540BA`／`0x0010C4B0` は0 hit。ただし画像は `0x00420000` 基点の256 KiB範囲で、slot `0x01079CF0` を含まないため、runtime slot値の観測ではない。詳細は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


### 1.61 Round 69 — 0x00151940 input-processing caller

- `0x00151940` routineは`0x0015195A`で`0x00153274`をindirect JSRする。R4=`0x010781CC`（`0x00151944` literal load後にstack保存し、delay slotで復元）、R5=caller entry R5。
- `0x00151940`のabsolute literal xrefはROM listing `[0x100000,0x180000)`の32 chunkで未検出。direct BSR targetも近傍chunkで未検出。split-halfword／BRAF／RAM callback経路は未監査で、upper callerは未解決。
- これは`0x001540E4`へ至るinput-processing path。setter `0x0015251C`のcallback target R4 dataflowとは別であり、C4B0登録の証拠ではない。詳細は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。

### 1.60 Round 69 — 1486EC descriptor candidate type check

- `0x0010244E`／`0x001031B2`は16 descriptor（`0x0043E604..0x0043E85C`, stride `0x28`）の`+12`へ`0x00102488..0x00102500`のflag-clear handlersを設定する。
- ただしdescriptor `+4`はhelper `0x000CEE76`の戻り値`0x0043E098`をbyte化した`0x98`であり、`0x001486EC`が使うbuffer pointerではない。helper targetも`0x000CEE76`で、1486ECではない。
- よってこのdescriptor familyは1486ECのR6 objectと同一型とは認定しない。R6 object producerと同型の+12 writerは未解決。詳細は[23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md)。


## Round 71 — callback setterとVBR dispatch（2026-12-13）

### 確認済み

- Setter chain `0x0015251C → 0x00153AEA → 0x001540BA` はR4を変更しない。最終的に `0x001540BE` のdelay slotがentry R4を `[0x01079CF0]` へ保存する。
- `0x0015234A` のPC-relative loadは `0x0015251C` の先頭命令word `0xD32C432B` を読むものであり、`0x0015251C` function pointerの参照ではない。
- RAM callback slotのtarget sourceは `long[0x01079CF0]`。VBR dispatcher `0x000423E8` のtarget sourceは `long[VBR+0xFC]`。両者は別のindirection機構である。
- `0x001247E8` からの既知5 callsiteはR4=20でVBR dispatcherを呼ぶ。ただしvector targetはruntime値依存。

### 未確認

- `0x0015251C` のcaller、setter entry R4の生成元と実値。
- `[0x01079CF0]` の実行時登録値。
- VBR runtime値および `[VBR+0xFC]` の実target。
- RAM slotまたはVBR vector targetが `0x0010C4B0` であること。
- C4B0 writer、E1D0 reader、E195 selectorの実行時順序。

### 判定・確度

setter chainのR4保持と2種類のindirection sourceの違いは静的命令列から確認できる（確度: 高）。一方、caller・登録値・runtime target・C4B0接続は未確認であり、推定で補完しない。Round 70の全域xref監査は再実施していない。

詳細根拠: [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md)。


## Round 72 — VBR vector #63 default handler path（2026-12-13）

### 確認済み

- ROM vector tableの `0x000000FC` はbig-endian longword `0x00040B18`。VBR=0の場合、`long[VBR+0xFC]` のROM default entryは `0x00040B18`。
- `0x000423E8` はR0=`0xFFFFFEF1` markerを作り、`long[VBR+0xFC]` を読みindirect jumpする。wrapper内でR4を変更しない。
- `0x00040B18` はcaller R13を保存後、`0x00040B4E` でliteral `0x00040770` をR13へloadして置き換える。caller側R13（`0x001247E8`ではstack-local）はhandler descriptorとして使われず、R4は引き継がれる。
- `0x00040B18` はmarkerからhandler table index 14（byte offset `0x38`）を選ぶ。longword `long[0x0004069C]=0x000418A0` が正しいtarget。index 13の `long[0x00040698]=0x000414F0` と取り違えない。
- VBR=0 default target `0x000418A0` は `0x00041A44` をcallし、context `[R12]` と `word[context+8]` を検査する。下位nibbleがzeroの分岐ではR4=20が `0x000420B8` call時にR3として渡され、table／record state処理に使われる。R13=`0x00040770`のROM descriptorはR12 context=`0xFFFFF170`、record table base=`0xFFFFF1B4`、list/state pointer=`0xFFFFF27C`を保持する。
- `0x000418A0` はstatus bitに応じて `0x00041BD0` をoptional callし、さらに `0x000420B8` を直接callする。`0x000420B8` はtable／recordを更新し、内部の主要callはdirect BSR `0x00042124`。handler return後の `0x00040B90` はR0をresult fieldへstoreするだけで、その値をcallしない。
- `0x000418A0`／`0x00041BD0`／`0x000420B8`／`0x00042124` の確認範囲でcall targetがC4B0になる箇所やRAM callback pointer callは未検出。R11経由のJSRはPC-relative ROM literalで解決できる固定helper call。
- handler復帰後の `0x00041D24` には `long[R13+100]` へのindirect callback gateがある。これはRAM callback slot `[0x01079CF0]`とは別機構で、今回のVBR handler chainから同slotへのaccessは未検出。default R13=`0x00040770`ではtarget slot `long[0x000407D4]=0xFFFFFFFF`。startupの `0x00041E94` は `byte[R12+10]`を0初期化し、`0x00041E50` はdescriptor fields `0x000407D8/0x000407DC` がともにFFFFFFFFのためenable flagを1にしない。flag0側は固定routine `0x00042204`でcontextをresetし、`byte[context+8]`のnonzero待ちloopへ進む。
- handler table entry 1=`0x00041538`、entry 13=`0x000414F0`、entry 14=`0x000418A0`。今回のmarkerはentry14のみを選ぶ。entry1／13のroutineをdefault pathへ混同しない。

### 未確認

- 実機runtimeのVBR値と `long[VBR+0xFC]` の値。
- `0x000418A0` が参照するRAM context `0xFFFFF170`、record table `0xFFFFF1B4`、list/state `0xFFFFF27C` のruntime内容とstatus bitの実状態。既存snapshot範囲外。
- return gate flag `byte[0xFFFFF17A]` の実行時値と、default descriptor以外のR13/context設定の有無。
- `0x000418A0` より上位のdispatch／別vector target／runtime callbackの有無。
- `0x0015251C` setter caller、entry R4生成元、RAM slot `0x01079CF0` のruntime値。
- C4B0→E1D0→13244→E195のruntime ordering。

### 判定・確度

ROM vector table、wrapper、handler table entry 14、`0x000418A0` の局所dataflow、およびR4=20が `0x000420B8` へR3として渡されることを静的に確認（確度: 高）。確認したdefault handler chain内にC4B0をcall targetとする箇所やRAM callback pointer callはないが、別target・未追跡経路・runtime callbackを含む不存在は未証明。runtime VBR/vector値が未取得のため、実機の実targetは未確定。

詳細根拠: [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md)。


## Round 73 — callback setterの静的追跡境界とcapture coverage（2026-12-13）

### 確認済み

- Round 69/70で確立済みのsetter chain、clear writer、invoker、`0x0015405A` append callerは既存結論を維持。今回新しいsetter caller／R4生成元は見つかっていない。
- private-data README／manifestで、disassembly listingのchunk coverageは `[0x00000000, 0x00200000)`。slot `0x01079CF0` はこのlisting範囲外であり、listingからruntime slot値は取得できない。
- 既存のPART+ binary snapshotsは262,144 bytes単位。slot `0x01079CF0` を含むcapture windowであると示す資料はない。Round 70で整理済みの `0x00420000–0x0045FFFF` windowもslot addressを含まない。
- 今回の追加照合は既存Round 69/70のxref範囲と重複する確認であり、新しいcaller証拠として扱わない。同じliteral／halfword／direct-branch scanは繰り返さない。

### 未確認

- `0x0015251C` caller、entry R4生成元と実値。
- `long[0x01079CF0]` のruntime登録値と、clear／setter／invokerの実行順序。
- setterが外部/API境界またはcomputed dispatchから呼ばれるか。いずれも現時点では仮説に留まる。
- slot targetが `0x0010C4B0` であるか。

### 次に必要な証拠

- `0x0015251C` entry breakpoint時のPC／PR／R4／stack／直前transfer。
- setter前後およびinvoker直前の `long[0x01079CF0]` runtime capture。
- またはsetter呼出しを定義する外部/API一次資料。

### 判定・確度

現在のlisting／snapshot coverageではsetter caller・登録R4・slot runtime valueを特定できない（確度: 高 — manifestのaddress coverageと既存snapshot windowを確認）。外部/API callerやcomputed dispatchは未証明。C4B0登録も未立証。

詳細根拠: [29-round73-setter-caller-capture-boundary.md](29-round73-setter-caller-capture-boundary.md)。


## Round 74 — VBR return gate flag polarity（2026-12-13）

### 確認済み
- R12=0xFFFFF170のときMOV.B @(10,R12),R0はbyte[0xFFFFF17A]を読む。
- 0x00041D5E–0x00041D62はflagを1と比較し、1ならcallback path 0x00041D8E、1以外ならregister-context restore 0x00041D64へ進む。
- 0x00041E30–0x00041E42にも同じ==1判定があり、1ならlong[R13+100]をcallback targetとしてR1=4でcallした後reset pathへ進む。1以外はcallbackをskipしてreset pathへ進む。
- 0x00041E94 initializerはflagを0にする。default descriptorのcallback setupはR13+104／R13+108の0xFFFFFFFF sentinelにより中断され、0x00041E88のflag=1 storeに到達しない。
- default descriptorのlong[R13+100]も0xFFFFFFFF sentinel。

### 未確認
- 実機runtimeのbyte[0xFFFFF17A]と、handler実行時のbyte[0xFFFFF178]（+8 gate）／context status fields。
- default以外のdescriptorが設定される条件、callback target、flagを1にするruntime path。
- 実機VBR値およびlong[VBR+0xFC]。

### 判定・訂正
byte[0xFFFFF17A] == 1はcallback有効側であり、1以外はcallbackをskipする側。前回の「nonzeroならcallback無効」という説明は誤りとして訂正する。default startupでcallbackが無効なのは、flag初期値0とdescriptor sentinelによるsetup中断が根拠であり、単なるnonzero/zero一般則ではない。

詳細根拠: [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) §9。private-data listing ram-dumps/0x00041D00-0x200.txt（fedbc72e9c1c7a4f5cdfce159b7de32bccb6a144）、ram-dumps/0x00042200-0x200.txt（6565334ef64f84bb56a7c8bf7a97d504d6c1b17a）。


## Round 75 — VBR context+8 gate（2026-12-13）

### 確認済み
- byte[0xFFFFF178]はstartup 0x41EA2で0初期化される。
- helper 0x41BD0はlong[context+0]が指すnode objectのbyte+11をindexとしてrecord/listを更新し、R4<=word[context+6]の場合に0x41C44–0x41C46でbyte[0xFFFFF178]=1をstoreする。条件成立後、list entry wordが0ならword[context+6]=0xFFFFにする。
- return dispatcher 0x41D24はbyte[context+8]を最初に検査し、zeroなら+8 nonzero pathをskip。nonzeroなら0x41D30でclearしrecord/context selectionを進めた後、byte[context+10] callback gateを判定する。
- 0x41E22もbyte[context+8]==1で0x41DB8へbranchする。
- startupはcontext byte+9=1、context byte+11=0を設定。helper 0x41BD0のR2+11はlong[context+0]が指すnode object側のoffsetでありcontext+11とは別。word[context+8]のlow nibble検査（0x418CC）はbyte+9側のlow nibbleであり、byte+8 gateと区別する。
- default descriptor R13=0x40770の+64はrecord base 0xFFFFF1B4、+88はlist/state pointer 0xFFFFF27C。record accessは20-byte strideを使用する。

### 推定
- byte[0xFFFFF178]はrecord/list処理で発生したpending stateをreturn dispatcherへ伝えるgate。ただし正式な製品上の名称は不明。

### 未解決
- 実機context bytes +8..+11とword+8の同時capture。
- 0x41BD0 callerのR2/R4由来とstatus bit 0x10のwriter。
- descriptor +28/+40/+56/+60/+64/+84/+88/+92が指す配列の完全構造、writer、実機データ。
- record table/list stateの各field・node/linkの製品上の意味。

詳細: [30-round75-vbr-context-plus8-gate.md](30-round75-vbr-context-plus8-gate.md)。listing blob SHA-1: 7c5a4f43c8a279cf7466f9462821438d64b96034。


## Round 76 — VBR node status word / shared helpers（2026-12-13）

- Round 75訂正: 0x418CCのstatus wordはword[long[0xFFFFF170]+8]。word[0xFFFFF178]ではない。0xFFFFF178はcontext+8 byte gate。
- 0x41BD0は6 callsite（40E06/40F24/41518/417DE/4186A/418EC）。複数node/record処理から呼ばれるshared helper。
- 0x42010も6 callsite（40F30/410C2/41222/412B0/41358/4167A）を持ち、条件付きでbyte[0xFFFFF178]=1とword[context+6]=R4を更新。
- 0x41BD0も条件付きでbyte[0xFFFFF178]=1を更新する。
- VBR handler 0x418A0はword[long[context+0]+8]のlow nibble==0、R4!=0、bit 0x10 setで0x41BD0をcallする。helper後bit 0x10をclearし、0x0220をORして0x420B8へ進む。
- bit 0x10のwriter、shared helperのobject family、実機stateは未解決。詳細: [31-round76-node-status-and-shared-record-helpers.md](31-round76-node-status-and-shared-record-helpers.md)。


## Round 77 — node status bit 0x0010 writer候補（2026-12-13）

- 0x040000–0x043FFF listing chunk内で、word[object+8]へ0x0010をORする5箇所を確認: 0x410BC、0x4121C、0x412AA、0x41354、0x41674。各々0x42010をcallする。
- 0x410BC/0x4121C/0x412AA/0x41674はmask 0x8040を事前検査。0x41354はmask 0x8000を検査。
- 0x41BD0は別の6 callerからbit 0x10を検査されて呼ばれる。set pathとconsume pathの同一object lifecycleは未確定。
- 詳細: [32-round77-node-status-bit10-writers.md](32-round77-node-status-bit10-writers.md)。


## Round 78 — 0xFFFFF17A (context+10) return-mode flag (2026-12-13)

- Confirmed address mapping: with R12=0xFFFFF170, @(10,R12) is 0xFFFFF17A. It is not 0xFFFFF178 (context+8) or 0xFFFFF179 (context+9).
- At return dispatcher 0x041D24, context+8 is checked/consumed first. Then context+10 is tested at 0x041D5E: zero selects register restore + RTE (0x041D8A); one selects alternate callback/continuation handling at 0x041D8E, bypassing direct RTE.
- Readers: 0x040AAA, 0x040B52, 0x041D5E, 0x041E30, 0x0421C8. Writer 0x041E88 sets 1; initialization at 0x041EA4 clears 0.
- The exact abstract semantics are not yet proven; static control flow establishes only the direct-RTE versus alternate-continuation selector behavior.
- Detail: [33-round78-context-plus10-return-mode.md](33-round78-context-plus10-return-mode.md).
- Caller chain: 0x040C9C calls 0x041E50; R12 is loaded from the system table as the 0xFFFFF170 context pointer. After the routine returns, caller writes context+9=1 at 0x040CBC and jumps to 0x041D24. This supports an initialization/setup role for the +10 set path, without identifying the external trigger.


## Round 79 — alternate return callback slot (2026-12-13)

- 0x041D24 alternate return path loads callback from [R13+100] at 0x041DA4; R1 carries selector 2/3. Related service paths use same slot with R1=1 (0x040AF8, 0x040BEA), R1=4 (0x041E3C), R1=2 (0x0421F8).
- With R13=0x40770, callback slot = 0x407D4, static value 0xFFFFFFFF. No direct writer to [R13+100] was found in current 0x040000–0x043FFF listing chunk; runtime installation unknown.
- 0x041E50 uses system-table +104/+108 to link and initialize an object, allocates 36 bytes via 0x041FC8, then sets context+10. Exact object role and callback provider are unconfirmed.
- Detail: [34-round79-alternate-return-callback-slot.md](34-round79-alternate-return-callback-slot.md).


## Round 80 — system-table pointer map and RAM layout (2026-12-13)

- R13=0x40770 system table +64 -> 0xFFFFF1B4. Return dispatcher 0x041D4A loads this record table, calculates records at 20-byte stride, and reads record+12 as saved stack/frame pointer at 0x041D5C.
- System table +88 -> 0xFFFFF27C. Initializer 0x041E94 uses count from +18 and initializes 8-byte entries, clearing longwords at +0 and +4 for each entry.
- The same initializer handles several RAM regions from system-table pointer/count descriptors, confirming a common RAM-layout descriptor mechanism.
- Entry field semantics, runtime population, and relationship to node status objects remain unresolved.
- Detail: [35-round80-system-table-record-list-layout.md](35-round80-system-table-record-list-layout.md).


## Round 81 correction — VBR record/state structures (2026-12-13)

- Correction to Round 80: system-table+88 -> 0xFFFFF27C is a single state structure (at least 20 bytes accessed; total size unknown) (fields +0/+2/+4/+8/+10), not an 8-byte-entry array.
- System-table+92 at 0x407CC is a separate optional pointer, statically 0xFFFFFFFF. If valid, it addresses count(+18) 8-byte entries; its runtime target/writer is unknown.
- 0xFFFFF1B4 remains a 20-byte record array. record+16 is decremented at 0x041652–0x041656. When zero, helper 0x041C64 transfers selector/counter fields between records and the 0xFFFFF27C state object.
- In 0x041C64, zero selector values route to the +88 state object; nonzero values select 20-byte records. The helper adds source +16 to destination +16, copies selector words +0/+2, and clears source +0.
- Product-level meanings of selector/counter fields are unknown. Detail: [36-round81-vbr-record-counter-and-state-object.md](36-round81-vbr-record-counter-and-state-object.md).


## Round 81 refinement — structural extent

- The +88 target 0xFFFFF27C has initialized fields +0/+2/+4/+8/+10, but helper 0x041C64 also accesses +16. Its total structure size is unknown; describe it as a state structure with a +16 field access, not a 12-byte structure.
- 0x041CC4 clears the longword at record+0, covering both selector halfwords +0/+2.
- A direct-store scan of 0x040000–0x043FFF found no direct store to system-table+92; indirect/computed writers and other ROM regions remain unverified.


## Round 82 — record+12 saved stack pointer writers (2026-12-13)

- Confirmed writers in the 0x040000–0x043FFF listing: 0x040AE8, 0x040B66, and 0x0414C4 each store R15 to +12 of the record pointer loaded from long[context+0].
- All three paths set context+9=1 and transfer to dispatcher 0x041D24. Dispatcher 0x041D5C loads long[record+12] into R15 before register restore/continuation.
- Thus record+12 is a live saved-stack-pointer field, not merely an initialized or passive record member. Detail: [37-round82-record-stack-pointer-writers.md](37-round82-record-stack-pointer-writers.md).


## Round 83 — record+12 entry-path comparison (2026-12-13)

- 0x040A70→0x040AE8 and 0x040B24→0x040B66 share initial gates: context+10 callback mode, saved-status mask 0xF0, and context+9. In both, the record+12 save requires callback mode not taken, mask clear, and context+9 zero.
- Their non-save/alternate branches differ; exact vector identity is not established.
- 0x041430→0x0414C4 has separate checks: saved-status values, context+9, context+8, and context+4. At 0x0414BA it sets context+9=1; if context+4 is nonzero, it saves R15 to selected record+12.
- context+8 (0xFFFFF178), context+9 (0xFFFFF179), context+10 (0xFFFFF17A) remain distinct fields.
- All writer paths converge on 0x041D24; dispatcher reads record+12 into R15 at 0x041D5C.
- Detail: [38-round83-record-save-path-comparison.md](38-round83-record-save-path-comparison.md).


## Round 84 — context+8/+9/+10 access inventory (2026-12-13)

- +8 (0xFFFFF178) is the pending-work/dispatch gate: dispatcher consumes/clears it; helper paths set it.
- +9 (0xFFFFF179) is conservatively labeled entry/dispatch state byte. Several paths set it before dispatch and dispatcher clears it, but the full role is not yet proven.
- +10 (0xFFFFF17A) selects callback/continuation behavior; set by 0x041E88 after object setup and cleared by reset at 0x041EA4.
- The three offsets are distinct bytes and must not be merged. Wider R12-relative matches are excluded unless R12 provenance establishes 0xFFFFF170.
- Detail: [39-round84-context-byte-access-inventory.md](39-round84-context-byte-access-inventory.md).


## Round 85 — context+8 producer conditions (2026-12-13)

- 0x041BD0 sets context+8 at 0x041C46 if node index R4 is not above context+6; when descriptor entry word+0 is zero, it also writes 0xFFFF to context+6.
- 0x042010 sets context+8 at 0x04207E and stores node index R4 to context+6 when R4 is below the current context+6 limit. If +8 is already 1, it suppresses the update except when context+6 is -1.
- Both read node index from byte[R2+11] and descriptor entry from system-table+60. This ties the pending-work gate to node/index processing.
- Exact semantics of context+6 and the gate's product-level name remain unresolved. Detail: [40-round85-pending-work-gate-producers.md](40-round85-pending-work-gate-producers.md).


## Round 86 — context+6 is the dispatch selector/index (2026-12-13)

- Common dispatcher 0x041D32 reads context+6. If it is -1, it takes no-selector handling. Otherwise it indexes the system-table+60 table, reads a mapped record index, then uses system-table+64 to select a 20-byte record and installs it in context+0.
- 0x041E2A stores a value computed by scanning pending-vector bits into context+6. 0x041C50, initializer 0x041E9E, reset 0x042216, and post-dispatch 0x041DC2 can set it to -1. 0x042082 can store a node index there.
- Best evidence-based label: dispatch selector/index with -1 sentinel. Whether all writers use exactly the same index domain remains unconfirmed.
- Detail: [41-round86-context-plus6-dispatch-selector.md](41-round86-context-plus6-dispatch-selector.md).


## Round 87 — selector map at 0xFFFFF19C (2026-12-13)

- System-table+60 -> 0xFFFFF19C. Initializer 0x041EC8–0x041EDA clears a count(+6)-sized array, each entry 4 bytes with word+0 and word+2.
- Dispatcher uses selected entry word+0 at 0x041D42 as record index into 0xFFFFF1B4. Helpers 0x041BD0 and 0x042010 inspect/update both entry halfwords, establishing two distinct per-entry fields.
- Do not conflate context+6 (selector index) with system-table+6 (entry count).
- Detail: [42-round87-selector-map-entry-layout.md](42-round87-selector-map-entry-layout.md).


## Round 88 — bitmap producers and selector-domain mismatch (2026-12-13)

- +56 pointer -> 0xFFFFF17C is an 8-longword bitmap cleared at 0x041EB2–0x041EC0. Helpers 0x042010/0x041BD0 set/clear bits using node byte+11, byte offset index>>3 and bit index index&7.
- 0x041DCE–0x041E2A scans bitmap longwords and writes computed R10 to context+6. The loop uses upper bound 0xE0 and 32-bit increments; seven longwords (0..24) are reachable, although eight are initialized.
- Critical unresolved mismatch: static system-table+6=6; initializer uses it to clear six 4-byte entries at +60 target 0xFFFFF19C. The bitmap scan's computed index range appears far larger than six, but dispatcher uses context+6 as index into that same table. Need determine runtime table/count mutation, hidden offset/domain conversion, or disassembly/control-flow issue.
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


## Round 89 addendum 2 — node byte+11 lifecycle (2026-12-14)

- Constructor 0x041A5C–0x041AE4 iterates the source table at system-table+28 for system-table+8 entries and copies source word+2 into node byte+10 and byte+11. The source table's writer/domain remain unknown.
- Initializer 0x041E94 sets context/node byte+11 to zero at 0x041EAC and clears per-node byte+10/+11 at 0x041EF6/0x041EF8. Other writers include 0x040D20 (R4), 0x040E96 (zero), and 0x040F2E/0x040F3E (R5).
- 0x040F's replacement sequence clears using the old byte+11 through 0x041BD0 before writing the new value and invoking 0x042010; the no-helper branch writes the new value without bitmap/map work when status bit 0x0010 is clear.
- All six observed 0x041BD0 callsites in this chunk (0x040E06, 0x040F24, 0x041518, 0x0417DE, 0x04186A, 0x0418EC) test object word+8 bit 0x0010 before calling. The helper itself has no zero/range guard and uses 4*(byte+11-1) for selector-map addressing.
- The six 0x042010 callsites remain 0x040F30, 0x0410C2, 0x041222, 0x0412B0, 0x041358, 0x04167A. In five of the latter update paths, bit 0x0010 is ORed into object word+8 immediately before the helper call. This flag appears to gate shared map/bitmap lifecycle membership, but the 1..6 index invariant is not yet proven.
- **Current conclusion:** zero initialization does not demonstrate zero is a valid live selector; the status gate may prevent zero-initialized objects from reaching clear helper. However, neither helper validates byte+11 itself, so safe operation depends on caller-side invariant: helper-reachable byte+11 must be nonzero and within the selector map's valid range.
- **Still open:** source-table word+2 population/domain; complete status-bit 0x0010 lifecycle; teardown cleanup coverage; whether out-of-domain bitmap bits can be generated.
- Detail: [44-round89-bitmap-scanner-domain-and-r13.md](44-round89-bitmap-scanner-domain-and-r13.md).


## Round 89 addendum 3 — static constructor source table (2026-12-14)

- R13 base 0x00040770 has +8 halfword=7 at 0x00040778 and +28 longword=0x0004061C at 0x0004078C.
- Constructor 0x041AB0–0x041AE4 iterates seven 8-byte entries at 0x0004061C. It copies each entry word+2 into node byte+10 and byte+11.
- Source word+2 values are **4, 2, 3, 5, 4, 4, 6** (source word+0 values 1..7). All seven constructor-created node indices are within 1..6. This resolves the static constructor source-table domain.
- Remaining caveat: separate writers 0x040D20 and 0x040F2E/0x040F3E remain to be proven safe. The 0x040F validator permits 0..6, but zero is replaced by object byte+10; that fallback is safe only if the target object was initialized from the known table and byte+10 remains valid.
- Detail: [44-round89-bitmap-scanner-domain-and-r13.md](44-round89-bitmap-scanner-domain-and-r13.md).


### Round 89 clarification — context+11 is not node+11

- Correction: 0x040D20 and 0x040E96 write R12+11 on the context/setup path, not node-object+11. Context+11 is also zeroed by 0x041EAC.
- Node-object byte+11 writers in this chunk are constructor copy 0x041AE4, per-node initialization 0x041EF8, and update stores 0x040F2E/0x040F3E. Keep the context byte and node field separate.


## Round 89 addendum 5 — node selector range and bitmap unlink semantics (2026-12-14)

- System-table +52/+56/+60 resolve to context 0xFFFFF170, bitmap 0xFFFFF17C, and selector map 0xFFFFF19C. Thus 0x040D20/0x040E96 write context+11, not node+11.
- Node byte+10 writers in this listing: constructor 0x041AE2 and initialization 0x041EF6. No normal runtime writer was found. Node byte+11 writers: constructor 0x041AE4, initialization 0x041EF8, and 0x040F2E/0x040F3E.
- 0x040F validates R5 in 0..6; nonzero values are 1..6. Zero is replaced by node byte+10, whose seven constructor values are 4,2,3,5,4,4,6. Therefore the identified update path preserves a valid 1..6 selector for the seven-node pool.
- 0x041BD0 does not always clear the bitmap bit: after updating map/record links it clears the bit only if selector-map entry word+0 is zero. This is shared-reference behavior, not unconditional cleanup. 0x042010 sets the bit only when map entry word+2 is zero; otherwise it updates the record linkage.
- All six observed 0x041BD0 callers test node word+8 bit 0x0010 first. The 0x040F replacement path clears using the old selector before writing/setting the new selector.
- **Status:** index range is supported for constructor-created nodes and the known update writer. Remaining work: prove all unlink/teardown paths call 0x041BD0 when necessary, and validate last-reference behavior for selector-map entries.
- Detail: [44-round89-bitmap-scanner-domain-and-r13.md](44-round89-bitmap-scanner-domain-and-r13.md).


## Round 89 addendum 6 — selector lists and bitmap meaning (2026-12-14)

- Selector-map entry consists of head (word+0) and tail (word+2). Set helper 0x042010 appends a node to a doubly linked list: node word+0=next, word+2=previous. Empty list inserts set both head/tail and set bitmap; nonempty list appends via old tail and preserves bitmap.
- Clear helper 0x041BD0 unlinks node from the list, updates previous.next/head and next.previous/tail, then zeros node link pair. It clears bitmap only when map head becomes zero. Thus bitmap bit represents a **non-empty selector list**; it is set on first insertion and cleared on last removal.
- Selector-map entries are zero-initialized at 0x041ECA–0x041ED8; node link pairs are zero-initialized at 0x041EEC–0x041EF8. This is consistent with empty-list initialization.
- All six observed clear-helper callsites gate on node word+8 bit 0x0010; insertion paths set that bit before calling 0x042010. This flag is consistent with list-membership state.
- Remaining lifecycle audit: prove every teardown/reinit path unlinks before object removal and clears membership flag in lockstep; identify any path that bypasses helper.
- Detail: [44-round89-bitmap-scanner-domain-and-r13.md](44-round89-bitmap-scanner-domain-and-r13.md).


## Round 89 addendum 7 — flag sequencing and secondary list

- Set-helper callsites: 0x040F30, 0x0410C2, 0x041222, 0x0412B0, 0x041358, 0x04167A. In all except 0x041358, node status bit 0x0010 is stored before insertion. At 0x041358 it is staged in R9, helper runs, then node+8 is stored at 0x041362; this is inside the SR-protected region (0x04130E–0x041366).
- 0x040F30 is a selector replacement: node already has membership bit; it unlinks from old selector, updates +11, and reinserts without clearing membership.
- Removal paths test membership bit before 0x041BD0 and clear it afterward (e.g. 0x041520, 0x0417E8, 0x041874, 0x0418FA/04191C). This supports bit 0x0010 as selector-list membership.
- 0x041C64 (called at 0x04165E) also manipulates node link pair +0/+2 and the same record array, but uses header pointer system-table+88 = 0xFFFFF27C, distinct from selector map +60 = 0xFFFFF19C. Its caller can then insert into selector list via 0x042010 at 0x04167A. Likely a transition between list contexts; exact +88 list role remains open.
- Detail: [44-round89-bitmap-scanner-domain-and-r13.md](44-round89-bitmap-scanner-domain-and-r13.md).


## Round 89 addendum 8 — secondary queue descriptor

- System-table+88 at 0x000407C8 points to 0xFFFFF27C, a descriptor distinct from selector map +60 (0xFFFFF19C). Header +0=head, +2=tail, +4=longword counter, +8=status/accumulator field based on accesses in 0x0415B8–0x0415D2 and 0x041C64.
- 0x041C64 unlinks a record from this +88 queue using the shared node link pair +0/+2. In one branch it transfers node+16 into the next record's +16 before unlinking; another path repairs links without that transfer. Exact +16 meaning remains open.
- 0x04165E calls 0x041C64 after decrementing node+16 to zero. It then clears status mask FDDF and, if 0x8040 remains, sets 0x0010 and inserts into the selector list via 0x042010. Strong evidence of a queue-to-selector-list transition.
- The node link pair is reused across these list contexts, so simultaneous membership is unlikely. +88 header initialization/creator is not found in this chunk.
- Detail: [44-round89-bitmap-scanner-domain-and-r13.md](44-round89-bitmap-scanner-domain-and-r13.md).


## 追加調査結果 — Round 90: +88 queue descriptorとnode+16 quantity

詳細: [44-round90-secondary-queue-and-node16-quantity.md](44-round90-secondary-queue-and-node16-quantity.md)。

- system-table+88（`0x000407C8`）はROM静的データとして `0xFFFFF27C` を指す。common initializer `0x041E94` はcontext `0xFFFFF170`、bitmap、selector map、record arrayを初期化するが、別領域の `0xFFFFF27C` headerは書かない。header初期化ownerは未確定。
- +88 descriptor word+0/+2はhead/tail record index。longword+4はincrement、word+8はR9加算後に `0x7FFF` maskされるaccumulator-like field。高位意味は未確定。
- node+16は `0x0420B8` がheadから各node+16のintervalを累積走査し、挿入位置で既存intervalを分割する処理と、`0x041652`のhead countdown減算から、delta-encoded queueのcountdown/interval quantityと判断するのが妥当。timer tick等の単位は未確定であり、reference countという解釈は支持されない。
- `0x041652` はnode+16を1減算し、zero時に `0x041C64` でqueueからunlinkする。その後、status `0x8040` 条件でselector listへ移す。
- `0x041C64` 内にはnonzero +16をnext nodeへ加算する枝があるが、現在確認した唯一のdirect callsiteは+16==0を確認した後に呼ぶ。枝の別用途は未解決。

**現時点の次の焦点:** `0xFFFFF27C` headerの初期化元、+16 countdown intervalの上流単位・全writer、+88 queueとselector listの全遷移監査。


## Round 91 — delta queue insertion control-flow correction

- node+16 remains a countdown/interval field candidate: it is decremented by one on the +88 queue-head path, tested for zero, and passed through interval comparison/subtraction logic.
- Correction: `0x0420B8` does **not** visibly walk successive record next-links in its examined retry loop. When head+16 < input R7 it subtracts the head value, records head index/pointer in R3/R4, checks node status bit `0x0200`, then retries from the descriptor head. The earlier description of a proven multi-node traversal/split was too strong.
- Safer current label: **countdown/interval queue with delta-queue-like arithmetic**. A canonical multi-node delta queue remains a hypothesis pending bit-0x0200 and retry-path analysis.
- Chunk-local executable +16 writes: `0x040E1C`, `0x0417F4`, `0x041880` (word stores); `0x041656`, `0x0420D6`, `0x042100`, `0x041CB8` (longword updates); initialization/clear at `0x0410AA`, `0x0411FE`, `0x04129C`, `0x041AFA`, `0x041EFA`, `0x041CCA`. PC-relative literal-pool matches are excluded.
- Descriptor +4 increments at `0x0415C0–0x0415C4`; descriptor word+8 accumulates incoming R9 modulo 0x8000 at `0x0415CA–0x0415D2`. Semantic units remain unknown.
- Detail: [44-round91-delta-insertion-control-flow-audit.md](44-round91-delta-insertion-control-flow-audit.md).

- Addendum: the only direct `0x0420B8` caller in this chunk (`0x041904`) sets node word+8 mask `0x0220` immediately before the call. Therefore new-node bit `0x0200` is set; on the `head+16 < R7` branch, the `0x042110–0x042114` test returns without insertion. This reinforces that the known caller does not prove multi-node traversal and may only insert into an empty queue or before/equal to the current head interval. Other callers/alternate states remain unverified.

- Lower-ROM scan: all 16 listing chunks covering `0x000000–0x03FFFF` were fetched and searched for literal forms `FFFFF27C`, `000407C8`, `000420B8`, and `00041C64`; no matches. This excludes only direct literal-text xrefs in that range, not computed/relative/indirect addressing or broad RAM clearing. Descriptor header initialization remains unresolved. Detail: [44-round91-delta-insertion-control-flow-audit.md](44-round91-delta-insertion-control-flow-audit.md).

## Round 92 — secondary queue field audit

- The three node+16 word stores at `0x040E1C`, `0x0417F4`, and `0x041880` share a pointer pattern: R10 is loaded from context+0, and R9 from context+4. Values are incoming R5, R5, and R4. Their enclosing routines also use those parameters in indexed lookups through system-table+84, +68/+72, and +76; do not assume all three values are timer intervals.
- These writes are word-sized, unlike the longword operations used by the +88 countdown queue. Whether the upper half is guaranteed zero on all relevant paths remains unresolved.
- The `0x0418A0` path passes incoming R4 unchanged as R3 to `0x0420B8`, except that R4==0 and R4==-1 take distinct branches. A preceding call to `0x041A44` occurs, but its argument mapping is unclear. The argument's upstream source and unit are not yet established.
- The known caller sets node+8 `0x0220` before `0x0420B8`; thus new-node bit `0x0200` is set for that path. The bit's meaning and other state transitions remain unknown.
- Detail: [44-round90-secondary-queue-and-node16-quantity.md](44-round90-secondary-queue-and-node16-quantity.md) and [44-round91-delta-insertion-control-flow-audit.md](44-round91-delta-insertion-control-flow-audit.md).

## Round 93 — startup and descriptor initialization correction

- `0x00000C1C` calls `0x00040100`; `0x040100` calls `0x040192` at `0x04010C`. `0x040192` clears longwords from `0xF000` through `0xF3FC`, which includes `0xFFFFF27C`.
- More importantly, common initializer `0x041E94` explicitly initializes system-table+88 descriptor `0xFFFFF27C` at `0x041F8A–0x041FA0`: word+0, word+2, longword+4, word+8, and word+10 are cleared. The previous conclusion that the common initializer omitted this descriptor was wrong.
- Pointer map correction: system-table+64 -> `0xFFFFF1B4` (20-byte record array); system-table+72 -> `0xFFFFF240` (separate target). Constructor `0x041AB0` and initializer `0x041E94` use +64 for 20-byte records. Round90's +64 -> `0xFFFFF240` wording is superseded.
- Detail: [44-round93-descriptor-init-and-system-table-pointer-correction.md](44-round93-descriptor-init-and-system-table-pointer-correction.md).

## Round 93 follow-up — +72 target initialization nuance

- System-table+72 points to `0xFFFFF240`, but its paired initialization loop at `0x041F10–0x041F2E` shares the count at system-table+10 with +68. The static +10 count is zero, so this dedicated loop is skipped and does not write `0xFFFFF240`.
- `0xFFFFF240` is nevertheless within the broad RAM clear performed by `0x040192` over `0xF000–0xF3FC`.
- Correction to older table summaries: +68/+72 use count +10; +76 uses count +12. The +80 and +92 pointer slots are static `0xFFFFFFFF` sentinels.
## Round 94 — +72 target access guard

- `0xFFFFF240` (system-table+72) is referenced at `0x040F82`, `0x041198`, and `0x04178C`. Each access uses `(index-1)*4` to address a longword; operations are AND/update, OR/update, and mask-test respectively. The adjacent +68 target `0xFFFFF288` is indexed with `(index-1)*2` as a word table.
- All observed accesses are guarded by `0x0419E4`, which accepts only `1 <= input <= word[R13+10]`. In the current table image, system-table+10 (`0x0004077A`) is zero. Under the established R13=`0x00040770` setup, no positive index can pass; treat these operations as present in code but unreachable in the current descriptor configuration unless a runtime writer changes the count or another R13 base is used.
- The paired initializer loop at `0x041F10–0x041F2E` also uses +10 and is skipped at zero. The broad RAM clear `0x040192` still covers both `0xFFFFF240` and `0xFFFFF288`.
- No direct store to the known system-table+10 field was identified in the available `0x040000–0x07FFFF` listing scan. The sole other `MOV.W R0,@(10,R13)` hit at `0x072A7A` uses a stack-local R13 (`R15+20`), not the system table. Aliased/computed writes are not excluded.

## Round 95 — R13 provenance at guarded +72 access sites

- The guarded access sites `0x040F82`, `0x041198`, and `0x04178C`, plus validator `0x0419E4`, consume the incoming R13 value; the local sequences do not reload `0x00040770` before using the system-table offsets.
- Multiple other routines in the same chunk explicitly load `0x00040770` into R13 (including `0x040AA6`, `0x040B4E`, `0x040BB4`, `0x040C5C`, `0x040CAE`, `0x0414B4`, `0x0415B2`, `0x04161C`, `0x042204`, and `0x042224`). This confirms explicit base setup exists, but does not prove R13 at every guarded caller.
- Thus Round94's `+10=0` reachability conclusion is conditional on R13=`0x00040770` at the validator. No runtime +10 writer was identified in this pass; computed/aliased writes remain possible. The visible stores at `0x040E36` and `0x04123E` target +48, not +10.
- Detail: [44-round95-r13-provenance-at-guarded-accesses.md](44-round95-r13-provenance-at-guarded-accesses.md).


## Round 96 — guarded-table routine entry and R13 handling

- The +72 accesses at `0x040F82`, `0x041198`, and `0x04178C` are inside routines beginning at `0x040F6C`, `0x041174`, and `0x04173C`, respectively.
- Each routine calls `0x0419E4` before the guarded access. The first two pass R4 as the validator input; the third passes R5. The third routine first calls `0x0419C4` as an additional selector validation.
- None of the three routine prologues establishes R13=`0x00040770`; `0x0419E4` likewise reads `word@(10,R13)` directly. The callees rely on incoming R13, so the +10=0 reachability conclusion remains conditional on caller-supplied R13.
- A literal-text search in the `0x040000–0x043FFF` chunk found no direct references to those three routine entry addresses. This does not exclude indirect/computed calls or references elsewhere in the ROM.
- Detail: [44-round96-guarded-table-routine-entry-and-r13.md](44-round96-guarded-table-routine-entry-and-r13.md).


## 5. Round 98 — 0x00402DD8 full-ROM literal xref

- private-data listingの全提供区間 `[0x000000, 0x1F6000)`、126 chunksについて、`00402DD8`／`00002DD8`、`0043E240`／`0003E240`、`0043E282`／`0003E282` の完全な直接literal表記を検索したが、一致行は検出されなかった。
- これはlisting textに対する直接literal検索の結果であり、base+offset、register-indirect、computed／split address、table dispatch、runtime patch、ROM外codeを除外しない。Firmware reader／writer不存在の証明ではない。
- 次の静的解析はRAM base pointerの生成・保持とoffset access候補。動的意味確定にはNote On/Off時系列RAM captureが必要。
- 詳細: [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md)。


### 1.7 Round 98 — E240/E282 writer命令列と0x00402DD8 xref

- `0x00402DD8`／`0x00002DD8`の完全な直接literal表記は、ROM listing全126 chunks（`[0x000000,0x1F6000)`）で未検出。base+offset／computed／indirect accessは未監査。
- 監査訂正: E240/E282についても全範囲で直接literalがないとした前回記述は誤り。Round97で既に取得していた`0x0C0000–0x0FFFFF`ではE240/E282を検索していなかった。
- `0x0D140C`は`0x0043E240`をR13へload。`0x0D1498`／`0x0D14AE`等で`0x000C0C18`をcallし、戻り値R0を`E240 + index`へbyte storeする。
- `0x0D1768`はE240 base、`0x0D1770`はE282 baseをload。`0x0D1870–0x0D1884`等はE240[index]とE282[index]を加算・右shiftし、平均値をE282[index]へstoreする。
- `0x000C0C18`は`0x001294E8`をcallして計算結果をR0で返す。E240への実際のstoreは0x0D側callerで行う。
- 現状はE240/E282 pipelineの静的命令経路を確認した段階。`0x00402DD8`との接続、runtime値の意味・更新条件、Note On/Off時系列は未確定。
- 詳細: [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md)。


### 1.8 Round 99 — E240 index boundとE282 clear

- `0x0D1348`は`0x0043E282`の66 bytesをzero clearし、`0x0043E2C7`もzeroにする。helperは`0x0D132E`と`0x0D1336`からcallされる。各callerの条件は未確認のため、全更新cycleでclearされるとは断定しない。
- `0x0D136A`側writer routineはR4の下位byteをR2へ取り出し、R14を0から開始。loop tail `0x0D167A–0x0D1682`でR14を1増加し、保存したR2と比較する。よってloop boundはcallerがR4で渡す下位byteに依存する。
- 同routineのR1=64はselector `0x0042158F`とのrange checkに使われ、loop terminatorではない。callerがR4へ渡す値をmode別に追うまでは、全64 indexが毎回更新されるとは言えない。
- E240へのstoreには、`0x000C0C18`の戻り値を保存するpath、local buffer byteをcopyするpath、`0x0043E00C` gateに応じてE240[index]をstep updateし127 clampするpathがある。
- E240/E282の製品上の単位、各callerのindex domain、`0x00402DD8`との接続、実演奏時の更新範囲は未確定。
- 詳細: [46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md)。


### 1.9 Round 99 follow-up — caller引数の実例

- `0x0D136A`へのdirect BSRは`0x0C0000–0x0FFFFF` listing subrange内で3箇所確認。call後のdelay slotで`0x0D10D6`と`0x0D1284`はR4=16、`0x0D10F6`はR4=32を設定する。
- `0x0D10B6`の`0x0042158D` dispatchでは値0が0D10D6、値1が0D16A0、値2が0D1F04、値3が0D10F6へ進む。値3の製品上の意味は未確定。既存のmode mapping（0=16、1=32、2=64）を変更する根拠ではない。
- 同subrangeで`0x0D1348`へのdirect BSRは7箇所（0D118E、11E0、11EE、11FC、120E、132E、1336）。caller条件は個別に未解析。
- よって0D136Aの確認済みcallerには16／32 boundがあるが、ROM全体のindirect callerや実行時の全更新範囲は未確定。64-mode entryは既存確認どおり0D1F04。
- 詳細: [46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md)。


### 1.10 Round 100 — 64-mode E240/E282 64-index loop

- `0x0D10B6`の`0x0042158D` mode dispatchでvalue 2は`0x0D1F04`へ進む。
- `0x0D1F88`はE240 base、`0x0D1F90`はE282 baseをloadし、R12=0をindexとして初期化する。
- `0x0D1FF2`／`0x0D2006`は`0x000C0C18`の戻り値をE240[index]へstore。別branchはlocal buffer byteをE240[index]へcopy。
- `0x0D2030–0x0D206C`はE00C[index] gateに応じてE240[index]を+16し、127 clampする。
- `0x0D2076–0x0D2088`はE240[index]とE282[index]の平均値をE282[index]へstoreする。
- loop tailの複数path（`0x0D239A`、`0x0D258E`、`0x0D2766`）はR12をincrementし、`0x0D276A`で64と比較。R12<64なら`0x0D1F94`へ戻る。したがって64-modeでindex 0～63を処理する静的loopは確認済み。
- これは64 indexを処理するloopの存在を示す。各indexでどのstore branchが実行されるか、E00C gateの意味、実機時系列値、`0x00402DD8`との接続は未確定。
- 詳細: [47-round100-64mode-e240-e282-64index-loop.md](47-round100-64mode-e240-e282-64index-loop.md)。


### 1.11 Round 101 — E00C clearとmapped-buffer helper

- `0x0CDD14`は`0x0043E00C`をR4、`0x0008000B`をR5として`0x0012558C`をcallする。
- `0x0012558C`のこのdispatchは`0x125D96`へ進み、R4 destinationの64 bytesと追加2 bytesをzero clearする。既知callerにおけるE00C 66-byte clear pathを確認。
- 同generic dispatcherの別branch `0x1258D0`は`0x001F528C`を64 entries走査し、`0x00428D64 + ordinal × 0x134 + 0x0B`からbyteを読み、R4 destinationへ64 bytesを出力。追加2 bytesも別record tableから出力する。
- ただし既知E00C callerは`0x1258D0`ではなくclear branchを選ぶ。R4=E00Cでmapped-fill branchを選ぶcallerは未確認。E00C nonzero writerは未確定。
- 64-mode meter loopはE00C[index]をreadするが、E00Cのnonzero fillとclearの実行順は未確定。
- 詳細: [48-round101-e00c-clear-and-mapped-buffer-path.md](48-round101-e00c-clear-and-mapped-buffer-path.md)。
