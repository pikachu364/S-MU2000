<!--
テーマ別詳細資料。現行結論の要約と、過去の解析根拠・訂正履歴を収録する。
現行状態の正: CURRENT-FINDINGS.md / ACTIVE-TASK.md
原本: ../mu2000-64part-meter-investigation.md
ソース解析基準: 4032712f56184d795e8d739036dd6b4915d524ab
-->

# 表示仕様・メーター本体・Firmware表示経路

## この文書の位置づけ

この文書は、MU2000の16／32／64パート表示、Firmware側の表示値生成、S-MU2000 C++ Nativeメーターの制限を扱うテーマ別詳細資料である。

- **現在有効な結論・未解決事項:** [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)
- **現在の作業・次の調査:** [ACTIVE-TASK.md](ACTIVE-TASK.md)
- **アドレス・関数・配列の索引:** [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md)
- **資料の分割・依存関係:** [SECTION-MAP.md](SECTION-MAP.md)
- **関連する詳細:** [LCD・CGRAM経路](02-lcd-cgram-pipeline.md)、[Firmware状態・テーブル](03-firmware-state-and-tables.md)、[64件mapping table](19-mapping-table-1f528c-data-and-readers.md)、[16-mode LCD lookup table](20-16mode-lcd-lookup-tables.md)

**読み方の原則:** この文書後半には、調査当時の結論・「未解決事項」・「次の調査」を含む時系列記録が残る。それらは記録日時点の状態であり、現在の未解決事項や作業指示ではない。現行判定は必ず上記CURRENT-FINDINGS.mdとACTIVE-TASK.mdを優先する。解決済みの旧課題を、履歴中に「未解決」と書かれているという理由だけで再び未解決扱いしない。

## 1. 現在有効な整理

### 1.1 PLAY表示モード

RAM `0x0042158D` はPLAY表示モード値として確認されている。

| 値 | 表示 |
|---:|---|
| 0 | 16パート |
| 1 | 32パート |
| 2 | 64パート |

これは `0x0042158F` のPART selector stateとは別のbyteである。両者を同じ「パート番号」として扱わない。

### 1.2 Firmware側の表示範囲とLCD位置

- **16パート:** `0x000D136A` がselectorに応じてsource bank offset 0／16／32／48を選択し、64-entry mappingを介して16件を処理する。LCD位置・文字更新には17×17 lookup table `0x001D2860`／`0x001D2981`を使う。
- **32パート:** `0x000D16A0` がselectorからsource bank offset 0／32を選び、32件を処理する。source indexとlocal work indexは別に扱う。
- **64パート:** `0x000D1F04` がindex 0～63を走査する。40-byte表示buffer上ではindex 0～31が17～33、index 32～63が0～16へ配置される。
- **LCD物理位置:** buffer 0～16はLCD 1行目1～17列、buffer 17～33は2行目1～17列。これは位置の対応であり、各セルのパート名・内部indexの製品上の意味まで一括して確定したものではない。
- **補助index:** `0x000D27A8`／`0x000D2920`等がindex 64／65を処理するが、64件のMIDIパート走査とは別の補助処理である。66パートを意味しない。

詳細根拠: §21.16～§21.19、§21.24.67～§21.24.75、[CURRENT-FINDINGS.md §1.4](CURRENT-FINDINGS.md)。

### 1.3 Firmware側のmeter値生成

現在確認できている主要経路は次のとおり。

1. `0x000C0C18` が3候補slotを走査し、対象indexに対応する最大word値を選ぶ。
2. `0x001294E8` が64-entry mappingとrecord `0x00428D64 + index × 0x134` の情報を使い、基準値との差分・clamp・係数乗算を行い、計算結果をR0で返す。
3. 0x0D側caller（例: `0x0D140C`でE240 baseをR13へload、`0x0D1498`で`0x000C0C18`をcall、`0x0D14A0`で戻り値R0を`E240 + index`へbyte store）が計算結果を保存する。
4. smoothing routine（例: `0x0D1768`でE240 base、`0x0D1770`でE282 baseをload、`0x0D1870–0x0D1884`）はE240[index]とE282[index]を平均し、E282[index]へstoreする。
5. `0x0043E00C` はper-index lookup／更新判定用領域であり、meter出力値そのものではない。

64件record、mapping、writer／clearの命令列は確認済み。ただし、E240のbyteが製品上どの単位・表示量を表すか、実音声ピークと同じかは確定していない。保存済みsnapshotではE240／E282の対象範囲がzeroだったため、演奏中の連続captureによる動的確認が残る。

詳細根拠: §20.57～§20.58、§21.24.52、§21.24.54～§21.24.55、§21.24.72、[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)。

### 1.4 S-MU2000 C++ Nativeメーターの16要素制限

ソース解析基準commit `4032712f56184d795e8d739036dd6b4915d524ab`で確認した現状:

| 配列 | 現在の要素数 | 用途 |
|---|---:|---|
| `m_meter_lv` | 16 | Native集計とFirmware委譲値を合成した生値 |
| `m_meter_smooth` | 16 | LCD描画用平滑化値 |
| `m_fw_meter` | 16 | Firmware委譲note-onの一時meter値 |
| `m_fw_meter_at` | 16 | 一時meter値の記録時刻 |
| `m_fw_notes` | 64 | Firmware発音数 |
| `m_meter_cell` | 16 | LCD上下8セル分の文字code cache／所有権 |

- Native集計呼び出しは `fill_meter(m_meter_lv, 16)`。関数は `s.part >= n` を除外するため、内部index 16～63は集計されない。
- Firmware委譲値も `part < 16` の条件内でのみ保存される。
- 合成・平滑化ループも0～15。
- `draw_meter()` は16値を8列×左右2値へ配置する固定描画で、16～63を直接描画しない。
- `m_meter_cell[16]` は音量値ではなくLCDセルの文字cacheであり、数値配列と同じ理由で64要素化しない。

**結論:** Native driverのslot管理上限は64だが、S-MU2000 C++側のmeter保持・集計・平滑化・描画は16要素に制限される。B入力の内部index 16～31が正しく割り当てられても、この後段制限でmeter対象から外れる。配列容量の変更とLCD表示設計は別の作業である。製品ソースは変更していない。

詳細根拠: §21.24.23～§21.24.26、§21.24.37、§21.24.45、[10-native-b-side-meter-path.md](10-native-b-side-meter-path.md)。

### 1.5 PART selector state `0x0042158F`

- PART+系列の保存snapshotでは `0x0042158F` が `00 / 10 / 20 / 30 / 40 / 41` と変化した。ユーザー報告の表示遷移と値は対応するが、snapshotだけでLCD表示ラベルや正式な番号体系まで証明したものではない。
- `0x000D0C8A` は独立関数ではなく、`0x000D0C40` 内のbyte store命令。
- 明示dispatch site `0x0012CFB8` は `byte[record+0xF6]` をR4へ渡し、`0x000D0C40` へtail dispatchする。
- `0x000D0C40` はhelper戻り値・入力値範囲・state byteの条件を確認してからselectorへstoreする。
- 別writer `0x000D3ED4` も存在するが、PART+ snapshot値とは整合せず、同じ操作経路と断定しない。

**現状:** writer内部とdispatch siteまでは確認済み。dispatchを選ぶ上位caller、record baseの生成元、`record+0xF6` writer、PART+／PART-操作との実行時接続は未解決。PART- snapshotと単発操作前後差分も未取得。

詳細根拠: §21.20～§21.25、§21.24.47～§21.24.79、[ACTIVE-TASK.md](ACTIVE-TASK.md)、[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)。

## 1.6 PART selectorの入力・処理・出力フロー

この図は、PART操作側からselector更新までと、selector／表示modeからLCD処理までを一枚にまとめたもの。線種は接続の確度を示す。

- **実線:** ROM listingで命令・データの受け渡しを確認した接続。
- **破線:** 上位caller、pointer生成、record field writerなど、実行時接続が未確認の箇所。
- **青色ノード:** 表示modeによる処理分岐。selectorとは別のRAM byteで制御される。

```mermaid
flowchart TD
    subgraph INPUT["入力：操作・runtime context"]
      OP["PART+ / PART- 操作"]
      CB["callback / runtime dispatch"]
      RP["record base pointer<br/>生成元・index未確認"]
    end

    subgraph UPDATE["処理：selector更新"]
      ENTRY["0x0012CFB8<br/>明示dispatch site"]
      READ["byte[record + 0xF6] をread"]
      HANDLER["0x000D0C40<br/>R4 → R14"]
      CHECK["helper戻り値・入力範囲・state gate"]
      STORE["0x0042158F<br/>selector state store"]
    end

    subgraph DISPLAY["出力：表示処理"]
      MODE["0x0042158D<br/>display mode: 16 / 32 / 64"]
      ROUTE{"display mode"}
      F16["0x000D136A<br/>16件処理"]
      F32["0x000D16A0<br/>32件処理"]
      F64["0x000D1F04<br/>64件走査"]
      BANK16["selector 0x0042158F<br/>bank offset 0 / 16 / 32 / 48"]
      BANK32["selector 0x0042158F<br/>bank offset 0 / 32"]
      LCD16["17×17 lookup tables<br/>0x001D2860 / 0x001D2981"]
      LCD32["LCD buffer index 17～33"]
      LCD64["LCD buffer index 0～33"]
    end

    OP -. "操作からの動的caller未確認" .-> CB
    CB -. "entry選択・R4設定元未確認" .-> ENTRY
    CB -. "record base生成元未確認" .-> RP
    RP --> READ
    ENTRY --> READ
    READ --> HANDLER
    HANDLER --> CHECK
    CHECK --> STORE

    MODE --> ROUTE
    ROUTE --> F16
    ROUTE --> F32
    ROUTE --> F64
    STORE --> BANK16
    STORE --> BANK32
    BANK16 --> F16
    BANK32 --> F32
    F16 --> LCD16
    F32 --> LCD32
    F64 --> LCD64

    classDef confirmed fill:#e8f5e9,stroke:#2e7d32,color:#1b1b1b;
    classDef unknown fill:#fff3e0,stroke:#ef6c00,stroke-dasharray:5 4,color:#1b1b1b;
    classDef mode fill:#e3f2fd,stroke:#1565c0,color:#1b1b1b;
    class OP,CB,RP unknown;
    class ENTRY,READ,HANDLER,CHECK,STORE,BANK16,BANK32,F16,F32,F64,LCD16,LCD32,LCD64 confirmed;
    class MODE,ROUTE mode;
```

### アドレスごとの入力・処理・出力

| アドレス／対象 | 入力 | 処理 | 出力・次の接続 |
|---|---|---|---|
| PART+／PART- | panel操作 | 上位callback／runtime dispatchが対象handlerを選ぶと想定される | `0x0012CFB8`への動的接続は未確認 |
| `0x0012CFB8` | callerから渡されるrecord pointer | record `+0xF6` byteをreadし、R4へ渡す | `0x000D0C40`へtail dispatch |
| record `+0xF6` | record base pointerとfield byte | dispatch入力値として読み出される | R4経由でhandlerへ。writerと値の意味は未確認 |
| `0x000D0C40` | R4の入力byte | R4→R14、helper／range／state gateを評価 | 条件成立時にselector `0x0042158F`を更新 |
| `0x0042158F` | handlerの条件付きstore、別writerも存在 | 16／32 mode pathのbank selectorとして参照 | 16 modeのoffset 0/16/32/48、32 modeのoffset 0/32 |
| `0x0042158D` | PLAY表示mode state | 0=16、1=32、2=64の表示処理を選択 | `0x000D136A`／`0x000D16A0`／`0x000D1F04` |
| `0x000D136A` | 16 mode、selector、64-entry mapped buffer | bankを選び、17×17 lookupを参照 | upper／lower LCD source buffer |
| `0x000D16A0` | 32 mode、selector | offset 0／32を選び32件走査 | LCD buffer index 17～33 |
| `0x000D1F04` | 64 mode | index 0～63を走査 | LCD buffer index 0～33。selector `0x0042158F`によるbank選択とは別経路 |

**読み違い防止:** `0x0042158D`は16／32／64の表示mode、`0x0042158F`は16／32 mode pathでbank選択に使われる別byte。64 modeの64件走査を`0x0042158F`が直接選択するとは確認していない。PART操作からcallback、record base、`+0xF6` writerまでの破線は仮説・未確認であり、実線の静的命令経路と同じ確度ではない。

詳細: [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.4／§1.9／§1.10。

## 2. 解決済み・更新済みとして扱う項目

次の項目は、過去の節で「未解決」「未取得」と記録された後、後続調査で確認・訂正されている。過去節の表現を現行状態として再利用しない。

1. **64パート本体の走査範囲:** `0x000D1F04` がindex 0～63を走査することをloop終端まで確認済み。
2. **64パート表示buffer位置:** 34個のbuffer index 0～33への格納式と、LCDの上下行・列位置を確認済み。
3. **16-mode mapping table:** `0x001F528C`の実データとreaderを確認済み。Round 56のarchive未収録結論はRound 57でsupersede。
4. **16-mode LCD lookup table:** `0x001D2860`／`0x001D2981`の実データ（各17×17）と参照・更新処理を確認済み。glyphの画面上の意味は別途未解決。
5. **Firmware meter sourceの主要計算:** `0x000C0C18`→`0x001294E8`→E240 store→E282平均化の命令列を確認済み。値の製品上の単位・意味は未確定。
6. **PART selector writerのdispatch site:** `0x000D0C40`への明示dispatch siteが`0x0012CFB8`であることを確認済み。上位callerやrecord生成元まで解決したわけではない。
7. **B側C++ meter欠落:** MIDI受信index変換ではなく、C++側の16要素境界が後段の欠落箇所であることをソース全体照合で確認済み。

## 3. 現在の未解決事項

以下を、このテーマで現在も残っている課題として扱う。各項目の古い調査ログや個別命令列は、後半の履歴節とリンク先に保持する。

### 3.1 PART selectorの操作経路と番号体系

- `0x0042158F`のbit／field構成と、LCD表示番号・A/B/C/D・A/D入力の正式な対応。
- `0x0012CFB8`を選択する上位caller／runtime dispatch、record baseの生成元、record `+0xF6`のwriter。
- PART+／PART-それぞれの単発操作前後RAM差分。PART- snapshotは未取得で、両操作が同一経路か別経路か未確定。
- `0x000D3ED4`の別writerと、PART操作で観測したselector値との関係。

### 3.2 表示ラベル・mapping・glyphの製品上の対応

- `0x001F528C`のbank 0～3とGUI A/B/C/D、MIDI channel、panel part番号の対応。
- `0x001D2860`／`0x001D2981`のbyte値とCGRAM glyph形状・画面上の表示内容。
- index 64／65の補助値が実機画面のどの項目に対応するか。

### 3.3 Firmware meter値の意味と動的更新

- record `+0x131`、`+0xD6`／`+0xD7`、`0x0043E240`／`0x0043E282`の製品上の意味・単位。
- `0x000C0B96`の上位callerが渡す値の意味（note velocityか、別のevent intensityか）。
- 実演奏中にsourceがnonzeroとなる条件、D7>D6 cleanup、D7 zero transition、`+0x131` clear timing。
- E240／E282の短い間隔の連続capture。保存済みsnapshotがzeroであることだけでは、演奏中に更新されないとは結論できない。

### 3.4 C++側64値のUI設計

- 内部meter値を64件保持する場合のbank／page選択、実機表示モードとの対応、LCDセル所有権とFirmware描画との共存。
- 64件の内部保持と、物理LCD上で同時に64件を表示することを混同しない。現行LCD描画は16値固定。

### 3.5 関連する実機信号経路

- PLGのMELI音声振幅が本体Firmwareの表示値へ反映されるか。
- 実機の最終MEG routingと物理信号形式。
- SCI4のSysEx制御通信とSWP30を通る音声streamを別経路として扱う。

詳細: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md)、[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)。dispatch／callback table全体の残件は[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)とCURRENT-FINDINGS.md §3.4を参照。

## 4. 詳細記録の参照

過去の解析本文・逆アセンブル根拠・snapshot照合・訂正履歴は、[01-display-and-meter-core-history.md](01-display-and-meter-core-history.md)へ分離した。

- このファイルは調査経緯を保存する履歴資料であり、現在の結論や作業指示の正本ではない。
- 履歴中の「未解決事項」「次の調査」は記録当時の状態を示す。現在の判断には本書の1～3節、[CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、[ACTIVE-TASK.md](ACTIVE-TASK.md)を優先する。
- 技術的な根拠を確認するときは、履歴資料の該当節と関連するテーマ別資料を参照する。

## 5. 元文書からの収録範囲と関連資料

この文書には、冒頭の目的・調査分割、§1～§14、§20.47～§20.58、§21.1～§21.25、および§21.24.50～§21.24.79の詳細記録を収録する。原本の節番号・コード・表・訂正履歴を保持し、原本を置き換えない。

関連資料:
- [LCD・CGRAM経路](02-lcd-cgram-pipeline.md)
- [Firmware状態・テーブル](03-firmware-state-and-tables.md)
- [Voice record](04-voice-records.md)
- [B側Native meter経路](10-native-b-side-meter-path.md)
- [64件record meter writer／snapshot](11-record-meter-writer-and-snapshot.md)
- [mapping table実データとreader](19-mapping-table-1f528c-data-and-readers.md)
- [16-mode LCD lookup table](20-16mode-lcd-lookup-tables.md)

---



## 21.24.80 Round 99 — E240 index boundとE282 clear helper

Round 99で`0x0D0000–0x0D3FFF` listingを再確認し、E240/E282処理のcaller引数・loop制御を整理した。

### E282 clear

`0x0D1348`はE282 base `0x0043E282`をR4へloadし、66 bytesをzero storeする。加えて`0x0043E2C7` flag byteをzeroにする（最後のstoreはRTS delay slot）。このhelperは`0x0D132E`と`0x0D1336`からcallされる。callerの条件は未追跡なので、meter更新のたびに必ずclearされるとは言わない。66はclear長であり、64 MIDI parts＋2 partsという意味ではない。

### E240 loop bound

`0x0D136E`はcaller R4の下位byteをR2へ取り出す。`0x0D1372`のR1=64はselector `0x0042158F`とのrange checkに使われる。`0x0D1376`でR14=0となり、loop tail `0x0D167A–0x0D1682`でR14を1増加し、stack+8に保存されたR2（初期R4下位byte）と比較する。よってloop boundはcaller引数依存であり、R1=64をloop boundと解釈しない。callerのR4設定元・mode別値は未確認。

### E240 store paths

- `0x0D1498`／`0x0D14AE`から`0x000C0C18`をcallし、戻り値R0をE240+indexへstore。
- `0x0D151C–0x0D1528`はlocal buffer byteをE240+indexへcopy。
- `0x0D152C–0x0D156E`はE00Cのindex別gateを参照し、条件成立時E240[index]をstep update、127 clamp。
- `0x0D1574–0x0D1588`はE240[index]とE282[index]を平均しE282へstore。

複数のstore pathがあるため、E240を単一sourceからの単純copy destinationとは扱わない。全64 indexの常時更新、callerのmode別bound、E00Cの意味、E240/E282の値の単位、`0x00402DD8`との接続は未確定。

詳細: [46-round99-e240-index-bound-and-e282-clear.md](46-round99-e240-index-bound-and-e282-clear.md)。


### Round 99 caller follow-up

`0x0D136A`へのdirect BSRは`0x0C0000–0x0FFFFF` subrange内で3箇所確認した。`0x0D10D6`のdelay slotはR4=16、`0x0D10F6`はR4=32、`0x0D1284`はR4=16を設定する。`0x0D10B6`の`0x0042158D` dispatchでは値0→0D10D6、値1→0D16A0、値2→0D1F04、値3→0D10F6となる。値3の意味は未確定であり、64-modeは別entry 0D1F04。

同じsubrangeでE282 clear helper `0x0D1348`へのdirect BSRは7箇所（0D118E、0D11E0、0D11EE、0D11FC、0D120E、0D132E、0D1336）。clear callerの上位条件と実行時頻度は未確定。


## 21.24.81 Round 100 — 64-mode E240/E282 64-index loop

`0x0D10B6`が`0x0042158D`を読み、mode value 2で`0x0D1F04`へ分岐する。routineは`0x0D1F88`でE240 baseをR14、`0x0D1F90`でE282 baseをR9へloadし、R12=0をcurrent indexにする。

各indexについて、PartAssign check後に`0x000C0C18`の戻り値をE240[index]へstoreするpath（`0x0D1FF2–0x0D1FFA`／`0x0D2006–0x0D200E`）、local buffer byteをcopyするpath（`0x0D201E`／`0x0D202E`）、E00C[index] gateに基づきE240[index]を+16して127 clampするpath（`0x0D2030–0x0D206C`）がある。

その後、`0x0D2076–0x0D2088`でE240[index]とE282[index]を読み、加算後に右shift 1回して平均値をE282[index]へstoreする。

loop tailは制御pathに応じて`0x0D239A`、`0x0D258E`、`0x0D2766`のいずれかでR12をincrementする。共通終端`0x0D276A`でR12を64と比較し、R12<64なら`0x0D1F94`へ戻る。従ってこの64-mode routineがindex 0～63を処理するloop domainは静的に確認済み。

この結論はloop domainの確認であり、全indexが毎回nonzeroになることや同じstore branchを通ることを意味しない。E00C gateの生成元・意味、meter byteの単位、`0x00402DD8`との接続、Note On/Off時系列は未確定。

詳細: [47-round100-64mode-e240-e282-64index-loop.md](47-round100-64mode-e240-e282-64index-loop.md)。


## 21.24.82 Round 101 — E00C clear and mapped-buffer helper

`0x0CDD14`は`0x0043E00C`をR4へloadし、R5=`0x0008000B`でgeneric dispatcher `0x0012558C`をcallする。`0x0012558C`は上位／下位fieldをdecodeし、この値では`0x125D96`へ進む。`0x125D96–0x125DB0`はR4 destinationの先頭64 bytesをzero fillし、`0x125DB4–0x125DD0`はdestination+64から2 bytesをzero fillする。従って既知のE00C callerは66-byte clearを行う。

同dispatcherの別branch `0x1258D0`はmapping table `0x001F528C`を64 entry走査し、record base `0x00428D64`＋ordinal×`0x0134`＋`0x0B`からbyteを読みR4 destinationへ書く。さらに`0x00421F7C`のstride`0x54` tableから2 bytesをdestination+64／+65へ書く。これは64+2 bytesのmapped output branchである。

ただし、既知のE00C caller `0x0CDD14` はR5=`0x0008000B`によりclear branchを選び、mapped output branchを選ばない。従って`0x1258D0`をE00C nonzero writerと同定する根拠はない。E00Cのnonzero writer／fill caller／clearとfillの実行順は未確定。

詳細: [48-round101-e00c-clear-and-mapped-buffer-path.md](48-round101-e00c-clear-and-mapped-buffer-path.md)。
