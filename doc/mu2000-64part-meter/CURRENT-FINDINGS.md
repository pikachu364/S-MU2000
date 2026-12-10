# 現在有効な調査結果

最終照合日: 2026-12-10  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`

この文書は、過去の調査履歴を繰り返さず、現時点で有効な結論だけをまとめる。詳細な命令列・証拠・訂正履歴はリンク先を参照する。

## 1. 確認済みの事実

### 1.1 表示モード

RAM `0x0042158D`（短縮表記 `0x42158D`）の値とPLAY表示モードは次の対応。

| 値 | 表示モード |
|---:|---|
| 0 | 16パート |
| 1 | 32パート |
| 2 | 64パート |

このアドレスはPLAY操作で循環する表示モード値として確認済み。`0x0042158F` とは別の状態byteである。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.51、§21.20～§21.21。

### 1.2 GUI上のMIDI入力とパート範囲

S-MU2000 GUI文書上の入力対応は次のとおり。

| MIDI入力 | パート範囲 |
|---|---:|
| A | 1～16 |
| B | 17～32 |
| C | 33～48 |
| D | 49～64 |

これはGUIの入力ルーティング仕様であり、Firmware内部index・音量配列index・LCD表示位置との一致を意味しない。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.51。

### 1.3 S-MU2000 C++ Native／Firmware fallback meterの16パート制限

- Native Note OnがNativeで受理される場合、`m_ndrv.note_on()`からNative event queueへ進み、Firmware fallback meter記録を通らない。
- 25ms更新の呼び出しは`fill_meter(m_meter_lv, 16)`。`fill_meter()`は`s.part >= n`を除外するため、内部index 16～63のNative slotは集計されない。
- S-MU2000 C++側でNative処理からFirmware fallbackへ委譲されたNote Onも、`m_fw_meter[16]`／`m_fw_meter_at[16]`への記録条件が`part < 16`であり、内部index 16～63を記録しない。これはNative slot集計とは別経路であり、元MU2000 ROM Firmwareの64件表示処理とは区別する。
- `m_meter_lv[16]`、`m_meter_smooth[16]`、平滑化ループ、`draw_meter()`は16値を前提とする。`draw_meter()`は8列×左右2値でsmooth index 0～15のみを参照し、16～63を直接描画しない。
- `m_meter_cell[16]`は論理音量値ではなくLCDセル描画状態・所有権の配列。音量配列と同じ意味で64要素へ拡張してはならない。

**判定:** B入力が内部index 16～31へ割り当てられる条件では、S-MU2000 C++ Native集計の16要素上限がB側メーター不動の直接原因。内部index 16～63も同じ条件で集計対象外。ただし元MU2000 ROM Firmwareには64件走査・表示写像が存在する（§21.24.67）。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.66～§21.24.67。

### 1.3.1 B側Native／Firmware経路の再確認（Round 47）

固定commitの再読で、既存1.3の原因判定をコード経路ごとに再確認した。通常割当ではrcv_part()がport*16+channelをRAMの各part +0x04と照合するため、B入力は内部index 16～31。ただし実行時の再割当はRAM設定に従う。Native受理Note Onはm_nq→native_pump()→m_ndrv.note_on()へ進みm_fw_meterを通らず、fill_meter(m_meter_lv,16)がpart 16以上を除外する。Firmware fallbackもpart < 16の条件でm_fw_meterを更新するため同じ範囲が欠落する。draw_meter()はsmooth index 0～15のみ参照し、16～63のbank mappingを持たない。従って集計だけの拡張では完了せず、fallback保持・平滑化・表示写像も変更候補となる。詳細：[10-native-b-side-meter-path.md](10-native-b-side-meter-path.md)。

### 1.4 Firmwareの32／64パート処理

- 32パート表示の `0x000D16A0` は、`0x0042158F` からpart offset 0／32を選び、R14=0～31を走査する。part indexは`R14 + offset`、表示buffer indexは`floor((R14+1)/2)+17`。
- 64パート処理 `0x000D1F04` はindex 0～63を走査し、index0～31をbuffer17～33、index32～63をbuffer0～16へ格納する。
- `0x001D02BC`の40byte位置テーブルと照合済み。buffer0～16はLCD 1行目1～17列、buffer17～33は2行目1～17列。32モードは選択した32件を2行目へ、64モードは32件ずつ上下2行へ配置する。
- index64／65の補助処理は64件のMIDIパート走査とは別ルーチンであり、66パートを意味しない。

LCD物理位置への写像は確認済み。16モードの`0x000D136A`は16回処理し、buffer index0～8（1行目1～9列）と17～25（2行目1～9列）を条件付きで比較・更新する。2つのROM lookup tableは`selector*17+slot`で参照され、base差`0x121=17*17`から各17×17構成が推定されるが、実データdumpは未収録。さらに`0x001291BE`が64件recordの+0x131 byteをlocal bufferへ展開し、part index16～63は`0x000C0BDA`の3-slot候補検索を通らず、local bufferから`0x0043E240`へfallback供給される経路を確認した。RAM snapshotでは`0x0043E098-0x0043E197`が6状態間で不変、`0x0043E282-0x0043E301`は+0x49だけがPART+状態と相関して変化した。mapping table`0x001F528C`、record+0x131の意味、実際のROM lookup table内容、R5 indirect mapの意味、画面上の各値の対応は未解決。GUIのA/B/C/Dラベルと内部indexの完全対応も未解決。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.47、§21.16～§21.19、§21.24.67～§21.24.72。

### 1.5 Firmware側の64件レコード

`0x00428D64`を基点とする64件・stride `0x0134`のrecord配列。`+0xEC`はmapping、`+0xED`はindexで、`0x00130D54-0x00130D88`が各fieldをpopulateする。`+0x12E`はmeter scale input。16-mode pathの`0x001291BE`はmapping table`0x001F528C`を介して各recordの`+0x131` byteを64件local bufferへ展開し、`0x000D151C`から選択partのsource byteとして`0x0043E240`へ渡す。`+0x131`の製品上の意味とmapping tableの実値は未確定。PART+ snapshot 6点では64件すべての`+0x131` byteが0で、非zero sourceの実動作は未検証。AA8のrecord baseはこの配列が最有力だが、入口R4との直接接続は未確定。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.57～§20.58、§21.24.72、[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)。

### 1.5.1 record +0x131 writerとsnapshot gate照合（Round 48）

- `0x0012924A`は64件recordの`+0xD7`をgateとして読み、zeroなら同recordの`+0x131`をzeroにする。nonzeroなら`0x0012C7FC`戻り値、record`+0x12E`、`0x004226BE)、record`+0xF0`が指すobjectを使って計算し、`+0x131`へbyteを書き込む。これは命令列上の依存関係であり、fieldの製品上の意味は未確定。
- `0x001292D4`は64 record全件の`+0x131`をzero clearする。
- 現行PART+ snapshot 6点で64件を全走査した結果、`+0xD7`と`+0x131`は全384観測でzero。保存状態ではnonzero gate branchは観測されない。演奏中も常にzeroとは断定しない。
- `0x001F528C`のraw mapping bytesは現行archiveに含まれず、64 entryの実値／part順は未確定。
- 詳細：[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)。



### 1.5.2 record +0xD7 counter lifecycle（Round 49）

- `0x0012F634`はnode`+0x20`が指すrecordの`+0xD6`／`+0xD7`をincrementし、node`+0x07`／`+0x06`をsetする。`0x0012F61C`はnode`+0x06`を条件にrecord`+0xD7`をdecrementし、node flagをclearする。`0x0012F5FC`はnode`+0x07`とrecord`+0xD6`の対。
- したがって`+0xD7`はnode lifecycleに対応するcounter/reference-count-like fieldと判断できるが、何を数えるかは未確定。`0x0012924A`はこのbyteがnonzeroのときだけ`+0x131`を再計算する。
- 6 PART+ snapshotではnode 128件の`+0x06/+0x07`とrecord 64件の`+0xD7`がすべてzero。演奏中の一時状態は未観測。
- 詳細：[12-record-d7-counter-lifecycle.md](12-record-d7-counter-lifecycle.md)。




### 1.5.3 record counter registration callers（Round 50）

- `0x0012F634`のdirect callsiteを3箇所確認。`0x00132584`（node setup `0x00132538`）、`0x00132E0C`（setup `0x00132DBC`）、`0x00133BA8`（setup `0x00133B68`）。いずれもnode fields設定後にnode pointerをR4で渡してcommon registration routineへtail-jumpする。
- `0x0012F634`はrecord `+0xD6/+0xD7`をincrementしnode `+0x07/+0x06`をsetする。`+0xD6`がzeroの場合のみhelper `0x000539E4`を呼ぶ。de-registration側は`0x0012F5FC`／`0x0012F61C`が対応するnode flagを条件に各counterをdecrementする。
- `+0xD7`がnode registration lifecycleに対応するcounterであることは強く裏付けられたが、`+0xD6`との役割差と、何のactivityを数えるかは未確定。3 callsiteがROM全域の全callerとは断定しない。
- 詳細：[13-record-counter-registration-callers.md](13-record-counter-registration-callers.md)。



### 1.5.4 counter readerとreset path（Round 51）

- `0x0012F0EE`は64 recordをindex63→0へ逆走査し、record`+0xD7/+0xD6`をreadして比較条件に応じ`0x0012EFB8`を呼ぶ。`0x0012EECC`はnonnegative resultを`0x0012EEEA`へ渡し、node cleanup系へ接続する。比較条件の製品上の意味は未確定。
- reset sequence `0x0013207E–0x0013214C`はnode flagsとglobal word`0x0042DBC4`をzero化し、`0x001292D4`で64 recordの`+0x131`をclearする。別initializer`0x00132950`も64 record／128 nodeを初期化しglobal wordをzero化。
- 6 snapshotすべてでglobal`0x0042DBC4`、record`+0xD6/+0xD7)、node`+0x06/+0x07`がzero。
- 詳細：[15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md)。



### 1.5.5 per-record cleanupとcounter explicit clear監査（Round 52）

- `0x00132150`はrecord`+0xF0`のnode listを走査し、node`+0x06`がnonzeroなら`0x0012F5FC`→`0x0012F452`を呼ぶ。このvisible pathは`0x0012F61C`を直接呼ばないため、`+0xD7` decrementは別pathで確認が必要。
- `0x0012F594`はrecord`+0xF0/+0xF4` list headをclearするが、`+0xD6/+0xD7`はclearしない。
- 確認済みinitializer/cleanupの命令列でrecord`+0xD6/+0xD7`へのexplicit zero storeは未発見。global`0x0042DBC4`のzero化とper-record counter初期化は別の未解決項目。6 snapshotではper-record counterは全点zero。
- 詳細：[15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) §6～§7。



### 1.5.6 D7 decrementを含むcommon cleanup caller（Round 53）

- `0x0012ED88`のdirect callerは4箇所確認。`0x0012EF2A`（`0x0012EEEA`）、`0x001325DA`（`0x00132590`）、`0x00133D24`（`0x00133CDE`）、`0x00133DCA`（`0x00133D7C`）。
- `0x0012ED88`は`0x0012F5FC`→`0x0012F61C`を呼び、D6/global countとD7をdecrementしてnode unlinkする。対して`0x00132150`は別cleanup pathであり、visible sequenceにD7 decrement callはない。
- 詳細：[15-counter-readers-and-reset-paths.md](15-counter-readers-and-reset-paths.md) §8。



### 1.5.7 D6/D7の異なるlifecycle phase（Round 54）

- registrationはD6/D7とnode +7/+6を同時setするが、partial cleanup`0x00132150`はD6/global countだけをdecrementしnode +7をclearする。visible sequenceではD7 decrement`0x0012F61C`を呼ばず、node +6/D7は残る。
- full cleanup`0x0012ED88`は両de-registration routineを呼び、両counterを解除してからnode unlinkする。
- D6は先に解除され得るphase count、D7はnode lifetime countという区別が有力。ただし製品上の意味は未確定。meter source`+0x131`のgateはD7。
- 詳細：[16-d6-d7-distinct-lifetimes.md](16-d6-d7-distinct-lifetimes.md)。
 
### 1.5.8 D7>D6によるnode cleanup selection（Round 55）

- `0x0012F0EE`は64 recordを逆走査し、D7>D6の条件で`0x0012EFB8`へrecord indexを渡す。
- `0x0012EFB8`は対象recordの`+0xF0` node listを走査し、node`+0x8F/+0x06/+0x07`等を使ってcleanup候補を選択・markする。内部で`0x0012EF4E`を呼ぶ。
- `0x0012EECC`はnonnegative resultを`0x0012EEEA`へ渡し、node pool traversalから`0x0012F452`→`0x0012ED88`のfull cleanupへ接続する。
- partial cleanupでD6だけが先に解除され、D7/node lifetimeが残る状態を、後段sweepが回収する構造と整合する。D6/D7の異なるlifecycle解釈を補強するが、key-down／voice／release-tail等の製品上の意味は未確定。
- D7>D6 branchの実演奏中trace、node`+0x73/+0x83/+0x84/+0x8F`の意味、D7 zero transitionと`+0x131` clear timingは未解決。
- 詳細：[17-d7-d6-cleanup-selection.md](17-d7-d6-cleanup-selection.md)。


### 1.5.9 mapping table `0x001F528C`のarchive収録監査（Round 56）

- private-dataのsplit listingは元ファイル`0x00000000-0x160000.txt`の`[0x000000, 0x160000)`のみ。`0x001F528C`は対象範囲外で、manifestの720,896行は全件分類済み。
- private-dataの全6 branch treeで確認できた`0x001Fxxxx`個別listingは`0x001F4FB7`まで。`0x001F528C`のraw bytesを含むファイルは見つからない。
- source/private-dataのcode searchとcommit searchでは`1F528C`一致なし。code searchはdefault branch対象なので、全52 source branchesの全blob／履歴を網羅したとは扱わない。
- `tools/dump/build_firmware.py`はローカル`roms/mu2000_flash.bin`（4MB）を前提とするが、今回確認したrepository treeに純正imageはない。256KiB snapshot binaryはaddress mappingが確認できないためtable本体とみなさない。
- **判定:** 今回確認したGitHub archiveには64-entry raw dataが含まれていない。entry値・幅・part対応・A/B/C/D対応・16-mode並び替えは未確定。推測で再構成しない。
- 必要資料は`0x001F528C`を含む純正Firmware raw imageまたは同範囲のdisassembly listing。
- 詳細：[18-mapping-table-1f528c-archive-audit.md](18-mapping-table-1f528c-archive-audit.md)。

### 1.6 40byte表示バッファとLCD転送

40byte表示バッファindexとLCD DDRAMアドレスの対応を確認済み。これは転送位置の対応であり、各セルの表示内容・パート番号・メーター値の意味がすべて確定したことを意味しない。詳細: [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.8、LCD/CGRAM詳細は [02-lcd-cgram-pipeline.md](02-lcd-cgram-pipeline.md)。

## 1.7 関連経路として確認した事項（メーター接続は未確定）

- RAMスナップショット4点（boot-check／play1-check／play2-check／play3-check）を `0x00400000` 基点で照合し、`0x0042158D` が `00／01／02／00` となることを確認。既知の値で基点を照合した。ただし、これは操作中の前後差分ではないため、実行時更新の全経路を示すものではない。
- 候補レコードは `0x0042104E` 基点・stride `0x10`・3件。writer `0x000C0B96` とreader `0x000C0C18` を確認し、reader側の最大値が `0x001294E8` へ渡る。ただし、その値を音量値と断定できない。
- `0x0043FB00`／`0x0043FB28` のdescriptor領域と複数の処理先を確認。取得済みRAMスナップショットでは全ゼロで、イベント中の更新差分・descriptorの生成元・動的dispatch元は未解決。
- Voiceレコードは `0x01054E00` 基点・stride `0x15E`・初期化256件。 `0x0013585C` は条件に応じてVoiceレコードまたはROM既定データから8byteを出力する。64パートメーターへの直接接続は未確認。

詳細根拠: [01-display-and-meter-core.md](01-display-and-meter-core.md) §20.52～§20.58、§21.10～§21.15、[04-voice-records.md](04-voice-records.md) §20.63～§20.68。

## 1.7 プラグインボードの音量情報取得経路

- S-MU2000仮想マルチパートボードは、`vb16_mix()` でdry左右ゲイン適用後のチャンネルピークを `vb_chan::peak` に保持する。`board_parts()` は `board_part.level` に返し、読み出しごとに内部値を0.6倍する。
- この取得経路はマルチパート仮想ボード向け。1パート型の `vb_slot`／`vb1_mix()` には同じピーク保持フィールド・API接続を確認していない。
- GUIのMaster Editor「Level」は `board_part.level`（仮想ボードの音声ピーク）を表示する。一方、Overview「VEL」は `note_ons` と `velocity` から作るノート活動表示であり、音声振幅ではない。
- `board_parts()` は読み出しのたびにピークを0.6倍するため、複数UIが同時取得した場合の減衰速度への影響は未測定。
- **実機PLGについては、Firmware内でPartAssignから本体パート表示配列への接続が確認された。** ただし、表示値の元になるslot record値が実音声サンプルピークか、MIDI／voiceイベント由来の活動量かは未確定。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.4、[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md) §6.1。

## 1.7.1 本体Firmwareの表示値生成経路（訂正後）

- 旧記録の `0x00402DD8 → 0x000D1340 → 0x0043E240` という一本の経路は撤回。`0x000D1340` はレジスタ復元命令であり、`0x0012921E`／`0x0012923E` は64件ループ内のindex increment。
- `0x000D16A0` は `0x0042158F` から0／32のbank offsetを選び、R14=0～31の32回ループでindex 0～31または32～63を処理する。ループ末尾 `0x000D1EBE`～`0x000D1EC8` で32回を確認。
- `0x000D16A0` はPLG PartAssign判定 `0x000C0BDA` を使う。一致する有効slotがある場合、`0x000C0C18` で3 slotの `0x0042104E + slot*16 + 12` wordの最大値を取り、`0x001294E8` でvoice record情報に応じた変換を行い、`0x0043E240 + index` へ書く。
- `0x0043E282 + index` は `0x0043E240 + index` の値との平均化に使われる。`0x000D1348` は `0x0043E282` から66byteを0で埋める初期化helper。
- slot recordの `+12` wordは `0x000C0B96` がcaller入力byte×2で設定し、`0x000C3410` が8ずつ減衰、0未満は0へclampする。唯一確認できた直接caller `0x00132B48` はMIDIイベント処理コード内。`0x00132A34` 側はR6=0を除外し、R5をdescriptorのnote範囲と比較するため、R5=note number／R6=velocityと強く整合する。ただし上位callerの引数契約は未確認。
- 全体逆アセンブル `0x00000000-0x160000.txt` を全文検索した範囲ではliteral `0x00402DD8` は見つからなかった。間接参照・別基点アクセスは否定できない。
- native側の `native_driver::meter_of(part, vel)` 式はnative再現実装の事実であり、実機Firmwareの値生成式として流用しない。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.2～§3.4。

## 1.8 本体・プラグインボード間の信号経路\n\n- PLGとのSCI4 SysEx制御通信と、SWP30スレーブを通る音声ストリームは別経路である。SCI4ログだけでは音声入出力を観測できない。\n- MAMEのMU2000構成定義では、SWP30スレーブMELO 18/19がPLG1～3のコネクター入力0/1へ接続される。PLGコネクター出力0は、PLG1がMELI 10/11、PLG2が12/13、PLG3が14/15へ戻る。\n- S-MU2000の仮想ボードは実機のMELO/MELIコネクターrouteを直接再現せず、音源出力を`set_external_audio()`でSWP30のMEG入力へ加算する。\n- PLG PartAssignから本体パート表示配列 `0x0043E240` へのFirmware経路は確認済み（§1.7.1、05 §3.4）。ただしPLGのMELI音声振幅そのものがその表示値へ反映されるか、最終MEGルーティング、物理信号形式は未確認。A/D INPUTとPLGのMELI入力を同一視しない。\n- 詳細: [06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)。\n\n## 2. 重要な未解決事項

### 2.1 最優先: `0x0042158F` のindex基準

次の記述が食い違っている。

- `src/mu2000.cpp` の `draw_voice_fields()` 周辺コメントは0始まりのパートindexと説明。
- `doc/native-engine.md` §6.190は1始まりのパート番号と説明。
- Native側で配列添字として使うことだけでは、Firmware RAM上の値が途中で変換されるかを判断できない。

現時点では0始まり／1始まりを決めない。writer入力、PART＋／PART－時のRAM差分、LCD表示ラベルを照合して判断する。次の具体的手順は [ACTIVE-TASK.md](ACTIVE-TASK.md) を参照。

### 2.2 表示位置とパート番号の対応

32／64パート走査indexから40byte buffer index0～33への計算、および`0x001D02BC`位置テーブルによるLCD物理位置（1行目／2行目の各1～17列）は確認済み。32モードは選択offset 0／32の32件を2行目へ、64モードは0～31を2行目、32～63を1行目へ配置する。16モードは`0x0042158F`からR12=0／16／32／48を作るbank pathと、record+0x131から64件local bufferを作って`0x0043E240`へ選択16件を供給するfallback pathまで確認した。LCD index0～8／17～25の条件付き更新も確認済み。ただしmapping table`0x001F528C`、ROM lookup table実データ、record+0x131の意味、画面上の完全な対応は未解決。GUIのA/B/C/Dラベルと内部indexの一対一対応も未解決。

### 2.3 音量データの全経路

`0x0043E240` へのPLG PartAssign経由のwriter、`0x0043E282` の初期化・平均化、`0x0043E00C` の条件参照は確認済み。16-mode routine `0x000D136A`では、R12は`0x0042158F<64`なら`floor(value/16)*16`、64以上ならR14。lookup gateは`0x0043E098+(R14+R12)`を参照する。`0x0043E240+index`はgate byteに基づき条件付きで8ずつ増加し127でclamp、その後`0x0043E282+index`との平均を後者へ書き戻す（§21.24.70～§21.24.71）。PART+ snapshot 6点では両配列の先頭16byteが全て0、`0x0043E098`の先頭66byteが全て1。非ゼロ入力時のstep updateはsnapshotで未検証。未解決はslot record `0x000C0B96` の上位callerでR6へ渡す値の意味（note velocityか別event intensityか）、`0x0043E00C` のfield意味・生成元、`0x0043E240` の全writer／reader、`0x0043E098` lookup gateの製品上の意味、`0x00428D64` の各fieldとメーター値の意味、MELI音声振幅がCPU表示値に含まれるか。既存snapshot 4点は全てslot status／PartAssign／slot +12／`0x0043E240`／`0x0043E282` が0で、inactive slot状態のため非ゼロwriter検証には使えない（05 §3.5）。

### 2.4 旧記録との基準コミット表記の不一致

現在の入口文書・節マップはソース解析基準を `4032712f56184d795e8d739036dd6b4915d524ab` としている。一方、統合調査記録の冒頭には `3bf1848226885e80c3a48313fe45966210b61b91` が「調査対象の基準コミット」と記載された履歴が残る。現行の基準方針では3bf1848は過去のPR #21統合コミットとして説明されているが、原本ヘッダーとの整合性を再確認するまで原本の記述を独断で書き換えない。

## 3. 誤解防止の注意

- `0x0042158D` は16／32／64表示モード値、`0x0042158F` は32モードのpart offset選択に使われる別状態byte。製品上の名称・操作上の意味は未確定であり、両者を混同しない。
- 64件レコードがあることだけで、64件すべてがメーター値を保持すると結論付けない。
- 64パート表示のbuffer indexからLCD物理位置への写像は§21.24.67で確認済み。ただしLCD上の表示内容・MIDIパート番号・A/B/C/Dラベルの意味まで確定したわけではない。
- index64／65の補助処理を66 MIDIパートと解釈しない。
- 命令列の計算結果と、その値の製品上の意味を区別する。
- 進捗率の過去の概算（約60%）は2026-12-06時点の主観的評価であり、現在の客観的完了率として再利用しない。


## 2026-12-07 追加訂正 — Firmwareメーター経路のROM再照合

- private-dataの `ram-dumps/0x0D1280-0x200.txt`、`0x0D1360-0x180.txt`、`0x0D14E0-0x200.txt`、`0x0D16F0-0x300.txt`、`0x129000-0x400.txt` を照合した。
- 旧記録にあった「`0x000D1340` が画面処理として `0x00402DD8` から `0x0043E240` へコピーする」という説明は撤回する。`0x000D1340` は `0x000D1280` から始まる関数の `MOV.L @R15+,R12`（レジスタ復元）であり、メーターwriterではない。
- `0x0012921E`／`0x0012923E` も旧記録のような音量値writerではない。`0x001291BE` の64件走査中の `ADD #1,R6` である。`0x001291BE` は `0x001F528C` の64byteを走査し、値が64未満なら `0x00428E95 + value * 0x0134` からbyteを読み、stack上の作業領域へ格納する。
- `0x000D1348` は `0x0043E282` から66byteを0で埋め、`0x0043E2C7` も0にする初期化／クリアhelper。
- `0x000D136A` は `0x0042158F` を読み、64byte作業領域を作った後、`0x0043E240 + index` へ条件付きでbyteを書き込む。`0x0043E00C + index` も参照する。各値の製品上の意味は未確定。
- `0x000D16A0` は `0x0042158F` を読み、値を5bit右シフトして0／1を得た後32倍し、offset 0／32を選ぶ。その後16件を処理する。従って32パート表示では、選択された16件のバンクを処理する形であり、同関数が32件を1回で走査するという旧記述は訂正する。
- `0x000D16A0` の後段には `0x0043E240 + index` と `0x0043E282 + index` を平均して後者へ書き戻す処理がある。`0x0043E282` はこの経路で平滑化作業領域として使われる。
- 全体逆アセンブル `0x00000000-0x160000.txt`（SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`）を全文検索したが、literal `0x00402DD8` は見つからなかった。間接参照等は否定できず、ROM内の直接参照が見つからなかったという限定的な結果。
- **結論:** native側の `native_driver::meter_of(part, vel)` はnative再現実装の事実として保持するが、これを実機Firmwareの値生成式として扱わない。Firmwareの `0x0043E240` の値が実音声ピークなのかvoice／演奏状態由来の表示量なのか、PLGのMELI戻り音声が影響するかは未解決。
- 詳細根拠と命令列は [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.2。


### 追加訂正 — `0x000D16A0` の反復回数

- §3.2初稿ではR12=16をループ回数と誤読したが、`ram-dumps/0x0D1C00-0x300.txt`（SHA `67e9dc6396effeb1f31861faafeb4d6d1ee8bb91`）の末尾で `0x000D1EBE` がR14を1増加、`0x000D1EC2` が32を設定、`0x000D1EC4` が比較、`0x000D1EC8` が32未満の場合に `0x000D1772` へ戻ることを確認した。
- 従って、`0x000D16A0` はR14=0～31の32回ループ。R10の0／32 offsetを加えて0～31または32～63のindexを処理する。R12=16は `0x0043E00C` の値との比較に使われる閾値。
- 05資料§3.3にも訂正を記録した。


## 2026-12-07 追加照合 — PLG event descriptorのwriter到達条件

- `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`（blob SHA `436c6e5362f8f020417e1376afea522169ad33d3`）の `0x00132A14`～`0x00132B5E` を連続範囲で再確認した。
- `0x000C0B96` への到達には、descriptor `+0x2E` の有効判定、note範囲比較、R6非ゼロ、descriptor `+0x132) flag、PartAssign対象part、およびslot status=1が関係する。
- writerに渡される値は元のR6であり、writer内で2倍されslot record +12 wordへ保存される。R5=note number／R6=velocityまたはevent intensityという解釈は強い推定だが、上位callerの引数契約は未確定。
- `0x0043FB00`／`0x0043FB28` は該当処理内の作業descriptorとして参照される。descriptor全体の生成元・`+0x132` flagの意味は未解決。
- 詳細根拠と次の確認項目: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.8。


## 2026-12-07 追加照合 — event handler周辺のdispatch構造

- private-data chunk `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt` の `0x00132A14`～`0x00132BEE` を再確認。
- `0x00132A14` はR4 descriptor pointerに対して `+36` を初期化し、`0x004226BD` をクリアして `0x00132A34` へ進む。該当chunk内ではこの入口の上位callerやR5/R6設定箇所は未特定。
- `0x00132A34` はdescriptor `+0x2E`、`+7`、`+5` の状態を見て処理を分岐し、note範囲とR6非ゼロを確認した後、さらにdescriptor `+0x132` が非ゼロの場合だけ `0x000C0B96` に到達する。
- 近接する `0x00132B68` はCC番号64／66／84／120／123／124／125を個別に振り分ける別dispatch。周辺がMIDI event処理クラスタである裏付けだが、R6=velocityの証明にはならない。
- **判断:** R5=note number／R6=velocityは強い推定のまま。上位callerとdescriptor entryの登録・生成経路が未解決。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.9。


## 2026-12-07 追加照合 — descriptor child-list管理機構

- private-data chunk `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`（blob SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）で、`0x0012F5A0`／`0x0012F5BC` のlist登録・解除処理を確認。
- list header `+0xF0) をhead、`+0xF4) をtail側管理に使い、node `+0x20) にowner、`+0x24) にnext linkを保持する。node poolは `0x00424364` 基点、stride `0x94` で確保される経路がある。
- `0x0012ED20` はnodeを初期化してR10が指すheaderへ登録し、`0x0012ED88` は解除helper後にunlinkする。
- `0x00133BB6` は親descriptorの `+0xF0) からnode listをたどる。これは `0x00132A34` の `+7) 非ゼロ分岐から呼ばれる。
- **留保:** node poolとevent descriptor本体、`+0x132) flag、R5/R6引数契約の関係は未確定。異なるstride／offsetの構造を同一視しない。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.10。


## 2026-12-07 追加照合 — node pool確保と部分初期化の分離

- `0x0012ECE0`～`0x0012ED84` がlist nodeの確保・登録処理。前回記録の `0x0012ED20` は関数入口ではなく、この処理の途中。
- `0x0043EABA` のindexを `0x0012ECAA` で取得し、`0x0012EC80` でindexを読み、`0x00424364 + index * 0x94` をnode pointerとして作る。
- nodeに対して `0x0012F436` を呼び、R10のlist headerへ `0x0012F5A0` で登録する。index上限は0x80でwrapする実装だが、有効node数・同時登録数は未確定。
- `0x0012F436` はnode全体初期化ではない。node+0x7Fのbit 7を落とし、node byte0を使って `0x0012E314` へtail-jumpするhelper。
- node状態の設定／解除は `0x0012F32C`～`0x0012F38C` 等にも分散。従って単一helperからnode全fieldの初期化状態を推定しない。
- **未解決:** `0x0012ECE0` の上位caller、R4/R5/R6引数契約、R10 headerの生成元、R14登録件数の由来、node fieldと `0x00133BB6` の比較fieldの対応。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.11。


## 2026-12-07 追加訂正 — node poolはfree-index ring

§3.11の `0x0012ECAA`／`0x0012EC80` の説明を再照合して訂正。

- `0x0012ECE0`: R4=list header、R5=確保node pointerの出力先、R6=要求node数。R4はR10に保持。
- `0x0012ECAA`: `0x0043EABA` cursorと `0x0043EABC` countの差を計算し、free-index ringの空き数を返す。pool indexを取得する関数ではない。
- `0x0012EC80`: `0x0043E9B8 + cursor*2` からfree pool indexを取り出し、entryを `0xFFFE` にしてcursorを進める。
- `0x0012EC5C`: 解放したpool indexを `0x0043E9B8 + count*2` へ戻し、countを進める。
- node addressは `0x00424364 + pool_index*0x94`。
- `0x0012F32C` はnode+0x7F bit0をsetし `0x0012E230` へ。 `0x0012F436` は同bitをclearし `0x0012E314` へ。
- `0x0012E230` は `0x0043E9A4` と `0x001F4F38` のbitset tableを操作。
- `0x0012E314` は `0x001F4F58` のpointer tableが指すrecordの+0x12 wordへ `0xF000` をOR。
- 詳細と留保: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.12。


## 2026-12-07 追加照合 — node構築と関連recordの再生成

- `0x0012F354` 付近のnode構築経路はnode+0x28へpointerを保存し、node+0x02=0、node+0x01=2を設定後、`0x0012A8E8`／`0x0012DE48` を呼ぶ。
- `0x0012DE48` はR4 keyで `0x001F4F58` pointer tableを引き、対応recordの複数word（+0～+0x10付近）を `0x0043E95C`～`0x0043E98A` 等の状態値・tableから生成する。
- `0x0012E314` が書き換えるrecord+0x12 wordとは別フィールド。
- `0x0012A8E8` はnode pointerを受け、複数のhelperを連鎖呼出しする複合処理。field mapは未調査。
- node pool entryとkey-indexed recordの状態同期が確認できたが、PLG note handler descriptorとの同一性は未確定。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.13。


## 2026-12-07 追加照合 — node構築helper内部のdescriptorデータフロー

- 0x0012A8E8の呼出順を確認。0x0012B0A4、0x0012AA80、0x0012B72C、0x0012AD20、0x0012A964、0x0012ABC8、0x0012ADD0、0x0012AE80、0x0012AC98、0x0012AED0、0x0012C360、0x0012AF96、0x0012AFCEを順次呼ぶ。
- 0x0012A964は参照先構造体のbyte群を読み、0x0043E986、0x0043E987、0x0043E973、0x0043E974、0x0043E97C、0x0043E978等のglobal work areaを更新。
- 0x0012AA80は複数のdescriptor/設定byte、global 0x004226CC、table 0x001E696B等を合成してnode+0x10 wordを生成。
- 0x0012B0A4はnode+0x20先のdescriptor+0xECを識別helperへ渡し、0x00410F61の複数byteと照合。node+0x7Eへ変換結果を保存する。戻り値候補は0x10/0x12/0x14/0x16/0x30/0x40/0。
- 0x0012B72Cはdescriptor+3をindexとして0x001E6A10、0x001E6A90、0x001E6B10を参照し、node+0x68/+0x70と戻り値を設定。
- 強い推定としてnodeは音源/ポート設定を反映した実行時状態record。ただしfieldの意味・単位、node byte0 ID体系、PLG note handler descriptorとの同一性、PartAssignとの対応は未確定。
- 詳細: 05-plugin-board-volume-path.md §3.14。


## 2026-12-07 追加照合 — node構築helperのfield map拡張

- 0x0012A8E8のcall siteを確認し、各helperに渡るnode/source pointerを整理。
- 0x0012AD20はnode+0x4C word、+0x0A byte、+0x6B byteを生成し、global 0x0043E96E/0x0043E961も更新。
- 0x0012ABC8はnode+0x78、+0x76、+0x77、+0x72、+0x75とglobal 0x0043E96Aを更新。+0x76は0～0x80へclamp。
- 0x0012ADD0はsource値からnode+0x6Dを計算し、global 0x0043E988/0x0043E98Aとnode+0x72を条件更新。
- 0x0012AE80はsource R5+0x46をtable 0x001E69F0でword変換してnode+0x0Eへ保存し、有効時はnode+0x72=1。
- 0x0012AC98はtable 0x001E5B58等からnode+0x18を計算し0～0x0FFFへclamp。node+0x1A、+0x54も更新。
- 0x0012AED0はnode+0x7B～+0x7D、+0x52を設定し、global 0x0043E984へ結果を反映。
- nodeはlist linkだけでなく、descriptor/設定値を反映する複数fieldを持つ実行時recordと強く推定。ただし各fieldの意味・単位、PLG note handler descriptorとの同一性、PartAssignとの対応は未確定。
- 詳細: 05-plugin-board-volume-path.md §3.15。


## §3.16 追加確認：node構築後半の設定変換

- `0x0012C360` はnode参照先のbyte `+17～+20`、descriptor側byte `+5～+7`、table `0x001B99B8`／`0x001F2198`を使い、global `0x0043E966～0x0043E969`を更新。
- `0x0012AF96` はdescriptor byte `+2` によって `0x001286B6` へのtail-jump経路と `0x0012C110` 呼出経路を分岐。
- `0x0012AFCE` はdescriptor byte `+2` でpointerを選択し、計算結果を `0x0043E99E` へword store。
- `0x00126FD0`／`0x00127054` はnode設定byte `+71～+74`を4系統の変換関数へ渡し、node+108等とglobal `0x0043E96F`／`0x0043E972`／`0x0043E989`／`0x0043E970`を更新。
- `0x001273FE` はnode設定byte `+72～+76`等とtable `0x001E5554`を用いて複数global値を再計算。
- **結論:** node構築後半は設定byteのtable変換、mode依存補正、clampを行い、node fieldとglobal work areaへ反映する。
- **未確定:** fieldの製品上の意味・単位、PLG note handler descriptorとの同一性、PartAssignとの直接対応。


## §3.17 変換関数の解析結果

- `0x00127288`／`0x001272F4` はdescriptor byte `+26` を基準に変換。
- `0x00127338` はdescriptor byte `+27`、`0x00127384` は `+28` を参照。
- 4関数ともnode側補正byteやtableを使い、値を制限・補正して2倍値をreturnする。
- `0x00127594` は `0x001E5554` のword tableと `0x0014523C` を使う共通変換処理。
- `0x001275C4` はnode+120とnode+117のbyteを更新。
- `0x001275E6` は0～127範囲で補数（127からの残量）をreturn。
- **強い推定:** 4関数は独立した制御パラメータのカーブ／範囲変換。ただし機能名と単位は未確定。


## 2026-12-07 追加照合 — 固定小数点比率計算とrecord反映

- `0x00127594` は `max(R4-R5,0) << 16` を分子、`0x001E5554[ R6 ]` のwordを除数として `0x0014523C` を呼ぶ。結果は `0xFFFF` にclamp。
- `0x0014523C` は `DIV0S`／`DIV1` を反復する32bit unsigned integer division routine。従って `0x00127594` は補間ではなく `min(0xFFFF, (max(R4-R5,0)*65536)/table_word)` の16.16固定小数点比率計算。除数0時は `0x0043DAC4=0x0000044E` として0を返す。
- `0x0012DE82` 付近はglobal `0x0043E96F/0x0043E970` をtable `0x001F4DB8` 経由でrecord+12へ、`0x0043E972/0x0043E988` をtable `0x001F4E38` 経由でrecord+14へ反映する。`0x0043E989/0x0043E98A` もrecord+16へ反映。
- `0x0012E0B0`／`0x0012E53C` 付近はglobal `0x0043E966～0x0043E969` を2byte結合し、pointer tableで選択したrecordの+102/+104等へword storeする。`0x0043E99C/0x0043E99A/0x0043E998` 等もrecord fieldへ転送。
- `0x0012B3B0` 付近は `0x001F4F58` pointer tableの複数recordについて+112/+114/+116/+118/+120/+122付近へword初期値を設定。
- **確認済み:** global work area群は後続のpointer-table record構築・更新処理に読み出される。`0x001275C4` の+117/+120はbyte accessであり、別関数でword accessされる同offsetと安易に同一視しない。
- **訂正:** §3.17の `0x00127594` を「補間処理」とした表現は誤り。固定小数点除算による比率計算へ訂正。
- **未確定:** table係数の実値・意味、record fieldの製品上の名称・単位、node pool entryとpointer-table recordの同一性、PLG note handler descriptor／PartAssignとの対応。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.18。


## 2026-12-07 追加照合 — node poolとpointer table

- データ範囲をmanifestで再確認。`ram-dumps/chunks-0x4000`はREADME上 **Full ROM disassembly** の分割であり、source範囲は `[0x000000,0x160000)`。RAM実行時dumpという呼称は不正確なので訂正。
- `0x0012EC80` はfree-index ring `0x0043E9B8`からindexをpopし、cursor `0x0043EABA`を0x80でwrap。`0x0012ECE0` はindex*0x94 + `0x00424364`でnode pointerを作る。pool indexは0～127、stride 0x94、計算span 0x4A00。
- `0x001F4F58`は4byte pointer tableとして `index*4` で参照される。`0x0012E314`、`0x0012DE48`、`0x0012E53C`等が同tableを使用。`0x0012F436`／`0x0012F32C`はnode先頭byteをkeyにして同tableに接続する。
- `0x0012B3B0`はtable index 16～89の参照先を初期化し、+112/+114/+116/+118/+120/+122 wordを設定。参照先は少なくとも+122までアクセスされる。
- **強い推定:** pointer tableはnode poolのslot indexと同じnamespaceを使い、pool slot本体または1:1対応recordを指す。
- **未確定:** pointer値そのものが `0x00424364 + index*0x94` と一致するか、node byte0の初期設定元、各fieldの機能名。
- `0x001E54A4`／`0x001E54E4`／`0x001E5554`／`0x001F4F58`は現在のsource区間外。table実データを得るにはfull ROM imageまたは別table dumpが必要。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.19。


## 2026-12-07 追加照合 — free-index ring初期化とindex登録配列（§3.20）

- `0x0012EBCA` は `0x00136832` を呼び、global byte `0x0043FB5C` の値でfree-index ring初期化を分岐する。
- zero経路はfree index 0～127を登録し、cursor=0／count=128。nonzero経路は0～125を登録し、126／127を除外してcursor=0／count=126。ring baseは `0x0043E9B8`、entryはword、sentinelは `0xFFFE`。
- `0x0012EC80` はcursorでpopしてentryを `0xFFFE` に置換。`0x0012EC5C` はcount位置へpushし、128境界でwrap。`0x0012ECAA` はcursor/count差から空き数を算出。
- 別領域 `0x004223A0`（byte index array）と `0x0043E950`（登録件数word）は `0x0012C4C4` でindexを追加、`0x0012C4E0` で検索、`0x0012C53E` で列挙し、`0x00424364 + index*0x94` のnode addressへ関連処理を行う。free ringとは別の管理配列。
- **強い推定:** node byte0はpool index/keyとして継続利用されるが、allocate時に設定されるのではなくpool初期化時に設定される可能性が高い。
- **未確定:** `0x0043FB5C` の意味、index 126／127の予約用途、node byte0へのstore箇所、`0x004223A0` の製品上の役割。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.20。


## 2026-12-07 追加照合 — hardware mode・pointer table全件初期化・node寿命registry（§3.21）

- `0x00136832` は `0x0043FB5C` getter。`0x001367FC` は未設定時に `0x00132068` を呼び、state byteを1にして `0x0080069C=0xA100`、`0x0080269C=0xE100` をword store。`0x00136822` はstate byteと両registerをzero化。**確認済み:** `0x0043FB5C` はhardware register設定に連動するstate byte。§3.20のfree ring 128／126切替条件はこのstate。
- `0x00129702`／`0x0012974C` は `0x001F4F58` pointer tableをindex 0～127まで全件走査。各pointer先+0x12 wordへ `0xF0FF`、対応pool node+0x7Fのbit7をclear。**確認済み:** pointer tableは少なくともこの初期化経路で128 entry全件が利用される。entry実値とpool addressの一致は未証明。
- `0x004223A0`／`0x0043E950` はactive/timed node registry。`0x0012C4C4` が追加、`0x0012C4E0` が検索、`0x0012C50E` が末尾entryとのswapで削除。`0x0012C53E` がnodeを走査し、`0x0012C598` はnode+0x0E wordを5減算、負側到達でcleanupして0を返す。
- **強い推定:** node+0x0Eは周期走査で5ずつ減る寿命／残時間counter。ただし時間単位と走査周期は未確定。
- **未確定:** hardware stateの製品上の意味、index126／127をfreeから除外する理由、node byte0の初期store、pointer table実値、registry追加caller、PLG note handler descriptor／PartAssignとの対応。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.21。


## 2026-12-07 追加照合 — active node登録callerとpool-wide init（§3.22）

- 0x0012AE80はsource descriptor byte+0x46を符号付き判定。nonnegativeならtable 0x001E69F0で変換し、node+0x0E wordへ保存、node+0x72=1としてnode byte0をkeyに0x0012C4C4へtail-jump。これが0x004223A0 registryへの追加caller。
- byte+0x46が負側ならnode+0x0E=0として登録しない。
- 0x0012C598はnode+0x0Eを5減算し、負側に到達するとnode+0x72=0、0x0012F32C／0x0012E39C／0x0012E252／0x0011CEE8でcleanup。0x0012C53Eが0 returnのentryを0x0012C50Eで削除。
- **強い推定:** node+0x0Eはdescriptor byte+0x46由来のtable変換値を初期値とするcountdown／寿命値。scanごとに5減るが周期・単位は未確定。
- 0x00132068は0x00424364からstride 0x94で128 nodeを走査し、各slotに0x0012F520を適用。node+0x7F bit7、+0x89、+0x73、+0x16 word、+0x14 word、+1、+0x6E等を初期化し、node byte0はkeyとして0x0012E314へ渡すが、この範囲ではbyte0自体をstoreしない。
- 同routineは0x00428D64のstride 0x134の64 descriptorも初期化し、0x0042DBC4を0にして0x001292D4へtail-jump。free-index ring init 0x0012EBC4もnode pool初期化直後に実行。
- 0x0013AFA8は0x001367FCでhardware stateをsetし、0x0042DBD8=1。0x0013B0C8は条件0x0200で0x00136822によりhardware stateをclearし、0x00132068でpool／descriptor群を再初期化後、0x0042DBD8=0。
- **未確定:** 0x001E69F0 table値の意味、descriptor byte+0x46の機能名、registry scan周期、node byte0の初期store、64 descriptor arrayの役割。
- 詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md) §3.22。

## 1.9 BパートMIDI受信indexと音量経路の追加照合
2026-12-07の追加照合結果（詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24）。

- **確認済み：既定設定のMIDI IN Bは内部index 16～31。** `rcv_part(port,ch)` は `want=port*16+ch` を作り、RAM上の64パートの受信チャンネル設定（`part_base(p)+0x04`）から一致するパートを返す。Bはport=1なので既定値は16～31。受信先が変更されていれば実際の戻り値は異なる。
- **確認済み：受信index割り当てと音量集計は別段階。** MIDIイベント処理は `rcv_part()` の戻り値を後続へ渡す。発音数 `m_fw_notes[64]` はB indexも保持できる。
- **確認済み：Native集計はB indexを除外。** `fill_meter(...,16)` は `s.part >= 16` を除外するため、index 16～31を集計しない。
- **確認済み：Firmware委譲音のメーター記録もB indexを除外。** `m_fw_meter[16]`／`m_fw_meter_at[16]` と `if (part < 16)` により、B indexの音量値・更新時刻は記録されない。
- **確認済み：後段の合成・平滑化・描画も16要素。** 現行構造にはB indexの音量値を表示へ渡す経路がない。
- **対比：Firmware ROMの32パート走査 `0x000D16A0` はoffset 0でindex 0～31を対象とし、B範囲を含む。** Nativeの16要素集計とは処理範囲が異なる。
- **判定：既定設定ではBパートMIDI受信indexの割り当ては正しい。現時点の強い原因候補は、受信後の音量保持・集計・平滑化・描画が16要素に制限されていること。**
- **未確認：** 実機の受信先RAMが全チャンネルで既定値か、Native／Firmware委譲それぞれの実機表示との一致、音量値の製品上の意味。


## 1.10 追加5段階照合 — Bパートのノート処理からLCD描画まで

2026-12-07、ソースの実行順に5段階で再確認した（詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.8）。

1. **受信先決定：** `mu2000.cpp` は `rcv_part(port,ch)` の戻り値をpartとして使う。-1／-2は単一Nativeパート処理に進まずFirmwareへ再送する。
2. **Native演奏：** `can_play()` が真なら、内部part値を `m_nq` のイベントへ渡す。ここでB indexを16未満へ変換する処理は確認されない。
3. **Firmware委譲：** `m_fw_notes[64]` はB indexを保持できるが、メーター値・更新時刻は `part < 16` で除外。
4. **周期処理：** 25ms周期のNative集計、Firmware値合成、平滑化はいずれも16要素。
5. **LCD描画：** `draw_meter()` は8セル×2パートの16パート固定レイアウト。PLAY表示モード `0x42158D` による16／32／64別のindex切替は同関数内に確認できない。画面保護判定は存在するため、描画範囲の単純拡大は危険。

**追加結論：** Bパートindexはノート処理の入口では維持されるが、音量保持・周期集計・描画で16パート固定の制限を受ける。64要素への配列拡張だけでは32／64表示への対応は完了しない。表示モード別のindex選択とLCD描画所有権を別途設計する必要がある。

**今回未実施：** private RAM dumpの新規取得・実測照合。受信先RAM値と実機LCDセルのモード別占有範囲は引き続き未確認。


### 1.11 0x0042158F writerへのdispatch経路（2026-12-07追加照合）

Private ROM全体逆アセンブル（blob SHA 9286e2818a866fe1d2b27b58c2a677453c295d6a）の再照合により、§21.21のwriter候補に対する間接dispatch経路を確認した。

- 0x0012CF9A付近のレコード処理から、0x000CA0D0へJMP @R3する経路がある。R4はレコード+0xDEのbyte、R5はレコード+0xDDと+0xF6基点のbyte参照から作られる。0x000CA0D0はR4／R5を0x0043DE50／0x0043DE51に保存し、R4<=35なら0x0043DE53+R4にも保存する。
- 同じdispatch stubの別経路は、レコード+0xF6のbyteをR4に渡し、0x000D0C40へ間接JMPする。0x000D0C40は0x000CF044の戻り値=1、入口値<=65、および0x0043E23Aの状態条件を満たす場合に限り0x0042158Fへ書く。
- 0x000FA104は比較ループの条件分岐先でR14を0x0043DE52に保存し、0x0043E30C等にも同値を保存する経路を持つ。R14の製品上の意味は未確定。
- 0x000D3D1Cは0x0043DE50／0x0043DE52をreader側で使用し、0x00421561の状態と0x0043DE50<=35の範囲条件を検査する。

**判定:** writer候補への静的な到達経路は一段進んだ。ただし、dispatch元の上位呼び出し元、操作条件、RAM値の製品上の意味は未確定。PART＋／PART－の動的RAM差分がないため、0x0042158Fの0始まり／1始まりは引き続き未判定。実機RAM snapshotや操作トレースは今回取得していない。詳細は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.25。


## 1.12 Nativeメーター配列の64パート化に必要な変更点（2026-12-07）

- **確認済み:** `m_meter_lv[16]`／`m_meter_smooth[16]` はNative集計・平滑化の値配列。Firmware委譲値の `m_fw_meter[16]`／`m_fw_meter_at[16]` も16要素。これに対して `m_fw_notes[64]` と `native_driver::PARTS=64` は既に64件対応。
- **確認済み:** `fill_meter(dst,n)` 自体は引数nに従い0クリア・slot index check・最大値集計を行うため、64要素destinationとn=64を渡せば64件を扱える構造。ただし現行呼び出しは `fill_meter(m_meter_lv,16)`。
- **確認済み:** Firmware値の保存は `part<16`、合成・平滑化は各 `p=0..15`。Native engine切替時の初期化は各配列をrange-forで全要素0にする。
- **確認済み:** `draw_meter()` はsmooth index 0～15を8列×左右2パートに固定配置し、`m_meter_cell[16]` は上下8セルずつの文字cache。音量値配列と同一視しない。
- **判定:** `m_meter_lv` の64要素化は可能だが、少なくともsmooth／Firmware meter値・時刻、集計呼び出しn、Firmware値保存条件、合成・平滑化ループを同時に変更する必要がある。LCDの64パート表示は別のUI設計課題。
- **未確認:** play1～3-check.binのRAM base address・採取条件・対象offset、および実機モード別の表示index対応。
- 詳細根拠：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.37。ソースコード変更は行っていない。


## 1.13 ROM側Firmwareメーター処理の64件反復を終端まで確認（2026-12-07）

private-dataのROM disassemblyを関数入口から終端branchまで再照合した。

- 0x000D1F04の関数はR12=0で開始し、0x000D2766でR12を加算、0x000D276Cで64と比較する。64未満なら0x000D1F94へ戻るため、対象indexは0～63の64件。
- 0x000D1F88が0x0043E240を、0x000D1F90が0x0043E282を基点として使用する。前者はindex付きの値領域、後者は同indexの平均化・平滑化領域として使われる。
- 0x000D1FA0付近で16件境界、0x000D20E6付近および0x000D24EA付近で32件境界を比較し、index変換経路を分ける。
- **訂正:** 「Firmware側の音量値配列も16件」という一般化は誤り。ROM側Firmwareルーチンには64件反復と64件分のindex付き値・平滑化領域がある。16件固定という結論はC++ Native側のm_meter_lv／m_meter_smooth／m_fw_meter等に限定する。
- 0x0043E240の製品上の意味が実音声ピークか演奏状態由来の表示量かは未確定。ROM側の全writer／readerや実機RAM値も未完了。

詳細根拠：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.38。ROM disassembly file hashesは同節に記録。ソースコード変更なし。


## 1.14 0x0043E240／0x0043E282の0x0D ROM参照追加照合（2026-12-07）

- 0x0D0000～0x0D3FFFのROM chunk全体で両アドレスへの直接参照を抽出。0x0D4000～0x0DFFFFの3 chunkでは直接参照なし（この4 chunk内のリテラル参照に限る）。
- 0x0D1348は0x0043E282から66byteを3byte単位で初期化する。64パート値と同一の長さではなく、余分な2byte／別の補助構造の意味は未確定。
- 0x0D140C、0x0D1768、0x0D2920、0x0D2BDA、0x0D3068、0x0D31E4など複数ルーチンが0x0043E240と0x0043E282を参照し、index付きbyte保存や平均化更新を行う。
- 0x0D1F04では0～63の64パート処理を確認済み。一方で別の初期化・補助処理に66byte／66回の範囲があるため、66をそのままパート数と解釈しない。
- **未確定:** 0x0043E240／0x0043E282の製品上の意味、66byteの構造、全ROM領域の全writer／reader、各ルーチンの上位callerと実行条件、snapshot BINのRAM map。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.39。ソースコード変更なし。



## 1.15 ROM側メーター処理の関数境界とcallerを訂正（2026-12-07）

- **確認済み:** 0x0D2920は独立関数で、0x0D12C0／0x0D12D0からPC相対リテラル経由で呼ばれる。
- **確認済み:** 0x0D2BC2、0x0D304E、0x0D31CAも0x0D12xx callerからそれぞれ別に呼ばれる関数入口。
- **訂正:** 0x0D2BDA／0x0D3068／0x0D31E4は独立関数入口ではなく、上記3関数の内部オフセット。前節で別ルーチンのように記載した点を修正する。
- **確認済み:** 0x0D2920は0～63の64件処理を行い、共通補助関数0x0D2A96／0x0D2B12を呼び出す。複数関数が0x0043E240／0x0043E282の値領域を共有する。
- **未確定:** 0x0D12xx callerの上位caller、各呼び分け条件の製品上の意味、値領域の正確な用途、実機RAM値。
- 詳細根拠：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.40。ROM chunk SHAは同節および§21.24.39参照。ソースコード変更なし。



## 1.16 0x0D1080からの上位条件と64パート処理の到達条件（2026-12-07）

- **確認済み:** 0x0D1080の制御ブロックは0x00421561、0x0043DE3C、0x0043DE24の状態byteを参照して分岐する。
- **確認済み:** 一つの経路で0x0D111Aから0x0D113AをBSR呼び出しする。0x0D113A内部では0x004215E6等の比較で処理が分岐する。
- **確認済み:** 0x0042158Dの値1／2の経路で、0x0D16A0または0x0D1F04を経て0x0D2920へ到達する。0x0D2920は64件処理。
- **確認済み:** 0x0D12F2／0x0D130Eの+17／+19 offset値を32と比較し、0x0D2BC2／0x0D304Eの呼び分けに使う。
- **未確定:** 状態byteの正式名称・製品上のモード名、0x0D1080の外部entry、0x0D32FCとメーター表示の直接関係。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.41。ソースコード変更なし。


## 1.17 状態byteの更新経路と64パート前処理・32境界フィールド（2026-12-08）

- **確認済み:** `0x0C50E0`～`0x0C50E2`で`0x0042158E`のbyteを`0x0042158D`へコピーする。`0x0042158E`のwriterは未確認。
- **確認済み:** `0x0C50EC`で`0x00421561`を0にするwriterがある。readerは`0x0C509C`、`0x0C63E6`、`0x0C6450`、`0x0C6524`、`0x0C7E32`、`0x0CDE3E`、`0x0CDE5C`等で確認。writer全体は未確定。
- **確認済み:** `0x004215E6`はword readerとして`0x0C57F0\)、`0x0CDE6E`等に現れ、`0x0200`／`0x0300`との比較がある。今回の範囲ではwriter未確認。
- **確認済み:** `0x0D16A0`は`0x0042158F`を64と比較し、64未満なら5bit右シフト後に16倍したoffsetを作る。`0x0D1766`以降は16単位の処理を行う構成だが、製品上の意味は未確定。
- **確認済み:** `0x0D1F04`はR13=16の局所条件を持つ一方、R12=0から64まで外側反復する。16を関数全体の反復上限と解釈しない。
- **確認済み:** `0x0D12F2`／`0x0D130E`はR12+17／R12+19のbyteを32と比較する。非32経路ではR11／R12双方の同offsetへ値を書き戻し、`0x0D2BC2`／`0x0D304E`および`0x0D31CA`へ進む。
- **未確定:** `0x0042158E`のwriter、`0x004215E6`のwriter、R11／R12のpointer設定元、+17／+19 fieldの正式な意味、`0x0D16A0`の機能名・caller条件、物理LCD配置。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.42。ROM chunk SHAと調査範囲は同節参照。ソースコード変更なし。


## 1.18 0x0042158E／0x004215E6とパート構造pointerの追加照合（2026-12-08）

- **確認済み:** `0x0C50DC`～`0x0C50E2`および`0x0CF600`～`0x0CF606`で、`0x0042158E`から`0x0042158D`へのbyte copyを確認。
- **確認済み:** `0x0CFAFE`で`0x0042158D`を0にし、`0x0CFB02`で`0x0042158E`を0にする初期化系処理を確認。通常時の`0x0042158E` writerは未確認。
- **訂正:** 前節§21.24.42の`0x0C50EC`は`0x00421561`へR14を書き込む命令であり、値0とは断定できない。「0にするwriter」とした記述を撤回。今回確認した`0x0CF5FE`のzero store先は`0x0042158F`である。
- **確認済み:** 0x0C0000～0x0FFFFFの16 chunkでは`0x004215E6`の複数word readerを確認。直接storeは未検出。範囲外・間接writerは未調査。
- **確認済み:** `0x0D125C`／`0x0D125E`でR11／R12へ`0x0043DCE9`／`0x0043DC99`をロードし、+17／+19 fieldを参照・更新する。
- **確認済み:** `0x0D16A0`は`0x0D10DE`と`0x0D12BC`から呼ばれる。`0x0042158D`の値1経路は`0x0D16A0`、値2経路は`0x0D1F04`へ進む。値1／2の機能名は未確定。
- **未確定:** `0x0042158E`の通常writer、`0x004215E6`のwriter、`0x0CFAF2`のcaller、`0x0043DCE9`／`0x0043DC99`のRAM構造名・fieldの意味。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.43。ソースコード変更なし。


## 1.19 0x0042158D／0x0042158E双方向copyとROM全域照合（2026-12-08）

- **確認済み:** `0x0C50DC～0x0C50E2`および`0x0CF600～0x0CF606`に `0x0042158E → 0x0042158D` のcopy経路がある。
- **確認済み:** `0x108328`でR9へ `0x0042158D`をロードし、`0x1083EC`でbyteを読み、`0x1083F4`でR2へ `0x0042158E`をロード、`0x1083F6`でstoreする逆向きcopyを確認。従って2byteは一方向のsource／destinationではなく、双方向同期経路がある。
- **全域参照数:** ROM `0x000000～0x15FFFF`の88 chunkを検索。`0x0042158D`は54箇所、`0x0042158E`は5箇所、`0x004215E6`は9箇所のリテラル参照。
- **確認済み:** `0x004215E6`のwriterは依然未確定。直接storeを確定できず、間接参照による更新は未排除。
- **確認済み:** `0x0CFAF2`の初期化処理で`0x0042158D`と`0x0042158E`をそれぞれ0にする。`0x000000～0x15FFFF`の全chunkで明示的な直接caller／リテラル参照は未検出。関数ポインタや相対dispatch経由は未調査。
- **全域参照数:** `0x0043DCE9`は77箇所、`0x0043DC99`は102箇所のリテラル参照。新たに`0x106538`で`0x0043DC99`基点のbyte readとindex付きbyte readを確認。
- **未確定:** `0x0043DCE9`／`0x0043DC99`の構造体名・field意味・stride、および各参照箇所の用途分類。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.44。ソースコード変更なし。


## 1.20 C++ Nativeメーター配列・添字・周期処理の再監査（2026-12-08）

- **確認済み:** `m_meter_lv[16]`、`m_meter_smooth[16]`、`m_fw_meter[16]`、`m_fw_meter_at[16]` がC++ Native側の16要素制限。 `m_fw_notes[64]` は既に64要素。 `m_meter_cell[16]` はLCD文字cacheであり音量値配列ではない。
- **確認済み:** `native_driver::fill_meter(dst,n)` はn件を0クリアし、全128 slotを走査して `0 <= part < n`、velocity、release-tail条件を確認後、同一partの最大値を集約する。64件destinationとn=64なら64件を処理できる。ただしnとdestination容量はcaller契約。
- **確認済み:** MIDI受信先 `rcv_part()` は0..63または負のエラー値を返し、note処理は負値を先にreturnする。従って現在の `if (part < 16)` の下限check欠如は既存経路では負添字にならないが、64件化時には `0 <= part && part < 64` に明示する。
- **確認済み:** Firmware値の記録時刻は `m_ne_clock`。保持期限は4秒。25ms周期でNative slot値を再集計し、Firmware値が大きく、発音数が非0で、期限内の場合だけ合成する。その後 `smooth=(now+target)/2` 相当で半分ずつ追従・減衰する。期限切れ値は配列から消さず、時刻条件で使用しなくなる。
- **確認済み:** engine切替時にrange-forで各配列全要素を初期化。LCD描画は16セル固定で、画面識別・所有権チェックがあるため64値への単純拡張は不可。
- **ROM照合:** Firmware `0x000D1F04` は0..63の64件を反復し、`0x0043E240`／`0x0043E282`を扱う。別の`0x000D16A0`は32件経路。 `0x000D1348`は66byte初期化で、64件値配列と同じ長さとは断定しない。
- **未解決:** 64件値をLCDの16セルへ表示するページ／バンク設計、ROM値領域の製品上の意味、実機RAM snapshotの動的差分、Firmware全writer／readerの完全分類。
- 詳細根拠：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.45。ソースコード変更なし。

## 1.20 既存RAM snapshotの対象領域をbyte単位で再抽出（2026-12-08）

- private-data branch data/split-rom-dump-0x4000の4 snapshotをRAM base 0x00400000で直接抽出した。0x0042158D=00/01/02/00、0x0042158E／0x0042158Fは全て00、0x0043DE50..53は全てFF 00 00 00。
- 各snapshotの0x0043E00C..+63は全byteが64。0x0043E240..+65および0x0043E282..+65は全byteが00。
- 4ファイルのGit blob SHAと抽出条件・留保は [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.46。
- **留保:** private-data READMEでは4 snapshotの採取条件が未記録。PART＋／PART－操作の直前・直後であることは確認できない。これらの値だけで0x0042158Fの番号体系や各writerの実行条件を確定しない。
- **結論:** 既存snapshotのbyte抽出と照合は完了。動的操作差分は未取得であり、最優先タスクは継続。

## 1.21 selector入力writerの命令列再確認（2026-12-08）

- **確認済み:** `0x0012CF98`はrecord offset `0xDE`からR4、offset `0xDD`とindexを使った`0x00F6 + index + field`参照からR5を生成し、`0x000CA0D0`へtail jumpする。
- **確認済み:** `0x000CA0D0`は`0x0043DE50=R4`、`0x0043DE51=R5`を書き込む。R4<=35のときのみ`0x0043DE53 + R4=R5`を実行する。
- **確認済み:** 初期化候補は`0x0043DE53`起点の3byte刻み領域を0にし、DE50をFF、DE51／DE52を00にする。
- **確認済み:** `0x000FA104`はR14を`0x0043DE52`へ書く。R14の意味・生成元は未確定。
- **未解決:** dispatchの上位caller、record indexの意味、`0x000FA104`の上位caller、PART操作との対応、`0x0042158F`の0始まり／1始まり。
- 詳細根拠：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.47。ソースコード変更なし。


## 1.22 selector生成・clear経路の3段階追跡（2026-12-08）

- **確認済み:** DE51へのstoreは`0x000CA0DE`のBT/S delay slotであり、分岐条件にかかわらず実行。DE53+indexはR4<=35の条件付き。
- **確認済み:** 初期化範囲はDE53..DE76の36byte（12組×3byte）。DE50=FF、DE51=00、DE52=00を設定。
- **確認済み:** `0x000F9EC4`関数内ではR14を0に初期化し、`0x000FA104`がDE52へ0をstoreする。これはこの関数経路のzero-clear。
- **確認済み:** `0x000D3D1C`関数はR14=DE50 pointer、R4=DE52 pointerを設定。DE52が非0なら1減算し、`2158F=F0+16*DE52+DE50`、`2158D=DE50`をstoreする。
- **可能性:** DE52の1減算は1始まり入力を0始まりへ正規化する処理の可能性。ただし製品上のPART番号・LCD番号との同一性は未証明。
- **未解決:** DE52全writer、0FA/0D3D1C両関数の上位caller・実行条件、2158Dの全writer、実機操作時のRAM差分。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.48。ソースコード変更なし。


## 1.23 DE50/DE51 dispatch・別用途の追加確認（2026-12-08）

- **確認済み:** `0x0012CFB2`は`0x000CA0D0`へtail-callする。直前のrecord byte計算からR4/R5が作られ、DE50/DE51/DE53 writerへ渡る。
- **確認済み:** `0x000D3F46..0x000D3F74`はDE51/DE50を読み、DE50 indexで`0x001D2B28`を参照し、`0x0043E2C9`を更新する別経路を含む。
- **限定付き確認:** 今回走査した4 listingではDE52参照として既知のdecrement/clear経路と`0x000CA0A2`のpointer loadを確認。走査範囲外を含む全ROM網羅ではない。
- **未解決:** `0x000D3D1C`／`0x000F9EC4`／`0x000CA0EA`の上位caller、DE52全writer、recordの意味、PART操作との対応。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.49。ソースコード変更なし。


## 2026-12-08 実機PART＋操作表示とsnapshot照合の追加記録

### ユーザー実機での表示観測
以下はユーザーから報告された実機操作結果であり、表示ラベルの観測として記録する。ROM/RAMの内部表現との対応は未検証。

| PART＋回数 | 実機表示 |
|---:|---|
| 起動直後／0回 | Aポート01パート |
| 16回 | Bポート01パート |
| 32回 | Cポート01パート |
| 48回 | Dポート01パート |
| 64回 | A/D1 |
| 65回 | A/D2 |
| 66回 | 元のAパート |

### snapshotの同一性
private-data branch `data/split-rom-dump-0x4000` から次の6ファイルを確認した。

- `ram-dumps/baseline-before-part-00.bin`
- `ram-dumps/after-part-plus-16.bin`
- `ram-dumps/after-part-plus-32.bin`
- `ram-dumps/after-part-plus-48.bin`
- `ram-dumps/after-part-plus-64.bin`
- `ram-dumps/after-part-plus-65.bin`

全ファイルは262,144 bytesで、Git blob SHAはすべて `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a`。このSHA一致により、6ファイルはbyte-for-byte同一と確認した。

**判定:** 今回のsnapshot群はPART＋操作前後のRAM差分を含んでいない。従って、0x0042158D／0x0042158E／0x0042158Fや0x0043DE50以降の変化、およびselectorの0始まり／1始まりは、このデータから判定できない。

### 未解決・次の確認
- 16回後snapshotを、PART＋16回操作→MU2000正常終了→NVRAMコピーの順で再採取し、baselineと異なることを最初に確認する。
- その後に32／48／64／65／66回後を同じ条件で採取する。
- 66回後のファイルはまだ受領していない。
- 同一SHAになった原因は未特定。保存タイミングまたはコピー元の問題などを候補とするが、現時点では推測に留める。


## 1.24 再アップロードsnapshotによるPART selector候補の実測（2026-12-08）

### snapshot再取得の訂正
前節の6ファイル同一という結果は、再アップロード前に取得した旧内容に対するもの。再アップロード後に同じ6パスを再取得したところ、全ファイル262,144 bytesで、blob SHAはそれぞれ異なっていた。したがって、以下の差分解析を最新結果とする。

| 操作 | Git blob SHA | baselineとの差分byte数 |
|---:|---|---:|
| 00 | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` | 0 |
| 16 | `c73b91d17c9164749698651400c56e6627e077e3` | 230 |
| 32 | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` | 184 |
| 48 | `abdf387ccecfdcc7ef0770199a6de3c352dded14` | 204 |
| 64 | `7e1b92704a1e14ca355841ada414acff77ea2dd4` | 475 |
| 65 | `6c003a36709c9570a95633a4099fdeb10aa9ea63` | 535 |

隣接snapshot間の変更byte数は00→16: 230、16→32: 186、32→48: 177、48→64: 386、64→65: 234。

### 重要な実測
RAM baseは`0x00400000`。file offset `0x2158F`は実RAM address `0x0042158F`に対応する。

| PART＋回数 | 実機表示（ユーザー報告） | RAM `0x0042158F` |
|---:|---|---:|
| 0 | Aポート01パート | `00` |
| 16 | Bポート01パート | `10` |
| 32 | Cポート01パート | `20` |
| 48 | Dポート01パート | `30` |
| 64 | A/D1 | `40` |
| 65 | A/D2 | `41` |

この6点では、表示の遷移と`0x0042158F`の値が完全に対応する。よって同byteをPART選択進行状態の有力候補とする。ただし相関に基づく暫定判定であり、内部のbit fieldや値の各桁の意味は未確定。

### 変化しない既知offset
- `0x0042158D=00`、`0x0042158E=00`（全6状態）
- `0x0043DE50..0x0043DE53=FF 00 00 00`（全6状態）
- `0x0043DE5C=00`
- `0x0043E00C`先頭byte=`6E`
- `0x0043E240=00`
- `0x0043E282=00`
- `0x0043E2C9=FF`

したがって、今回の操作で観測されたselector進行は、少なくともこれらの既知DE50/DE52領域の値の変化としては現れていない。

### 解釈上の注意・未解決
- `00,10,20,30,40,41`という並びは16回単位の進行を強く示唆するが、値を単純に「bank番号」と断定しない。
- 既知のROM関数`0x000D3D1C`の式と今回の実測値がどう接続するかは、`0x0042158F`の全read/write参照を調べてから判断する。
- 66回後（元のAポート01表示）のsnapshotは未取得。復帰時の値が重要な検証点。


## 1.25 0x0042158Fへの具体的なstore命令を確認（2026-12-08）

private-data branch `data/split-rom-dump-0x4000` の分割listing `ram-dumps/0x0D3C00-0x500.txt`で、`0x000D3D1C`関数内のselector生成dispatch armを確認。

- `0x000D3D42`: R14 = pointer `0x0043DE50`
- `0x000D3D54`: R4 = pointer `0x0043DE52`
- `0x000D3EC0`～`0x000D3ECE`: DE52 byteを16倍し、DE50 byteと`0xF0`を加算
- `0x000D3ED0`: `0x0042158F`のpointerを取得
- `0x000D3ED4`: delay slotの`MOV.B R1,@R2`で計算結果をstore
- `0x000D3ED8`／`0x000D3EDA`: DE50 byteを`0x0042158D`へstore

従って、このdispatch armに限れば式は `0xF0 + 16 * byte[0x0043DE52] + byte[0x0043DE50]`。既知の式を具体的な命令位置で裏付けた。

**留保:** これは関数内の特定dispatch armの動作確認であり、PART＋／PART－操作時の実行を確認したものではない。6つの操作snapshotではDE50／DE52が不変なので、観測値`00/10/20/30/40/41`の直接の生成経路とはまだ結び付けられない。上位caller・dispatch条件・他writer／readerを引き続き調査する。ソースコード変更なし。


## 1.26 0x0042158Fのreset storeと64／65／66境界reader（2026-12-08）

分割listing `0x0CFC40-0x180.txt`、`0x0C4100-0x600.txt`、`0x0CF600-0x200.txt`から次を確認した。

- **reset writer:** `0x000CFD42`でR14=0を用意し、`0x000CFD44`で`0x0042158F`を指す。続く`0x000CFD48 JSR @R2`のdelay slot `0x000CFD4A MOV.B R14,@R3`で`0x0042158F=0`をstoreする。
- **境界reader:** `0x000C4202`付近で値を65と比較、`0x000C4244`付近で64と比較、`0x000C435A`付近で66と比較する。
- **別byte reader:** `0x000CF600`は`0x0042158E`を読み、R11指示先へコピーする。8Eと8Fは区別して扱う。

このため、8Fはselector生成先であるだけでなく、別処理で境界判定に利用され、初期化経路で0に戻されることも確認できた。64／65／66の比較が画面ラベルやwrap処理のどの条件に対応するか、reset blockのcallerは未確定。

**訂正:** 会話中の先行説明に`0x000CFC3E`と誤記したが、listing上の正しいblock開始は`0x000CFD3E`、reset storeは`0x000CFD4A`。


## 1.27 0x0042158Fは0～65に正規化される（2026-12-08）

private-data branchの`0x0CF500-0x100.txt`、`0x0CF600-0x200.txt`、`0x0CF700-0x200.txt`を連続確認。

- `0x000CF5F4`でR10に`0x0042158F`、R11に`0x0042158D`を保持。
- `0x000CF7F2`でR5=66、R4=`0x00421590`を設定。`0x000CF7FA CMP/GE #66`成立時、`0x000CF7FE`で90を0にする。
- `0x000CF800`で8Fを読み、`0x000CF804 CMP/GE #66`成立時、`0x000CF808`で90を読み、`0x000CF80A`で8Fへコピー。
- 従ってこのnormalization routineでは8Fが66以上なら90へfallbackし、90も66以上なら0に正規化する。routine終了後の8Fは0～65。
- 6 snapshotを再取得して21590も確認。00/16/32/48/64/65の全状態で`0x00421590=00`。8Fは`00/10/20/30/40/41`（hex）＝0/16/32/48/64/65（decimal）。全観測値は有効範囲内でfallbackは発生していない。
- 64／65が範囲内末尾の2値、66が範囲外境界という点は、実機表示観測と整合する。ただしPART＋66回目のwrap実装やUI上の意味は未確認。routineの呼出し契機も未特定。
- 次はこのnormalization routineと`0x000CFD3E` reset blockのcallerを追跡。66回目snapshotで8F／90を検証する。


## 1.28 0x0042158Fの初期値sourceは0x0042159F（2026-12-08）

`0x000CF5D8` routineの命令列から、初期化時に次のcopyが行われる。

- `0x000CF600`～`0x000CF606`: `0x0042158E`を`0x0042158D`へcopy。
- `0x000CF608`: `0x0042159F`のpointerを取得。
- `0x000CF60A`: 9Fのbyteをread。
- `0x000CF60C MOV.B R0,@R10`: R10が保持する`0x0042158F`へstore。

従ってこのroutineの初期段階では`8F = 9F`となる。

6つのPART操作snapshotを再検査すると、9Fは全状態で00のまま。一方8Fは00/10/20/30/40/41（hex）へ変化している。今回の採取状態ではPART操作による8Fの変化は9Fへ反映されていない。

**解釈:** 9Fは初期値／fallback元の候補、8Fはruntime selector stateの候補。ただし9Fの正式な役割・writer・NVRAM保存時の扱いは未確認。PART操作が8Fへ直接storeするwriterも未特定。


## 1.29 0x0C4000–0x0C7FFFで追加確認した0x0042158F参照（2026-12-08）

private-data branchの`ram-dumps/chunks-0x4000/0x0C4000-0x0C7FFF.txt`を調査。

**追加の9F→8F writer**
- `0x000C50E4`: `0x0042159F`のpointerを取得。
- `0x000C50E6`: 9Fをbyte read。
- `0x000C50E8`: `0x0042158F`のpointerを取得。
- `0x000C50EA MOV.B R0,@R2`: 9Fの値を8Fへstore。
- 同じblockの`0x000C50DC`～`0x000C50E2`では8Eを8Dへcopyしている。これは`0x000CF5D8`で確認した初期化処理と同型のfield copy。
- `0x000C50A8`～`0x000C5104`では複数の状態fieldも更新される。routine callerおよび実行条件は未確認。

**追加reader**
- `0x000C6D80`で8F pointerを取得し、`0x000C6D9A`で値をreadしてstack上へ保存。
- `0x000C7A34`で8F pointerを取得し、`0x000C7A38`でbyte read。値を8bit左シフトして定数と加算し、後続処理用のwordを組み立てる。
- したがって8Fは境界比較だけでなく、少なくともこれらの処理でも入力値として参照される。

**現時点の結論と留保**
- 8Fへのstoreとして、`0x000CFD4A`のzero reset、`0x000CF60C`および`0x000C50EA`の9F copyを確認。
- これらは初期化／再同期に見える経路であり、PART＋／PART－操作に伴うruntime更新writerとはまだ確認できていない。
- このchunkからはPART操作の値を計算して8Fへstoreする命令を特定できなかった。別chunkのcaller・dispatch経路を追う。


## 1.30 0x0C8000–0x0D3FFFで確認した追加writer経路（2026-12-08）

private-data branchの3 chunkを確認し、8Fへの追加storeを特定した。

**zeroing／fallback**
- `0x000CFBAE`: R0を8Fへstore。直前の`0x000CFAF6`でR14=0、`0x000CFAFA`でR0=0。さらに8D、8E、9Fなど複数fieldを連続してzeroingするため、selector state群のclear処理と判断できる。
- `0x000CFDC8`: JSR delay slotでR2=0を8Fへstoreする別のreset entry。
- `0x000D0C24`～`0x000D0C32`: 8Fを66と比較し、66の場合は90の値を8Fへcopyする。既知の`0x000CF800`～`0x000CF80A`と同種のfallback処理。

**runtime writer候補**
- `0x000D0C40` routineはR4をR14へ保持する。
- `0x000D0C50`でR14をunsigned byte化し、`0x000D0C52`～`0x000D0C56`で65より大きい値を除外。
- 65以下の分岐では`0x000D0C88`で8F pointerを取得し、`0x000D0C8A MOV.B R14,@R2`で引数値を8Fへstoreする。
- これは9F copyやzero resetとは異なり、引数に応じて8Fを書き換える処理。PART操作のwriterである可能性があるが、caller・引数の由来・呼出し契機を確認するまでは確定しない。

**追加reader**
- `0x000CA240`、`0x000CA592`、`0x000CAE94`、`0x000CB184`などで8Fを参照。
- `0x000D136C`で8F pointerを取得し、`0x000D138E`で値をread。後続処理で64との比較に使う。

**次の焦点:** `0x000D0C40`のcallerと引数生成元を追い、PART＋／PART－操作のdispatchに繋がるか確認する。併せて`0x000D3D1C` selector生成routineのcallerも照合する。


## 1.31 0x000D0C40のcallsite・入力field・snapshot cross-check（2026-12-08）

### Callsite
`0x0012CFBA` loads the `0x000D0C40` pointer and tail-jumps via R3. Its delay-slot instruction `0x0012CFBE MOV.B @(R0,R4),R4` loads the byte at record-base + `0x00F6` into R4. Therefore the writer candidate receives a byte sourced from a record field at offset F6. The record's meaning and base-pointer origin remain unknown.

### Conditional writer behavior
`0x000D0C40` first calls `0x000CF044` and proceeds only if its return value is 1. It also rejects unsigned input values greater than 65.

- When `0x0043E23A` is 0, the branch sets `0x0043E095` to 2 and stores R14 (the input value) to `0x0042158F`.
- When the state byte is 1, it clears `0x0043DFF8` and `0x0043E0ED`, then reaches the same store path.
- When the state byte is 55, it additionally rejects values 64 and 65.
- Other state values reach the store path for inputs through 65.

### Snapshot cross-check
The six saved RAM snapshots were decoded and checked at the above addresses:

| State | `0x0043E23A` | `0x0043E095` | `0x0043DFF8` | `0x0043E0ED` | `0x0042158F` |
|---|---:|---:|---:|---:|---:|
| baseline | 00 | 02 | 00 | 00 | 00 |
| +16 | 00 | 02 | 00 | 00 | 10 |
| +32 | 00 | 02 | 00 | 00 | 20 |
| +48 | 00 | 02 | 00 | 00 | 30 |
| +64 | 00 | 02 | 00 | 00 | 40 |
| +65 | 00 | 02 | 00 | 00 | 41 |

All six states show `0x0043E23A=00` and `0x0043E095=02`, matching the state-0 branch's side effect. The selector values are all within the D0C40 range check (0–65), and the 64/65 values match the observed A/D1 and A/D2 display states.

**Assessment:** This is now a strong static-and-snapshot correlation for `0x000D0C40` being the runtime writer path associated with the observed selector state. It is not yet a proven execution trace: the snapshots are post-operation RAM states, and we have not directly observed execution of `0x0012CFBA` or read the record's F6 source byte during a PART operation. Keep the causal claim as a strong candidate, not an established fact.

No static call link between `0x000D3D1C` and this path has been established; it may be a separate or indirectly dispatched route. Next investigate the `0x0012CF9A` dispatch record's base-pointer source and who writes its F6 field.

## 2026-12-08 追加調査 — PART＋系列の実行時RAM差分とwriter候補

- private-data branch `data/split-rom-dump-0x4000` の7 snapshot（baseline-before-part-00/01、after-part-plus-16/32/48/64/65）をbase64取得し、base `0x00400000`からbyte単位で抽出した。
- `0x0042158F` は baseline両点で `00`、PART＋系列で `10/20/30/40/41`。suffixを10進値として読むと一致する。隣接 `0x0042158D`／`0x0042158E` は全点 `00`。
- DE50..53は `FF 00 00 00`、DE53..76は36 byte全zero、E23Aは0。E240起点66 byteとE282起点66 byteも全zero。E00C起点64 byteは今回7点内で同一だが、旧boot/play 4点とは先頭16 byteが異なる。
- `0x000D0C40..0x000D0C8E` の分岐再確認により、`0x0043E23A==0` も `0x000D0C88` へ合流し、`0x000D0C8A` がR14を `0x0042158F` へ直接storeすることを確認。過去の「状態1または55だけ」という説明を訂正。状態55の場合だけR14>=64でstoreをskipする。他の状態はwriterへ合流する。
- 今回のRAMではE23A=0、8Fが16..65と変化するため、R14直接store経路は観測値に整合する有力候補。ただしCF044戻り値と関数到達を示す実行traceがなく、writer断定はしていない。
- 既知のD3ED4式は、同時点のDE50=FF／DE52=00からは8F=EFを生成し、8DにもFFをstoreするため、今回の最終値8F=10..41／8D=00とは一致しない。後続上書きの可能性を残しつつ、今回の値変化はD0C8Aの方が説明しやすい。
- PART－のsnapshotとLCD実表示記録は存在しない。8Fの数値対応は進んだが、製品上の0始まり／1始まりは未確定。E240／E282の動的値取得には演奏中の連続snapshotが必要。
- 詳細根拠とsnapshot SHAは [01-display-and-meter-core.md §21.24.50](01-display-and-meter-core.md) に記録。ROM／Native sourceの変更なし。

## 2026-12-08 追加調査 — CF044の状態入力をDAC0へ逆参照

- `0x00143B82` の命令列は `0x0043DAC0` のbyteをR0へ読む。`0x000CF044` はこのbyteを0/1/2と比較し、delay slotを含めて `DAC0=0→1`、`1→2`、`2→3`、その他→1 を返す。
- 従って`0x000D0C40`のCF044戻り値==1 gateは `0x0043DAC0` が1または2以外のとき通る。
- 保存済みbaseline 2点／PART＋5点の全7 snapshotで `0x0043DAC0=00`。writer条件と観測状態は強く整合するが、CF044の動的実行を直接記録したものではない。
- `0x0043DAC0`のwriter、値の製品上の意味、dispatch entryの上位callerは未解決。

## 2026-12-08 追加調査 — Firmware meter work/smoothingとE00C lookup

- ROM listing `0x0D1F00-0x300` は `0x0043E240` をbaseとするR12=0..63の64件反復を持ち、`0x000C0C18`結果等をE240+indexに保存する。
- `0x0043E282`はE240と同一indexの値を加算し1bit右shiftして書き戻す平均化先。`0x0D1570..0x0D1588`／`0x0D2076..0x0D2088`で確認。
- `0x000D1348`はE282..E2C3の66byteを3byte/反復で初期化。64件ループと66byte領域を同一視しない。
- E00Cは0D152C／1548／182C／2030／2044等からindex付きbyte lookupされ、work値や境界値比較に使われる。意味・単位・writerは未確定で、出力メーターbufferとは判断しない。
- 既存11 snapshotでE240／E282各66byteはすべてzero。動的に更新されないという結論ではない。E00Cは旧4 snapshotと新7 snapshotで先頭16byteが異なり、採取条件の統一は未確認。

## 2026-12-08 追加調査 — DAC0 shared state、E240 generation、E00C lookup population

### DAC0
- `0x00143B7C` setterはR4を`0x0043DAC0`へbyte store。`0x00143B82` getterはDAC0をR0で返す。ROM 88 chunksの直接参照調査でDAC0 literalは`0x140000-0x143FFF`内に集中し、初期化時のzero storeと0/1/2 state branchを確認。
- `0x000BDD74`は`0x000BC3EC`戻り値でDAC0を更新し、getterで読み直してstate 0/1/2に応じhandlerを分ける。別0B/0C routineもgetterを呼ぶ。従ってDAC0は共有status/state byteと考え、2158F selectorと分離する。
- baseline/PART＋7 snapshotではDAC0=00。CF044戻り値1 gateとの整合はあるが、実機での関数実行traceではない。

### E240
- `0x000C0C18`は3 slotを走査し、slot+2 active flag、`0x0041F788 + slot*0x841 +1`のpart assignmentが入力partに一致する候補の`0x0042104E + slot*16 +12` word最大値を選択。
- `0x001294E8`は`0x001F528C+part`でpart mappingを行い、64未満のmapped indexについて構造体`0x00428D64 + mapped_index*0x134`のoffset0x12E byteと`word[0x004226BE]`の差を0..128へclampし、候補最大値を掛けて8bit右shiftして返す。mapped index>=64なら0。
- `0x0D1FEE/0D2006`等のcallerは現在indexをR4で渡し、戻り値をE240+indexへstore。E240はpart別のscaled meter work valueであり、raw peakそのものとは限らない。

### E00C
- `0x000CDD14`がE00C baseとcommand `0x0008000B`を`0x0012558C`へ渡し、decode結果の`0x001258D0` handlerが64件をpopulate。map=`byte[0x001F528C+index]`が64未満なら`byte[0x00428D6F + map*0x134]`をE00C+indexへcopy、64以上なら0。
- E00C+64/+65へは別の補助2byteをstoreする。`0x00125D96`はE00C起点66byteをclear。
- E00Cはmeter outputではなく、per-index lookup/condition inputとして0D15/17/1F processingから参照される。フィールドの製品上の名称・単位は未確定。

## 2026-12-08 追調 — DAC0の呼び出し条件訂正と構造RAM比較

### BC3EC / DAC0訂正
- `0x000BC3EC`はR4=0x10を0x7Fにし、その他をそのまま返す。`0x000BDD74` callerはその戻り値をDAC0へ渡さず`0x0041C1B5`へstoreする。
- 次の`0x00143B7C` callのdelay slotがR4=0なので、DAC0は明示的に0へclearされる。その直後にgetterで読む。従って以前の§21.24.53説明「BC3EC戻り値がDAC0に設定」は誤り。

### DAC0 writers
- `0x0012CD3C/0x0012CD42`はDAC0=0、`0x0012CD48`はDAC0=1を設定するtail-call wrapper。
- 0x120xxxおよび0x11EFxxのcallersは`0x004226D5`をgateにし、record+0xF6の値にも依存。7 RAM snapshotsではflag=1、DAC0=0。

### RAM structure実測
- 7 snapshots各262,144 bytes。`0x00421F7C` 64×84byte rangeの差分はPART＋5枚で各1byte、全て`0x00422357`。値はbaseline00 0x30、after plus16 0x00、plus32 0xD0、plus48 0xA0、plus64 0x70、plus65 0x40。writer／意味は未確定。
- `0x00428D64` 64×0x134byte rangeはPART＋5枚でbaseline00と完全一致。baseline01のみ59byte差。offsetEDはrecord index、offsetECはmapping value。
- offset0x12Eはscaling formulaが使うnumeric byteだが、実測値の意味は未確定。`word[0x004226BE]`は全7で0、`byte[0x004226C6]`も0、`byte[0x004226D5]`は1。
- E00C+64/+65 source bytesは`0x00421F7C+0x0B`および`+0x54+0x0B`。両方ともsnapshot上0。

## 2026-12-08 追加調査 — PART＋ snapshotのLCD表示buffer照合

- §21.24.50と同じ7 RAM imageから、LCD表示用40byte領域`0x0043DC99..0x0043DCC0`、backup`0x0043DCC1..0x0043DCE8`、alternate`0x0043DCE9..0x0043DD10`を抽出した。各snapshot内で3領域は全40byte一致した。
- `0x0042158F=0x40`のsnapshotでは表示row 1に`A/D1`、`0x41`では`A/D2`が存在し、row 0はいずれも`Off`。64／65とA/D1／A/D2表示の同時点の相関を確認した。
- `0x10/0x20/0x30`ではrow 0が`GrandP #`、row 1後半はそれぞれ`00117B01`／`00133C01`／`00149D01`。コードの意味は未確定で、MIDI part番号とは解釈しない。
- **判定:** 64／65はA/D入力等の追加表示selectorである可能性がある。ただし実機画面写真と操作ログがなく、PART＋操作との因果関係やMIDI part番号との対応は未確定。`0x0042158F`の0始まり／1始まりも引き続き保留。
- **archive metadata:** private-data branch内には上記7 binaryが存在するが、同branchの`ram-dumps/manifest.json`と`README.md`には掲載されていない。private-data archiveは変更していない。
- 詳細なbyte列・snapshotごとの表示内容・留保事項は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.57。

## 2026-12-08 追加調査 — selector dispatch record fieldと84-byte record table

- `0x12CFB8`のJMP delay slotは`byte[record+0xF6]`をR4へ読み込み、`0x000D0C40`へtail-callする。従ってwriter候補`0x000D0C8A`に届く値の直近入力fieldはdispatch recordの`+0xF6`である。
- `0x12CF98`は独立entryではなく、`0x12CF96 RTS`のdelay slotにあるR14復元命令。直後の`0x12CF9A` helperが`byte[record+0xDE]`と`byte[record+0xDD]`を読み、`byte[record+0xF6+byte[record+0xDE]]`をR5として`0x000CA0D0`へ渡す。上位caller、record base、fieldの製品上の意味は未確定。
- ROM listing全88 chunkを走査し、literal `0x00421F7C`参照が5 chunkに存在することを確認。`0x11D93C`の84-byte-stride populate loopはrecord offset`0x3E`へstoreするが、隣のoffset`0x3F`へのstoreはそのloop内で確認されない。`0x11DC34` helperはrecord+`0x4F`へstore。
- PART＋系列で唯一変化した`0x00422357`は`0x00421F7C + 11*0x54 + 0x3F`。現時点でoffset`0x3F`のwriter／readerは未特定。`0x0042158F`との相関だけで用途を命名しない。
- 詳細な命令列・chunk SHA・留保は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.58～§21.24.59。次はdispatch上位caller、record+`0xF6`のproducer、offset`0x3F` writer、`0x000C0C18`の入力word writerを追う。
## 2026-12-09 追補 — `0x00132AA8` caller・record pointer再調査

- `0x00132AA8`はR4=record base、R5/R6=別入力byteとして保持する。record+0x2E、R5∈[record+0x0F,record+0x10]、R6∈[record+0x66,record+0x67]、record+0x132の条件を検査する。
- R6=0はslot writerへ進まず、R4/R5/R6を保持して`0x00132A34`へbranchする。R6 nonzeroでgateを通過した場合に限り、R4=byte[record+0xEC]、R5=元R6として`0x000C0B96`へtail-callする。
- sibling CC handler `0x00132A2A`のcaller `0x0012F8D0`はR4=record pointer、R5=CC番号84、R6=record由来byteとしてindirect JMPする。このhandler familyの共通規約がR4=record、R5=event number、R6=event valueであることを補強する。ただしAA8自体へのcallerではない。
- meter入力の静的経路は元R6 → 3-slot peak-hold word(+0x0C) → `0x000C0C18`の最大値 → `0x001294E8`のmapping／scale → `0x0043E240+index`。R6はnote velocity／event intensityに相当する候補byte。
- record arrayは`0x00428D64 + index*0x134`。ROM `0x00130D54-0x00130D88`が+EC mapping／+ED indexを64件populateし、AA8は+ECを読む。`0x001294E8`も同じarrayの+12Eをscale inputとして参照する。
- pointer owner chainを訂正・追加確認。`0x00424364`は128-slot／stride`0x94`のlinked-list node poolであり、descriptor arrayではない。node+0x20=list header/owner pointer、node+0x24=next link。AA8の特定branchで元R4がC04→ECE0→F5A0へ保持され、F5A0がnode+0x20へlist header/owner pointerとしてstoreする。7 RAM snapshotsのnode 128 slotすべてのowner pointerが`0x00428D64 + index*0x134`に一致した。
- ROM `0x00132950-0x001329B6`は64件の`0x00428D64` recordをstride`0x134`でper-record helper `0x001319EC`へ渡した後、`0x00424364`から128 nodeをstride`0x94`で初期化し、free-index ring `0x0012EBC4`を準備する。2構造は独立したarray/poolとして確認。
- **判定:** AA8入口R4が64-entry part record arrayの要素を指すことは、命令上のowner-pointer経路と7 snapshot実測で強く裏付けられた。一方、A20を選ぶ上位callerとAA8入口で具体的indexを設定するdispatcherは未解決。
- **強い推定:** R5=note number、R6=note velocity。R6=0が別処理へ送られ、非zeroだけがmeter peak-holdへ進む構造と、R5/R6それぞれのrecord内範囲検査に基づく。製品上の意味は実行時trace未取得のため未確定。
- private-data ROM listingの全88 chunkについてAA8/A20/A26/A2Aのliteral参照とstandard big-endian 32-bit word-pairを走査。AA8への外部明示参照として見つかったのは同chunk内の`0x00132A26 BRA 0x00132AA8`のみ。A20の外部static xrefも見つかっていない。RAM上callback／descriptor、relative offset、computed dispatchは未排除。
- 詳細な命令・chunk SHA・検索条件・未解決事項は[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md)。slot→E240の既存詳細は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.54／§21.24.60。
- **次:** A20/AA8を選択する最上位caller／callback登録元と、AA8入口R4の具体的part index生成を追う。R4のrecord familyはowner-pointer chainと7 snapshotsで裏付け済み。R5=note number／R6=note velocityは引き続き強い推定として扱い、実行時traceまたはevent producerを探す。

## 2026-12-08 追補 — 既存11 RAM imageの横断再検証

- 旧boot-check／play1-check／play2-check／play3-checkをPART＋系列7 imageと同じRAM base 0x00400000で再抽出した。0x0042158Dは旧4点で00/01/02/00、0x0042158Eは11 image全て00。旧4点のcapture条件は記録されていない。
- 0x0042158FはPART＋系列で00/10/20/30/40/41、旧4点では全て00。異なるcapture群を一続きの操作時系列にしない。
- 0x0043DE50..53は11 image全てFF 00 00 00。0x0043E240..281／0x0043E282..2C3の各66 byteも11 image全てzero。演奏中に非zero更新がないという結論ではない。
- E00C先頭16 byteはPART＋7 image群では6E 6E 2F 2F 2D 35 34 28 34 33 34 20 37 37 30 30、旧4 image群では全て64。各群内では一定。
- archive metadataの現行状態を再確認。manifestはPART＋のbaseline00＋5 post imageと旧4 imageを含み、baseline-before-part-01.binのみ未掲載。§21.24.57の「7 image全て未掲載」は旧manifestに基づく記述であり、現行状態では訂正する。
- 詳細な実測値・ハッシュ・留保は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.61。新規実機captureは行っておらず、PART－前後差分と演奏中E240／E282の連続測定は未完了。


## 2026-12-08 追補 — selector writerの条件分岐を確定

- ROM listing `0x0D0000-0x0D3FFF`で`0x000D0C40`入口を再確認。DAC0 helper `0x000CF044`の戻り値が1、R14 byte値が65以下、`0x0043E23A` state条件を満たす場合に`0x000D0C8A`がR14を`0x0042158F`へstoreする。
- state=55ではR14<64が追加条件。state=0／1では補助RAM byteを更新してからselector storeへ進む。
- PART＋snapshotのselector値10/20/30/40/41はstore可能範囲内だが、保存imageは実行traceではない。操作時にこのroutineが呼ばれたことやPART－のcallerは未確認。
- mode byte `0x0042158D`への別store routineとselector byte `0x0042158F`へのwriterを区別する。
- 命令列・留保・blob SHAは[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.62。


## 2026-12-08 追補 — dispatch stub引数式の再検証・訂正

- `0x0012CFB8`の命令列はR0=`0xF6`、R3=`0x000D0C40`、`JMP @R3`、delay slot=`MOV.B @(R0,R4),R4`。入口R4は`byte[base_R4+0xF6]`であり、indexを追加する式ではない。
- §21.23.2の旧表記`[R4+0xF6+R4]`を訂正。§21.24.62の誤った節参照も§21.23.2へ訂正した。
- stub群の登録元／選択元、上位caller、base pointer生成元、PART操作との関係は未確定。隣接する64件走査routineとの接続も未証明。
- 詳細・命令列・blob SHAは[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.63。


## 2026-12-08 追補 — dispatch stub群の再分類とrecord field読出し

- `0x0012CF98`は独立stubではなく、`0x0012CF96 RTS`のdelay slotにあるR14復元命令。以前の「CF98 arm」という記述を訂正。
- `0x0012CF9A`は別helper。R4をrecord baseとして、`+0xDE`と`+0xDD`を読み、`byte[base+0xF6+byte[base+0xDE]]`をR5へ読み込んで`0x000CA0D0`へtail-jumpする。
- `0x0012CFB8`は`byte[base+0xF6]`をR4へ読み`0x000D0C40`へtail-jump。`0x0012CFC0`は`byte[base+0xF7]`をR4へ読み`0x000D0BA4`へtail-jump。
- `0x0012CFC8`／`0x0012CFCE`はそれぞれ`0x0012B6F8`／`0x0012B704`へtail-jumpするが、選択元と入力registerの生成元は未確定。
- ROM listing 88 chunkのstub entry address文字列のliteral参照再走査では、別chunkからの一致は未検出。ただしword-pair table、relative-offset table、RAM上の動的pointer構築を否定する結果ではない。
- 詳細な命令列と留保は[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.64。stub登録／選択元、record base/index、PART操作との関係は継続調査。


## Dispatch stub群（2026-12-08 Round 7）

- 確認済み：CF98はRTS delay slot。CF9Aは別helper。CFB8→D0C40（入力`byte[base+0xF6]`）、CFC0→D0BA4（入力`byte[base+0xF7]`）、CFC8→12B6F8→5337E、CFCE→12B704→53208。
- 未解決：stub登録table／descriptor、初期化・登録処理、selector条件、record base／index、上位caller、F6 fieldの製品上の意味。
- ROM listing根拠と次の調査手順：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## Dispatch stub群：descriptor経由の有力選択機構（2026-12-08）

- `0x00121A6C`は`long[base+0xBC]`のdescriptor+4をcallbackとして実行し、R4=baseを渡す。
- `0x001220E8`はdescriptor+0をcallし、`0x00121E48`でdescriptor+4をdescriptor+8 indexに対応する`base+index*4` slotへ登録。descriptor+12 bit7が終了条件、descriptor+9 bit0は16-byte cursor走査の継続条件。
- `0x00121ED0 → 0x00121D74 → 0x00121A6C`はpre-dispatch gateからcallback実行へのchain。
- 7 RAM snapshotsで候補base `0x00422028`の`+0xBC`は`0x001E1E84`。descriptor strideは命令列上0x10。
- ただし`0x00422028`がこれらdispatcherへ渡るR4であること、descriptor+4が対象stubのいずれかであることは未確認。必要なROM extractは`0x001E1E80-0x001E1F80`。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## Dispatch stub群：B8 object経由の候補経路とF6/F7下流（2026-12-08）

- `0x001222FE`は`long[base+0xB8]` objectの`+4`をcallbackとして実行。`0x001223E0`のD7==2 branch、`0x0012233A` return==1、callback non-nullが条件。
- `0x00124F48`は同じB8 objectの`+8` callbackを最大4回実行。
- RAM snapshotの候補base `0x00422028`は+B8=`0x001E485C`、+BC=`0x001E1E84`、D7=2。B8 objectとBC descriptor cursorは別経路。
- CFB8→D0C40→`0x0042158F`（0..65 selector-state入力）、CFC0→D0BA4→`0x0042158D`（0..2 display mode値）。F6はselector-state更新経路へ渡すfield。
- どのdescriptor slotに各stubが格納されるかは未確定。必要ROM extracts：`0x001E1E80-0x001E1F80`、`0x001E4850-0x001E48A0`。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## work base別descriptor pointer（2026-12-08）

- `124D50/124D7A/124DA4`はbase `00422028/00422278/00422150`を共通`124DCE`で初期化し、+F5に32/33/34を設定。
- snapshot 7点でbase `00422028`はB8=`001E485C`／BC=`001E1E84`、base `00422278`はB8=`001E47F8`／BC=`001E1850`、base `00422150`はB8/BC=0。
- work base 32/33ごとに異なるobject／descriptor chainがある。stubの具体的登録先は未確定。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## work base→B8 callback caller chain（2026-12-08）

- type32: `124D50` sets R4=`00422028`→`124DCE` sets D7=2→`1223E0` (D7==2 and `12233A` return==1)→`1222FE` reads `long[base+B8]` and calls object+4 with R4=base.
- type33: `124D7A` sets R4=`00422278` and follows the same chain; B8 object=`001E47F8`.
- type32 B8 object=`001E485C`; its +4/+8 and type33 object's +4/+8 are candidate slots for the four target stubs (2×2 hypothesis, unverified).
- B8/BC pointer initialization source and actual callback pointer values remain unknown.
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## selector table／object index（2026-12-08）

- B4 type descriptor `001E4600` points to object table `001E4618` and three selector tables `001E494C/001E49CC/001E4DCC`.
- `12233A` performs F2→DB→DD multi-level lookup (`0xFF`=no selection, bit7=1=continue, bit7=0=final selector), then `B8=001E4618+index*0x14` and `BC=long[object+0]`.
- Base `00422028` selects object `001E485C`, index 29; base `00422278` selects object `001E47F8`, index 24. Both confirmed by instruction stride and seven RAM snapshots.
- Object layout: +0 BC descriptor pointer, +4 callback, +8 second callback, +10/+11 properties. Actual target stub slots still need ROM data.
- Required extract: `0x001E1800-0x001E4E00`.
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。


## 2026-12-09 Round 20 — `0x00162BC8` entry value remains unavailable

- Round 19で確認したtype32 BC callback列からのindirect dispatchは、`0x0004B946`が`0x00162BBC + R4*4`を参照し、R4=3で`0x00162BC8`へ到達する構造まで。
- 指定private-data branchのfull listing／固定chunkの収録上限は`0x160000`未満（最終chunk `0x15C000-0x15FFFF`）。`0x00162BBC-0x00162C00`は現行archive内に含まれず、entry実値は取得不能。
- **維持する結論:** 間接dispatchの存在は確認済み、`0x00162BC8`の格納値および対象stubへの最終接続は未確認。
- 詳細・archive識別情報・必要な追加入力：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)「追加調査 Round 20」。


## 2026-12-09 Round 21 — dispatch tableのindex範囲と境界を確定

- private-data `ram-dumps/chunks-0x4000/0x048000-0x04BFFF.txt`（blob SHA `9af99a4befa72900cda32a7a36ed938def31aa4e`）で`0x0004B946`を再読。index 0～20を許可し、`0x00162BBC + index*4`からlongwordを読み`JMP @R3`。
- tableは21 entry／84 byte、半開区間`[0x00162BBC, 0x00162C10)`。type32 callback wrapperのR4=3は有効で、参照entryは`0x00162BC8`。
- 隣接routine `0x0004B964`はindex 0～6で`0x00162C10`を別table baseとして使用。算術上の前table終端と一致する。
- `0x00162BC8`の実値および対象stubとの一致は未確認。次の必要dumpは`0x00162BBC-0x00162C0F`の84 byte。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)「追加調査 Round 21」。


## 2026-12-09 Round 22 — dump所在のbranch横断確認

- private-data `data/split-rom-dump-0x4000` manifestの収録範囲は`[0x000000,0x160000)`。対象`0x162BBC-0x162C0F`は範囲外。
- private-data `main`／`docs/ram-dump-index`の旧式extract directoryにも対象84 byteを覆うextractは見つからない。
- `analysis/recomposer95-disasm`には`ram-dumps/`がなく、analysis-outputはRC30GS/RC30PL static-hit filesのみ。
- address表記注意：`0x014000-0x017FFF`は`0x14000-0x17FFF`で、`0x162BBC`とは別帯域。
- **結論:** 現在確認したbranch／dump indexではentry実値を取得できない。未調査フォルダの別形式データや実機上の領域の有無までは判断しない。
- **未解決:** `0x00162BC8`の値、対象stubへの最終接続。
- 詳細：[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) Round 22。


## 2026-12-09 Round 34 — AA8上位xrefの現行dump範囲を検索完了

- Round33の検索範囲に未走査0x018000-0x0FFFFFを追加し、連続listing [0x000000,0x160000) 全域でAA8／A20への明示的address xref・standard absolute pointer pairを確認できなかった。
- low-word候補の一致はすべて実命令であり、pointer table entryではない。
- 既存11 RAM imageでもAA8／A20／callback table addressのpointer byte-patternは未検出。
- したがって静的listing／保存snapshotからA20上位callerを確定するのは困難。次は0x001F5564-0x001F5620 dump／memory map、または0x00130ADC selector 7の実行時traceが必要。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 34。


## 2026-12-09 追加訂正 — `0x00130ADC` callback selectorの実生成式（09 Round 35）

`0x0012CCBC` callerは一度R5=7を設定するが、`0x0012CCD4 AND R0,R5`で `R5=(byte[object+0x0E] >> 4) & 7` に更新する。よってselectorは固定7ではなく0～7。slot 7 address `0x001F55A0`は上位nibbleが `0x7` または `0xF` の場合に選択される。同callerのpart-list indexは `(byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)`、callback引数はR5=`byte[object+0x0F]`、R6=`byte[object+0x10]`。8 slotの実target、table初期化元、A20接続は未確定。詳細: [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §35。


## 2026-12-09 Round 36 — selector callsite gateとobject baseを追加確認

- SH listing displacementは10進数。selector sourceはobject+`0x0E`、callback引数は+`0x0F`／+`0x10`、part-list index high byteは+`0x12`。
- `0x0012CC9E-0x0012CCA6`はobject+`0x0E`が`0xF0`以上ならdispatcher callをskipする。従って既知callsiteでselector 7となる実到達値は`0x70-0x7F`（mask単体の`0xF`上位nibbleはgateで除外）。
- object+`0x12`は4未満に制限され、part-list index式の結果は0～63。
- object baseは`0x00422420`または`0x00422438`。selector source RAM addressは`0x0042242E`または`0x00422446`。
- object fieldのwriter、RAM snapshot値、callback table実値、A20接続は未解決。詳細：[09 §36](09-132aa8-caller-record-pointer.md)。




## 2026-12-09 Round 37 — callback caller objectを11 RAM snapshotで照合

## 2026-12-09 追加RAM snapshot照合 — dispatcher caller object（09 Round 37）

- 11 RAM snapshot（RAM base `0x00400000`）で`0x00422420`／`0x00422438`の+0E／+0F／+0x10／+0x12を照合した。
- `0x00422420+0x0E`は全11点F5で、`<0xF0` gateを通過しない。`0x00422438+0x0E`は10点F5、`baseline-before-part-01.bin`のみBF。
- baseline-before-part-01ではselector=3、part-list index=15、callback引数候補R5=79／R6=00。+0E／+0x12のlocal gateは通過するが、global gate`0x010730D4`がsnapshot範囲外のためdispatch実行は未証明。
- baseline-before-part-01は取得可能だが現行README／manifestに未掲載。正式なPART+ seriesと区別する。
- 詳細と各blob SHA：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) §37。


## 2026-12-09 追加確認 — dispatcher caller object初期化（09 Round 38）

- `0x0012C96C` setup pathはobject `0x00422420`／buffer `0x00422450`とobject `0x00422438`／buffer `0x00422578`を`0x0012CA6A`へ渡す。
- `0x0012CA6A`はobject+0x12をzero初期化し、RTS delay slotでobject+0x14へbuffer pointerをstoreする。object+0x14はbuffer pointerでありselector sourceではない。
- `0x0012CB08`／`0x0012CB14`はそれぞれのobject baseをcommon handlerへ渡す。selector sourceはobject+0x0E。
- 上位caller／登録元、object+0x0E／+0x12のwriter、buffer処理、global gate`0x010730D4`は未解決。詳細：[09 §38](09-132aa8-caller-record-pointer.md)。


## 2026-12-09 追加確認 — global gate `0x010730D4`（09 Round 39）

- setter `0x0013AF72`はR4入力を1へ強制し、D4へstore後、`0x00132068`を呼ぶ。
- getter `0x0013AF98`はD4 byteをR0へ返す。直接callerは`0x000D116C`、`0x0010AEB0`、`0x00111798`。
- clear routine `0x0013ADA4`はRTS delay slotでD4へ0をstoreし、callerは`0x00131786`。
- setter callerは`0x0011330C`／`0x001391BC`。clear routine `0x0013AD94`（caller `0x00131802`）はD4をclearしない。
- `0x0012CCB2`はD4=0で`0x00130ADC` dispatchをskipする。D4の製品上の意味と各callerの到達条件は未解決。
- 詳細：[09 §39](09-132aa8-caller-record-pointer.md)。

## 2026-12-09 Round 40 — receive queue／buffer parserとglobal gate訂正

- 0x0012CB08／0x0012CB14は別々の4KB receive ring buffer reader（0x00042D94／0x00042E5C）から1 byteを受け、object 0x00422420／0x00422438の+0x0Eへ反映する。selectorは受信byte依存。
- object+0x14はbuffer pointer。buffer+0xE8／+0xEFを使う0x001213F8が64-entry part-record array 0x00428D64を更新し、0x00122900 familyは0x001F528C mapping tableを使う。
- 0x001F528C tableとbuffer descriptor 0x001E0D30の実dataは未取得。次はこれらのdumpとcallback registrationの解析。
- **Round39訂正:** 0x0013AF72はR4=0を0のまま、nonzeroを1へ正規化する。0x0011330CのR4=0はD4 clear。0x001391BCはrecord+0xF6がnonzeroならD4=1。
- baseline-before-part-01.binの0x0043FB4Cに0x001FB9B0を確認。0x001F55A0 + 0x641*0x10に一致し、16-byte record table branchを補強する。
- 詳細：[09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) Round 40。

### 1.5.10 mapping table `0x001F528C`の実データとreader（Round 57）

- private-data branchのlisting拡張により、`0x001F528C`を含む`0x1F4000-0x1F5FFF.txt`を確認。source intervalは`[0x160000, 0x1F6000)`で、manifest上307,200行すべて分類済み。
- table先頭64 byteは0x00～0x3Fのpermutationで、重複・欠落なし。各16値bank内で0値を1～9の後へ移す順序（例: bank0は`01..09,00,0A..0F`）。
- 続く64 byteは`40 41`および`7F`×62。mapped valueが64以上ならrejectするreaderのsentinel領域と整合する。
- `0x001291BE`はlogical index 0～63でtableを参照し、mapped record `0x00428D64 + value*0x134`の`+0x131` byteをoutput bufferの同じlogical indexへ格納する。先頭64値は0～63の全recordを一度ずつ訪れる。
- `0x00122900` familyの複数routineもrecord`+0xDB` byteをlookup indexとして同tableを参照し、mapped valueが64以上なら処理をrejectする。
- この順序がpanel part番号／MIDI channel番号のどちらを表すか、GUI A/B/C/Dとの対応、16-modeのselector/slot tableとの接続、record`+0x131`の製品上の意味は未確定。
- 詳細：[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)。Round 56の「raw table未収録」はarchive更新前の状態として扱う。


### 1.5.11 record `+0xDB` mapping-key writer（Round 58）

- `0x0013247E–0x00132482`、`0x00132D3C–0x00132D42`、`0x0013333C–0x00133348`、`0x00133AE4–0x00133AF4`で、source object先頭byteをrecord`+0xDB`へstoreする経路を確認。
- `0x00133130–0x00133148`はrecord`+0xDB`をsource pointer先頭byteと比較する。
- したがって`+0xDB`は複数のrecord population pathでsource object先頭byteから設定される。source byteの意味は未確定で、MIDI channel／panel part／A-D selectorと断定しない。
- 詳細：[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) §6。


### 1.5.12 16-mode selectorと64-entry mapping bank（Round 59）

- 16-mode caller `0x000D1282–0x000D1286`は`0x000D136A`へR4=16を渡す。
- `0x000D136A`は`0x0042158F`が0x00～0x3Fなら`floor(selector/16)*16`をR12へ設定。bank offsetは0／16／32／48。selectorが64以上ならR12=0。
- 同routineは`0x001291BE`で`0x001F528C` permutationを使った64-byte local bufferを生成し、16-loopのfallback pathは`R14+R12`で選択bankのsource byteを読む。
- 従って`0x0042158F`の上位bank選択、64-entry record mapping、16-mode source selectionが命令列上で接続された。
- bank 0～3とGUI A/B/C/Dの直接対応、selector writerとPART操作の関係、後段LCD lookup table`0x001D2860`／`0x001D2981`の内容は未確定。
- 詳細：[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) §7。


### 1.5.13 16-mode LCD lookup table実データ（Round 60）

- `0x001D2860`／`0x001D2981`の2 tableを新しい`0x1D0000-0x1D3FFF.txt`から取得。base差`0x121=17*17`、各289 byteの17×17。
- `0x000D136A`は`selector*17+slot`で参照し、table1をupper-row byte、table2をlower-row byteとして使用。既存LCD source bufferと比較し、不一致時だけ`0x0043DC99`と`0x0043DCE9`の両方を更新する。
- table内容は`0x20`および`0x80–0xCF`。CGRAM上のglyph形状・UI意味は未確定。
- 詳細：[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)。Round 56以前の「table未収録」はarchive更新前の状態。


### 1.5.14 `0x0042158F`の別writer `0x000D3ED4`（Round 61）

- `0x000D3ED4`は`u8(0xF0 + 16*byte[0x0043DE52] + byte[0x0043DE50])`を`0x0042158F`へstoreする。
- 同じpathの`0x000D3EDA`は`byte[0x0043DE50]`を`0x0042158D`へstoreする。
- 既存PART+ snapshotのDE52=00／DE50=FFを式へ代入した出力EFは、snapshot実測の2158F=00/10/20/30/40/41と一致しない。従ってこのwriterは別stateの経路である可能性があり、PART+操作時のwriterとは断定しない。
- `0x000D0C8A`はR14を2158Fへ直接storeする別候補で、PART+ snapshotとは整合するが、実行traceは未取得。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.74。



### 1.5.15 `0x000D0C8A` writerのdispatchとR14入力条件（Round 62）

- `0x000D0C8A`は`0x000D0C40`内のstore。明示的dispatch site `0x0012CFBA`から間接JMPされ、delay slotで`byte[record+0xF6]`をR4へ渡す。
- `0x000D0C48`でR4をR14へ保持。helper `0x000CF044`の戻り値=1、R14<=65が必要。
- 状態byte `0x0043E23A`が55ならR14>=64を拒否。状態0／1／その他では上記条件を満たせばstore経路へ進む。状態0は`0x0043E095=2)、状態1は`0x0043DFF8`／`0x0043E0ED`をclear。
- 上位caller、record pointer生成元、`record+0xF6` writer、PART+／PART-との実行時対応は未解決。snapshot値との整合は候補性を補強するだけで、writerの確定にはならない。
- 詳細：[01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.75。
