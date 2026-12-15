# Round 97 — 64パートメーターの動的値取得計画と現状監査

調査日: 2026-12-15  
対象文書branch: `docs/ai-readable-meter-docs`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`  
製品ソース変更: **なし**  
Firmware／RAMの新規実行時capture: **未取得**

## 1. Round 97の目的

静的解析で確認済みのFirmware meter経路について、演奏中の値変化をRAM snapshotまたはtraceで検証する。特に、64パートの論理indexとmeter source値の対応を確定する。

本Roundはcapture方法と比較条件の定義から開始する。実機または実行中emulatorのRAMをこの調査セッションから直接読み出せていないため、未取得の値を推測で補完しない。

## 2. 現行資料から再確認した事実

### 2.1 表示モードと64パート走査

- RAM `0x0042158D` はPLAY表示modeで、0=16、1=32、2=64。
- RAM `0x0042158F` は別のPART selector state。両者を同じ番号として扱わない。
- 64-mode routine `0x000D1F04` はindex 0～63を走査する。
- 64-modeの40-byte display buffer配置はindex 0～31がbuffer 17～33、index 32～63がbuffer 0～16。
- LCD buffer index 0～16は1行目、17～33は2行目の1～17列に対応する。
- index 64／65を扱う補助処理は64件のMIDI part走査とは別であり、66パートの根拠ではない。

根拠: `CURRENT-FINDINGS.md` §1.1、§1.4、`01-display-and-meter-core.md` §1.2。

### 2.2 Firmware meter値の既知経路

- `0x000C0C18` は3候補slotの値を比較し、対象indexに一致する候補の最大word値を選択する。
- `0x001294E8` はmappingおよびrecord情報を使って値を変換し、`0x0043E240 + index`へ保存する。
- `0x0043E282 + index` はE240側の値と前回値を平均化する。
- `0x0043E00C` はper-index lookup／更新判定用領域であり、meter出力値そのものではない。
- record配列はbase `0x00428D64`、64件、stride `0x0134`。関連fieldとして `+0xD7` gate、`+0xF0` pointer、`+0x12E` scale input、`+0x131` source byteが記録されている。
- `+0x131` は16-mode pathがmappingを介して読むsource field。これをそのまま64-modeの表示値、音声peak、またはC++ Native meter値と同一視しない。
- 既存の6件PART+ snapshotでは64 recordすべての `+0xD7` と `+0x131` がzero。これは静止時点のsnapshotであり、演奏中の値を示さない。

根拠: `CURRENT-FINDINGS.md` §1.3～§1.5、`11-record-meter-writer-and-snapshot.md`、`TECHNICAL-INDEX.md`。

### 2.3 C++側の制限

固定ソースcommit `4032712f56184d795e8d739036dd6b4915d524ab`では、`m_meter_lv`、`m_meter_smooth`、`m_fw_meter`、`m_fw_meter_at`が16要素で、集計呼び出しも`fill_meter(..., 16)`。Firmware fallback側にも`part < 16`条件がある。`m_fw_notes[64]`は64要素だが、発音数配列でありmeter level配列とは別物。`m_meter_cell[16]`はLCD cell cache／ownershipであり、64音量値配列として拡張してはならない。

根拠: `CURRENT-FINDINGS.md` §1.3、`10-native-b-side-meter-path.md`。

### 2.4 既存C++診断ログの利用可能範囲

固定ソースcommitの `src/mu2000.cpp`／`src/mu2000.h` を直接確認した。

- `m_meter_dbg` は生成時に環境変数 `SMU2000_METER_DBG` の有無を一度だけ読む。
- `SMU2000_METER_DBG=1` のとき、meter更新周期（`44100/40` samples、44.1 kHz時25 ms）で `MTR` 行をstderrへ出す。
- 出力には時刻、LCD DDRAMの各行先頭側9 byte、`m_meter_lv[0..15]` と `m_meter_smooth[0..15]` が含まれる。
- これは既存機能であり、製品ソース変更なしでNative側の最初の16 indexを観測できる。ただしindex 16～63はログloop対象外で、`rcv_part()` の戻り値、`m_fw_meter`、Firmware RAM E240/E282も直接出力しない。
- Note On経路では `part = m_ndrv.rcv_part(port, channel)` を取得し、`m_fw_notes[part]` は64件配列だが、`m_fw_meter[part]` と `m_fw_meter_at[part]` の更新は `part < 16` の条件内にある。
- したがって既存ログは低index側のbaselineと25ms平滑化挙動を確認する用途に限定する。64件全体の動的検証にはemulator RAM captureまたは別の承認済み診断手段が必要。

根拠: 固定source commitの `src/mu2000.cpp`（meter更新・MTR出力・Note On処理）、`src/mu2000.h`（`m_meter_dbg`、meter配列宣言）。今回の調査ではファイル内容を読み取っただけで、ソース変更はしていない。

### 2.5 C++側のpart indexとRAM record配置

同じ固定source commitの `src/xg/native_driver.h` と `src/xg/ram.h` を確認した。

- `rcv_part(port, ch)` は `want = port*16 + ch` を作り、logical part `p=0..63` を走査する。各partのassignment byte `ram[part_base(p)+0x04]` がwantと一致するものを探す。
- 一致が1件ならlogical part index `p`、一致なしなら-1、複数なら-2を返す。
- `part_base(p)` は単純な `base + p*0x134` ではない。各16-part bank内でchannel 10のrecordを先頭に置き、その後channel 1～9、11～16の順に並べる。
- `src/xg/ram.h` の定義は `PARTS=0x28d64`（RAM base 0x00400000からのoffset）、`PART_STRIDE=0x134`。logical part `p` に対し、`port=p/16`、`k=p%16`、`slot=(k==9 ? 0 : k<9 ? k+1 : k)`、RAM absolute addressは `0x00400000 + 0x28d64 + (port*16+slot)*0x134`。
- したがってcaptureでは、ROM側64-record配列のrecord ordinal、C++側logical XG part index、RAM上のphysical record ordinal、mapping table `0x001F528C` のmap indexを別columnにする。同じ0～63という数値だけで同一視しない。

### 2.6 Firmware mapping tableとC++ part_baseの一致

Round97で確認したC++の `part_base(p)` と、既存のROM mapping table調査を照合した。

- ROM table `0x001F528C` の先頭64 bytesは0～63のpermutationで、16-byte bankごとに `01,02,03,04,05,06,07,08,09,00,0A,0B,0C,0D,0E,0F` の順。
- C++ `part_base(p)` も各16-part bank内でlogical channel 1～9をphysical slot 1～9、channel 10をslot 0、channel 11～16をslot 10～15へ対応させる。
- したがってROM tableの `map[p]` は、C++ `part_base(p)` が計算するphysical record ordinal `bank*16+slot` と同じ並びになる。例: logical part 0→record ordinal 1、logical part 9→ordinal 0、logical part 16→ordinal 17、logical part 25→ordinal 16。
- この照合はlogical part indexとRAM record ordinalの対応を強く裏付ける。GUI表示名・製品上のport/channel labelの意味や、他のrecord familyにも同じ順序が適用されることまでは主張しない。

根拠: private-data ROM chunk `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1F4000-0x1F5FFF.txt`（blob SHA-1 `88800c884aeded6da1f009313fcc4911a667ab8e`、table base `0x1F528C`）; `19-mapping-table-1f528c-data-and-readers.md`; fixed source commit `src/xg/ram.h`。

### 2.7 既存Native meter値の意味とFirmware sourceの区別

- `native_driver::fill_meter(dst,n)` はNative slotを走査し、partが0以上かつn未満、velocityが正、Note On中またはrelease tail中のslotだけを対象にする。同一partでは `meter_of(part,vel)` の最大値をdstへ入れる。
- `meter_of` はRAM `PART_GAIN`（part record +0x12F）から1を引いた値をgainとし、`(velocity*gain)>>7` を計算して127でclampする。従ってNative側の値はこの式で作るvelocity／part-gain由来のlevelであり、波形サンプルのpeak測定値ではない。
- `part_meter(part,vel)` も同じ `meter_of` を使い、Firmwareへ委譲したNote Onの一時meter値に使う。
- `src/xg/ram.h` の `METER_SRC=0x2DD8` はRAM base 0x00400000からのoffset、すなわちabsolute address `0x00402DD8`。source commentでは16パート分の「現在いちばん大きい音の目盛り」が並び、Firmwareが25msごとに `0x0043E240` へコピーし、`0x0043E282` へ平滑化すると説明される。
- 同じcommentはこのsourceを外部から書かないよう注意している。Native modeではFirmwareの演奏画面処理がこのsourceを消費しないため、Native側ではこの値を直接使わず、Note Onからlevelを生成する方針と記載されている。

**重要な分離:** `0x00402DD8` はsource comment上16件、`0x0043E240/E282` はFirmware側のwork／display pipeline、`0x00428D64` の64件record +0x131は16-mode pathのsource field、C++ `m_meter_lv[16]` はNative側配列である。これらは関連経路に現れるが、同じ配列・同じindex順・同じ値と確定していない。

根拠: 固定source commitの `src/xg/ram.h`、`src/xg/native_driver.h`、`src/mu2000.cpp`。本調査ではソースを読み取っただけで変更していない。

## 3. 以前の進捗率表記の訂正

前回回答に記載した「Firmware静的解析75%」「動的検証35%」「C++対応25%」「全体60%」は、定義済みの完了項目・分母・検証基準に基づく数値ではなかった。したがって**正式な進捗値として撤回する**。今後は割合を記載する場合、対象範囲、完了条件、確認済み項目／未完了項目を明示して算出する。Round番号も完成率とはみなさない。

## 4. capture対象と記録項目

### 4.1 必須capture対象

| 対象 | 取得範囲・項目 | 目的 |
|---|---|---|
| PLAY mode | `0x0042158D` | 16／32／64 modeの区別 |
| PART selector | `0x0042158F` | modeとは別のselector状態を追跡 |
| Firmware source候補 | `0x00402DD8`（16-byteとsource commentに記載） | 16件source値の変化を確認。外部writeは禁止。 |
| meter work/display候補 | `0x0043E240`および`0x0043E282` | ROM側writer／readerに従い範囲を確定してからcapture。64-modeの0～63を含むか実行時に確認 |
| 64-record source候補 | `0x00428D64`基点、64件、stride `0x0134` | ROM側record ordinalで取得。C++ logical part indexとの対応は別途mapping |
| Native meter | `m_meter_lv[16]`／`m_meter_smooth[16]` | `SMU2000_METER_DBG=1`で0～15のみ観測 |
| smoothing/history候補 | `0x0043E282`からindex 0～63 | E240値との時間変化・平均化を比較 |
| update gate | `0x0043E00C`周辺の実際に参照される範囲 | index別更新条件を追跡。範囲はlistingで確定後に取得 |
| 64件record | `0x00428D64 + i*0x134`、i=0..63（ROM側record ordinal） | 各recordの `+0xD7`、`+0xF0`、`+0x12E`、`+0x131` と必要なmapping fieldを照合。C++ logical partのRAM配置は `part_base(p)` のchannel 10先頭並びを別表にする |
| slot候補 | `0x0042104E`基点の3件、stride `0x10` | `+0x0C` word値とpart assignment／active状態の相関 |
| LCD source buffer | `0x0043DC99`以降の40-byte領域と関連backup／alternate領域 | meter source値が実際の表示bufferへ反映される位置を確認 |

注意: E240／E282周辺は66-byte初期化・補助index処理の記録がある。captureは0～65相当の周辺byteも保存してよいが、partとして解析するindexは0～63に限定し、64／65は補助処理として分離する。配列境界・実際のwriter範囲はRAM/ROM listingで再確認してから扱う。

### 4.2 テスト条件

可能なら同じ初期状態から次の条件を個別に取得する。

1. 無音・Note Off後のbaseline。
2. 16-modeでindex 0、15、16、31、32、47、48、63を個別に発音。
3. 32-modeで同じindex群を個別に発音。
4. 64-modeで同じindex群を個別に発音。
5. sustained Note On中、Note Off直後、idle復帰後。
6. A/B/C/D入力ごとのreceive-channel assignmentと、実際に割り当てられた内部part index。

各条件で「発音前」「発音中」「Note Off直後」「減衰後」の複数時点を取得する。可能なら少なくとも25 ms更新周期より細かい間隔で時系列を保存し、取得周期とtimestampを必ず記録する。単一snapshotだけで時間変化を推定しない。

### 4.3 既存ログで先にできる低index確認

実行環境で利用可能なら、起動前に `SMU2000_METER_DBG=1` を設定してstderrを保存する。16-mode／32-mode／64-modeでpart index 0～15を個別に発音し、MTR時刻・生値・平滑化値・DDRAM bytesの変化を比較する。これはC++ Native側の既存16件経路を確認する試験であり、FirmwareのE240/E282 RAM値やindex 16～63を検証したことにはならない。

## 5. 比較・判定方法

1. まず実際のRAM base、snapshot size、capture timestamp、ROM／source baselineを記録する。
2. 各indexについてE240、E282、record +D7、+12E、+131、slot +0Cを同じtimestampで表にする。
3. Note Onで変化する値、Note Off後に減衰する値、全件clearされる値を分ける。
4. 16／32／64 modeを切り替えても同じindexのsource値が維持されるかを確認する。表示modeによる選択・buffer配置と、音量値生成自体を区別する。
5. 64-mode routineのbuffer index変換と40-byte LCD bufferを照合し、source index→buffer index→LCD row/columnを対応付ける。
6. C++側では同じMIDIイベントの内部part index、Native受理／Firmware fallbackの分岐、集計結果をtraceし、Firmware RAM値と直接比較する。

## 6. 既存6 snapshotの再抽出（2026-12-15）

private-data branch `pikachu364/S-MU2000-private-data:data/split-rom-dump-0x4000` の `ram-dumps/README.md`、manifest、6件のPART+ snapshotを確認し、binaryをbase64取得してRAM base `0x00400000` として直接再抽出した。各snapshotは262,144 bytes。以下は実データからの結果であり、ROM listingからの推定ではない。

| Snapshot | blob SHA-1 | `0x0042158F` |
|---|---|---:|
| baseline-before-part-00 | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` | `00` |
| after-part-plus-16 | `c73b91d17c9164749698651400c56e6627e077e3` | `10` |
| after-part-plus-32 | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` | `20` |
| after-part-plus-48 | `abdf387ccecfdcc7ef0770199a6de3c352dded14` | `30` |
| after-part-plus-64 | `7e1b92704a1e14ca355841ada414acff77ea2dd4` | `40` |
| after-part-plus-65 | `6c003a36709c9570a95633a4099fdeb10aa9ea63` | `41` |

抽出結果:

- `0x0042158D` は6件すべて `00`。このPART+系列では16-mode状態。
- `0x00402DD8` の16 bytesは6件すべて同一で、`00 12 24 82 00 42 20 28 00 12 4E 36 00 14 52 3C`。12 bytesがnonzero。PART+操作回数に伴う変化はない。
- `0x0043E240` の66 bytesと `0x0043E282` の66 bytesは、6件すべて全zeroかつsnapshot間で差分なし。
- `0x0043E00C` の64 bytesは6件すべて同一で64 bytesすべてnonzero。先頭16 bytesは `6E 6E 2F 2F 2D 35 34 28 34 33 34 20 37 37 30 30`。意味は未確定のまま保持する。
- 64件record block `0x00428D64`～`0x00433A63`（64×0x134 = 19,712 bytes）は6件すべてbyte単位で同一。従ってこのPART+系列ではrecord block自体に差分がない。+0xD7／+0x131が全64件zeroという既存調査結果とも整合する。

**判定:** これら6 snapshotで観測できる主な変化は `0x0042158F` のselector値である。PART+の選択状態変化は確認できるが、演奏中のmeter値生成・Note On/Off・減衰挙動を検証するデータではない。`0x00402DD8`の値がnonzeroであることだけから、演奏中のmeter値や各partとの対応を確定しない。

**重要な補足:** private-dataのdefault branch `main` のroot READMEはRCP保管先と説明するが、解析資料はbranch `data/split-rom-dump-0x4000` にある。`ram-dumps/README.md` とmanifestにはROM listing、6件のPART+ snapshot、各address chunkが記録されている。以前の「候補dump pathから実体を取得できなかった」という暫定記録は、branchを指定していなかったための確認不足として訂正する。

### 6.1 既存boot/play snapshot 4件の追加抽出

同じprivate-data branchの `boot-check.bin`、`play1-check.bin`、`play2-check.bin`、`play3-check.bin` もbase64で取得し、RAM base `0x00400000`として再抽出した。READMEは各ファイルの正確な採取条件を記録していないため、ファイル名だけから演奏・Note On状態を推定しない。

| Snapshot | blob SHA-1 | `0x0042158D` | `0x0042158F` |
|---|---|---:|---:|
| boot-check | `cd6e0d5d4f9b13cea30b1578acd46aacd3bfff9a` | `00` | `00` |
| play1-check | `256fe95f7b287b55c2d0a3e2e48c0c487a96b89a` | `01` | `00` |
| play2-check | `5264208b6e7001fa0349166901faaa88d364bbc2` | `02` | `00` |
| play3-check | `95d796905c1965bd1623ddd905cea17230a5024a` | `00` | `00` |

- `0x00402DD8` 16-byte regionは4 snapshot間で変化する。boot-check: `00 12 22 DA 00 00 01 B0 00 12 4E 36 00 14 52 3C`; play1/play2: `00 12 24 82 00 00 00 00 00 12 24 82 00 42 20 28`; play3: `00 12 24 82 00 42 20 28 00 12 4E 36 00 14 52 3C`。
- ただし `0x0043E240`／`0x0043E282` の各66 bytesは4 snapshotすべて全zero。64件recordの `+0xD7` と `+0x131` も全件zero。
- `0x0043E00C` の64 bytesは4 snapshotすべて `0x64` で一定。これは6件PART+ snapshotで観測した値列とは異なるため、採取系列を混ぜて同一条件と扱わない。
- 64件record block `0x00428D64`～`0x00433A63` は、この4 snapshot間ではbyte単位で同一。

**判定:** 0x402DD8の16 bytesは複数snapshot間で変化しているため、追加追跡に値する候補である。ただし採取条件が記録されておらず、Note On／meter更新との因果関係は未確認。E240/E282は引き続き全zeroで、演奏中のmeter pipelineの動的証拠にはならない。

### 6.2 0x00402DD8のROM literal xref予備走査

private-data ROM listingの `[0x0C0000, 0x100000)` に相当する16個の0x4000-byte chunkを走査し、literal表記 `00402DD8`／`00002DD8` を検索したが一致はなかった。さらにmeter関連chunk `[0x0D0000,0x0D4000)`にも同表記は見つからなかった。

これは当該範囲におけるliteral-text xrefの不検出に限る。別のROM範囲、register経由、base+offset、computed／indirect access、runtime dispatchは未監査であり、reader／writerが存在しない証明ではない。

## 7. 現在のブロッカー

- このRoundでは実機またはemulatorからの新規RAM captureを取得していない。
- 既存snapshotはPART+操作系列の静止状態で、演奏中のnonzero値を含む証拠としては不足。
- private-data branch `data/split-rom-dump-0x4000` には既存ROM listingと6件のPART+ RAM snapshotが存在し、今回その内容を再抽出した。ただし、これらは演奏中のNote On/Off traceではない。Note On中・Note Off直後の新規snapshotは未取得。
- ROM listingの実体chunkをこのRoundで取得できていないため、capture対象fieldの全writer／callerを新たに再監査したものではない。

## 8. 次の作業

1. `0x00402DD8` のROM reader／writer／clear経路を追跡する。現時点のliteral-text scanは `[0x0C0000,0x100000)` とmeter関連chunkに限定され、pointer経由・computed access・別ROM範囲は未監査。
2. `0x00402DD8` から `0x0043E240/E282` への接続が命令列で確認できるかを調べる。C++ source commentとsnapshot値だけで直結を確定しない。
3. RAM captureを取得できる既存手段（emulator debugger、RAM dump script、test harness、実機capture手順）を特定する。
4. 既存ログ `SMU2000_METER_DBG=1` を使える場合は、まずNative側index 0～15の25ms時系列をbaselineとして保存する。
5. captureが可能になったら、64-modeでindex 0／15／16／31／32／47／48／63を個別にNote On／Note Offし、E240／E282と64 record fieldを同時取得する。
6. 実行時値が得られるまで、製品上の意味・単位・音声peakとの同一性を未確定のまま保持する。

## 9. 変更範囲

本Roundでは調査文書のみを追加する。製品ソース、Firmware bytes、feature branch、PR、mergeには変更を加えていない。


## Round 98 correction — E240 store location (2026-12-15)

Round 98のROM listing再確認により、§2.2の「`0x001294E8` がE240へ保存する」という記述を補正する。

- `0x001294E8` はmapping table／64-record fieldを使ってmeter値を計算し、結果をR0で返すroutine。
- E240への実際のbyte storeは呼出側の0x0D routinesで行う。例: `0x0D140C` がE240 baseをR13へloadし、`0x0D1498` が`0x000C0C18`をcall、`0x0D14A0` が戻り値R0をindex付きdestinationへstoreする。
- E282 smoothingも呼出側routineにあり、例 `0x0D1768` がE240 base、`0x0D1770` がE282 baseをloadし、`0x0D1870–0x0D1884` が両値の平均をE282へstoreする。

詳細と訂正経緯: [45-round98-00402dd8-full-rom-literal-xref-audit.md](45-round98-00402dd8-full-rom-literal-xref-audit.md)。
