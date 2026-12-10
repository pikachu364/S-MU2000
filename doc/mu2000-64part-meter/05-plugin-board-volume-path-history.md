# 05-plugin-board-volume-path — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [05-plugin-board-volume-path.md](./05-plugin-board-volume-path.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# プラグインボードの音量情報取得経路

最終確認日: 2026-12-07  
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`

## 調査範囲と区別

「プラグインボードの音量情報」は、次の2系統を混同しない。

1. **実機PLGボードとMU2000 Firmwareの通信** — SCI4経由のSysEx問い合わせ・応答。ボードのパラメーター値を取得する経路。
2. **S-MU2000内の仮想マルチパートボードのレベル表示** — エミュレーターが生成した音声からチャンネルごとのピークを計算し、GUIへ渡す経路。

現時点では、実機PLGボードから音声振幅／レベルメーター値そのものを取得する専用通信は確認できていない。一方、仮想マルチパートボードにはGUI向けの独立したピーク取得経路が実装されている。

## 1. 実機PLGボードとの通信経路

### 1.1 物理インターフェース

- FirmwareとPLGボード間の通信はSCI4の4番目のチャンネル（chan 3）。
- メモリマップは `0xF00000–0xF0003F`。TX先は `0xF00020` の宛先ビットでPLG1～3を選択する。
- S-MU2000では `src/mu2000.cpp` がSCI4を初期化し、TX byteを `plg_tx_byte()`、受信byteを `plg_pump()` で扱う。
- Firmwareからボードへ送られる主な内容はYamaha SysEx（機種 `4E`／`4F`／XG `4C`）。

根拠: `src/mu2000.cpp` のSCI4バスマップ・IRQ設定・`plg_tx_byte()`・`plg_pump()`。ソースblob SHA: `bfaa708c5ecd21b531e6987304d04bba4257cdc3`。

### 1.2 起動時のボード情報取得

起動時、FirmwareはPLG1～3へ問い合わせ、応答から少なくとも次の情報を収集する。

- ボード種別・番号
- ボード名
- SYS／PARTパラメーター数
- パラメーターアドレス表
- 音色バンクとプログラムの有無
- 音色名

この取得はボードの識別・設定画面・音色選択のための情報であり、音声レベル値の取得と同じではない。

### 1.3 パラメーター値の問い合わせ

既知の問い合わせ形式:

```
MU → PLG: F0 43 40 03 <番地4byte> 40 <サイズ> 00 F7
PLG → MU: F0 43 40 40 <番地4byte> <長さ> <値...> F7
```

設定画面用には別形式 `F0 43 40 00 <番地4byte> F7` と応答 `40 43 ...` がある。

重要点:

- 問い合わせ対象の番地は、起動時にボードが申告したパラメーター表から選ばれる。
- 応答はそのパラメーターの値である。
- 現在確認できるプロトコル記録では、これを音声出力の瞬時振幅・ピーク値と解釈できる根拠はない。
- `4C 70` のPartAssignは本体側が特別扱いする設定項目であり、音量メーター値ではない。

根拠: `doc/plg-protocol.md`「表示のためのやり取り」。blob SHA: `6df0347779c8b02e3cf01daa818e566beb024d6e`。

## 2. S-MU2000仮想マルチパートボードのピーク取得

この経路は実機PLGとのSCI4通信とは別であり、S-MU2000が内部で音源をレンダリングする仮想ボード向け。

### 2.1 MIDI入力から仮想ボード音源まで

- 口EのMIDIは `board_midi_in()` で受信し、16チャンネルのパーサーを通して仮想マルチパート音源へ渡す。
- MIDIチャンネルメッセージからノート・ベロシティ・CC・ベンド等を更新する。
- ボードの音量・エクスプレッション・パン・各エフェクト送りは、マルチパートボード側のチャンネル状態 `vb_chan` が保持する。
- XGのCC7／CC11等の設定値をゲインへ変換する処理は `vb16_gain()`。

根拠: `src/mu2000.cpp` の `board_midi_in()`・`vb16_gain()`。blob SHA: `bfaa708c5ecd21b531e6987304d04bba4257cdc3`。

### 2.2 音声レンダリング時のピーク計算

`vb16_mix()` が音源ごとのチャンネル音声をレンダリングし、チャンネルごとにミキサーへ加算する。

- DLSは左右別、FC16／FM16／HARM16／USER16は実装に応じたチャンネル音声を返す。
- 共通mix lambdaでdry／reverb／chorus／variation／insertionの各バスへ加算する。
- ピーク値は次式で更新される。

```cpp
c.peak = std::max(c.peak,
    std::max(std::fabs(l * c.gain[0]),
             std::fabs(r * c.gain[1])));
```

ここで `l/r` はボード音源のチャンネル出力、`gain[0/1]` は音量・エクスプレッション・パンを反映したdry左右ゲイン。

**測定位置の注意:** このピークはdry経路のゲイン適用後の値であり、reverb／chorus／variation／insertionの戻りを含む最終出力ピークではない。MU全体の最終DAC出力レベルとも別物。

根拠: `src/mu2000.cpp` `vb16_mix()`。blob SHA: `bfaa708c5ecd21b531e6987304d04bba4257cdc3`。

### 2.3 GUIへの取得・減衰

データの受け渡し経路:

```
仮想ボード音源
  ↓ render
vb16_mix()
  ↓ dry左右ゲインを掛けて c.peak を最大値更新
m_vb16[16].peak
  ↓ board_parts(out[16])
board_part.level = c.peak
c.peak *= 0.6f
  ↓ board_view::poll()（画面1コマごと）
GUI側の共有スナップショット
  ↓ board_view::get()
ボードの16チャンネル表示
```

- `mu2000::board_parts()` は16チャンネルの状態をコピーし、`board_part.level` に直近ピークを返す。
- 読み出しのたびに内部ピークへ `0.6` を掛けるため、GUIが読むごとにレベルが減衰するピークホールド方式。
- `src/ui/board_view.h` の `poll()` は画面1コマごとに音声スレッドへ取得要求を出し、結果をmutex保護の共有領域へコピーする。
- GUIは `get()` でスナップショットを読む。GUI描画側が音源内部状態を直接読む設計ではない。

根拠:
- `src/mu2000.cpp` `board_parts()`。blob SHA: `bfaa708c5ecd21b531e6987304d04bba4257cdc3`
- `src/mu2000.h` `board_part`／`vb_chan`。blob SHA: `ba9011ac86137bcd6c43b9490c9ca6a872784812`
- `src/ui/board_view.h`。blob SHA: `824ed8ff374b9068c0f4beb5a3acf4b4cf1ceefc`



### 2.4 GUI上の2種類のレベル表示は意味が異なる

同じ仮想マルチパートボード画面でも、表示項目の取得元を分ける必要がある。

**Master Editorの「Level」列**

- `board_panes::board_parts_pane()` が音声スレッドへ `mu.board_parts(now)` を依頼する。
- 戻った `board_part.level` を `ProgressBar(min(1, sqrt(level) * 1.4))` で表示する。
- これは §2.2 の `vb16_mix()` で得たdry出力ピークを表示する経路。

**Overviewの「VEL」列**

- `overview::board_rows()` は `board_view::poll()`／`get()` で同じ `board_part` 情報を受け取る。
- ただし `board_row()` の「VEL」表示は `p.level` を使っていない。
- `p.note_ons` の変化を検出し、その時点の `p.velocity / 127.0f` を `m_board_level[ch]` に保持し、毎フレーム `DeltaTime * 1.6` ずつ減衰させて描画する。
- よってOverviewの「VEL」はノートオン時ベロシティの活動表示であり、実際の音声振幅ピークではない。

**読み出しによる減衰の副作用**

`board_parts()` 自体が呼び出しのたびに `c.peak *= 0.6f` を実行する。OverviewとMaster Editorの両方が同時に取得すると、各取得が同じ内部ピークを減衰させるため、単一の読み出し先だけを想定した減衰速度にはならない可能性がある。これはコード構造から分かる性質であり、同時表示時の実際の取得頻度・見た目への影響は未測定。

根拠:
- `src/ui/overview.cpp` `board_rows()`／`board_row()`。blob SHA: `10ae66784034927ca5de1af2dba38d6d9fcb25d2`
- `src/ui/master_editor.cpp` `board_parts_pane()`。blob SHA: `321e556778460961ce1bb3e4a470e1d9b7d32051`
- `src/ui/overview.h`。blob SHA: `95e946a6f572e343b1a6b8cefd2a142900ab0581`
- `src/ui/master_editor.h`。blob SHA: `580599be84c4e0cb9b8391070fd6b8c1d6ebcb06`

### 2.5 1パート型ボードとの違い

- `vb_slot` はPLG1～3相当の1パート型ボード（FC／USER）を保持する構造。
- `vb_slot` には `peak` フィールドがなく、`vb1_mix()` にも上記のピーク更新処理はない。
- `board_parts()` はマルチパート型ボードの16チャンネル状態を返すAPIとして定義されている。
- よって、現行ソースで確認できるGUI向けピーク取得はマルチパート仮想ボード用。1パート型仮想ボード／実機PLG1～3のピーク取得経路が同じ形で存在するとはいえない。

根拠: `src/mu2000.h` の `vb_slot`／`vb_chan`／`board_parts()`、`src/mu2000.cpp` の `vb1_mix()`／`vb16_mix()`。



## 2.6 音量・エクスプレッション等の取得元

仮想ボードの音声ピーク値とは別に、音声へ掛ける「音量設定値」の取得元も型によって異なる。

### 1パート型（PLG1～3相当の仮想ボード）

`vb1_mix()` は割り当て先パートのワークRAMを64サンプルごとに読み直す。

| XGパートRAM | 用途 |
|---|---|
| `part_base(part) + 0x0B` | Volume |
| `part_base(part) + PART_EXP` | Expression |
| `part_base(part) + 0x0E` | Pan |
| `part_base(part) + 0x12` | Chorus send |
| `part_base(part) + 0x13` | Reverb send |

VolumeとExpressionは `level_of(value)` で倍率化される。式は `(clamp(value, 0, 127) / 127)^2`。左右パン・送りを加えて `s.gain[0..5]` を更新し、ボード音声をMUのdry／reverb／chorusバスへ加える。

これは「MUのXGパート設定値を読み、仮想ボードの音声へ適用する」経路であり、ボード出力の音量測定ではない。

### マルチパート型（口Eの16チャンネル）

`board_midi_in()` で受けたMIDI CCを `vb_chan` に保存し、該当CCで `vb16_gain()` を呼び出してゲインを再計算する。

| CC | `vb_chan` のfield | 意味 |
|---:|---|---|
| 7 | `vol` | Volume |
| 10 | `pan` | Pan |
| 11 | `exp` | Expression |
| 91 | `rev` | Reverb send |
| 93 | `cho` | Chorus send |
| 94 | `var` | Variation send |

このため、マルチパート型の設定値はMUの本体パートRAMを参照するのではなく、口EのMIDIから受け取ったチャンネル状態が元になる。

根拠: `src/mu2000.cpp` `vb1_mix()`・`vb16_gain()`・`board_midi_in()`。blob SHA: `bfaa708c5ecd21b531e6987304d04bba4257cdc3`。レベル倍率式は `src/vboard.h` `level_of()`（blob SHA `6e6105f0efbc5fb1a11c730e82f386f0f02805e3`）。

## 3. 本体内蔵音源のLCDメーターとの違い

本体の演奏画面メーターは、仮想ボードGUIの `board_parts()` とは独立している。

既存のFirmware解析記録では、内蔵音源側は概ね次の経路。

```
音の管理 0x0012921E / 0x0012923E
  ↓
RAM 0x00402DD8（パート1～16の目盛り）
  ↓ 0x000D1340系の演奏画面処理（約25ms）
RAM 0x0043E240（読み出し元）
  ↓ 平滑化
RAM 0x0043E282
  ↓
LCD表示用領域
```

Native Engineでは `fill_meter(m_meter_lv, 16)` と `m_fw_meter[16]` を使い、16パート分を集計・補完する。Firmwareが鳴らした音の目盛りも、Native側が受け渡したノート情報から作る。これは仮想マルチパートボードの `c.peak` を読み込む経路ではない。

根拠: `doc/native-engine.md` §6.148・§6.188、`src/mu2000.cpp` のメーター更新部。既存テーマ別資料 [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.2～§21.4も参照。

## 4. 現時点の判定

### 確認済み

- 実機PLG通信には、ボード申告パラメーターの値を問い合わせるSysEx経路がある。
- 現在読めているPLGプロトコル記録からは、音声レベル／ピーク専用の問い合わせコマンドは確認できていない。
- S-MU2000の仮想マルチパートボードでは、音声レンダリング中にdry左右のゲイン適用後ピークをチャンネルごとに保持する。
- `board_parts()` がそのピークを `board_part.level` としてGUIへ渡し、読み出しごとに内部値を0.6倍する。
- このGUI向けピーク取得APIはマルチパート型仮想ボード向けであり、1パート型の `vb_slot` には同じpeak保持フィールドがない。
- 本体LCDメーター経路と仮想ボードのピーク経路は別系統である。

### 未確認・次に追う項目

1. 実機FirmwareのPLGボード関連処理に、音量／レベルの取得を目的とした別のSysEx番地・コマンドが存在するか。現行の `doc/plg-protocol.md` の調査範囲外を確認する。
2. PLGボードが本体LCDメーターに反映される実機条件。内蔵音源の `0x00402DD8` 系統とPLG出力の接続を、実機またはFirmware命令列で確認する。
3. 1パート型仮想ボードにもピーク値を追加する必要があるか。これは現行仕様の確認後に判断し、ソース変更は別途明示指示があるまで行わない。
4. マルチパート型ピーク値が画面上でどのように正規化・描画されるか（`board_view` を呼び出すUI側の表示箇所）を追う。

## 5. 参照ファイルと固定基準

| ファイル | 参照位置 | blob SHA |
|---|---|---|
| `src/mu2000.cpp` | SCI4、`vb_from_firmware`、`vb_tap`、`board_parts`、`vb16_mix`、`vb1_mix`、`vb_render_all` | `bfaa708c5ecd21b531e6987304d04bba4257cdc3` |
| `src/mu2000.h` | `board_part`、`vb_slot`、`vb_chan`、`board_parts()` 宣言 | `ba9011ac86137bcd6c43b9490c9ca6a872784812` |
| `src/ui/board_view.h` | GUI polling・snapshot | `824ed8ff374b9068c0f4beb5a3acf4b4cf1ceefc` |
| `src/ui/overview.cpp` | OverviewのVEL表示（note velocity由来） | `10ae66784034927ca5de1af2dba38d6d9fcb25d2` |
| `src/ui/master_editor.cpp` | Master EditorのLevel表示（`board_part.level`由来） | `321e556778460961ce1bb3e4a470e1d9b7d32051` |
| `src/ui/overview.h` | Overviewのboard view保持・VEL状態 | `95e946a6f572e343b1a6b8cefd2a142900ab0581` |
| `src/ui/master_editor.h` | Master Editorのboard parts snapshot | `580599be84c4e0cb9b8391070fd6b8c1d6ebcb06` |
| `src/vboard.h` | 仮想ボードのレベル・ゲイン計算 | `6e6105f0efbc5fb1a11c730e82f386f0f02805e3` |
| `doc/plg-protocol.md` | 実機PLGプロトコル調査 | `6df0347779c8b02e3cf01daa818e566beb024d6e` |



## 3.1 本体LCDメーターの値は音声波形ピークの直接測定ではない

既存の [doc/native-engine.md](../native-engine.md) §6.148／§6.188 と、基準コミット `4032712f56184d795e8d739036dd6b4915d524ab` の実装を照合した。

### 値の生成式

- Firmware側の演奏画面メーター経路は、音の管理処理（ROM PC `0x0012921E`／`0x0012923E`）からRAM `0x00402DD8`（パート1～16の目盛り）へ値を作り、画面処理 `0x000D1340` が約25msごとに `0x0043E240` へ写す。その後 `0x0043E282` へ平滑化し、LCD画面影 `0x0043DC9A` へ描画する。
- native側のFirmware発音分の再現では、ノートオン時に `m_ndrv.part_meter(part, vel)` を使って `m_fw_meter[part]` を更新する（`src/mu2000.cpp`）。
- `native_driver::meter_of(part, vel)` は `PART_GAIN` をワークRAMから読み、`g = PART_GAIN - 1`、`v = (vel * g) >> 7`、上限127で目盛りを計算する（`src/xg/native_driver.h`）。PART_GAINにはパート音量・エクスプレッション・マスター音量・インサーション損が反映される。
- よって、少なくともnativeがFirmwareのメーター挙動を再現する値は、ノートベロシティとパートゲインから計算する目盛りであり、PLGから返る音声サンプルを測定したピーク値ではない。

### PLG音声経路との関係

- MAMEの接続定義では、PLG出力がSWP30スレーブのMELI入力へ戻る音声経路がある（[06-body-plugin-signal-path.md](06-body-plugin-signal-path.md)）。
- 一方、上記LCDメーターのnative再現経路はノートイベント・ベロシティ・PART_GAINに基づく。PLGの戻り音声をサンプル単位で測定して `0x00402DD8` へ書く処理は、今回照合した資料・実装では確認できていない。
- したがって、LCDメーターがPLGの演奏に反応する場合でも、それを「PLG出力音声の実測ピーク」と解釈してはならない。ノートイベントに基づくパート目盛りである可能性を分けて扱う。
- ただし、実機FirmwareがPLGスロットの音声を別途検出している可能性まで否定したわけではない。PLG入力・出力のどの処理が `0x00402DD8` の更新に関与するかは、Firmware命令列または実機RAMTRACEで追加確認が必要。

### 判定

- **確認済み:** nativeのLCDメーター再現値は `(velocity * (PART_GAIN - 1)) >> 7` を上限127で計算する。
- **確認済み:** PART_GAINは音量等のゲイン要因を含む。したがってメーター値は単純なMIDIベロシティ表示でもない。
- **確認済み:** PLGの音声戻り経路と、native側のLCDメーター計算経路は異なる処理として実装されている。
- **未確認:** 実機FirmwareがPLG音声戻りの実振幅を別経路で測定するか、またPLGノートのベロシティ由来目盛りを本体LCDへ反映する条件。


## 3.2 2026-12-07 ROM命令列による経路の再照合・訂正

本節は、上記§3および§3.1に残っていたFirmware PC・RAM経路の説明を、private-dataの分割逆アセンブルと全体逆アセンブルで再照合した訂正である。**旧記述の `0x000D1340`／`0x0012921E`／`0x0012923E` をメーター値のwriterとして扱う説明は撤回する。**

### 直接確認できた命令列

- `ram-dumps/0x0D1280-0x200.txt`（SHA `b9410a468e53e457b9638d5f70c62834f4016ebf`）では、`0x000D1340` は関数エピローグ内の `MOV.L @R15+,R12`。演奏画面メーターを更新する処理の入口ではない。
- 同じ範囲の `0x000D1348` は別のhelperで、`R4=0x0043E282` を基点に66byteを0で埋め、最後に `0x0043E2C7` も0にする。これは初期化／クリア処理として確認できるが、表示値を生成する処理とは区別する。
- `0x000D136A` は `0x0042158F` を読み、`0x001291BE` を呼んでstack上の64byte作業領域を作る。その後 `R13=0x0043E240` を設定し、条件分岐に応じて `0x0043E240 + index` へbyteを書き込む。関数内では `0x0043E00C + index` も参照する。各byteの製品上の意味はまだ確定していない。
- `0x001291BE`（`ram-dumps/0x129000-0x400.txt`、SHA `aebc5bd4e9de82afca2c0f217f6e933f19f04c8f`）は、`0x001F528C` の64byteを走査し、値が64未満なら `0x00428E95 + value * 0x0134` のbyteを作業領域へコピーし、それ以外は0を格納する。従って `0x0012921E` と `0x0012923E` はこの64件ループ中の `ADD #1,R6` であり、メーター値writer PCではない。
- `0x000D16A0`（`ram-dumps/0x0D16F0-0x300.txt`、SHA `7fbb099e84773a0dfe7356a46b4d8fcf9c271d59`）も `0x0042158F` を読む。値が64未満の場合、5回の算術右シフトで0または1を得てから32倍し、`R10` のoffsetを0または32にする。`R12=16` は後続の `0x0043E00C` 値との比較閾値として使われ、ループ回数ではない。ループ末尾 `0x000D1EBE`～`0x000D1EC8` ではR14を0～31で32回走査し、`R14 + R10` を対象indexとする。
- `0x000D16A0` の後段では `0x0043E240 + index` の値と `0x0043E282 + index` の値を加算し、符号・丸め補正後に2で割って `0x0043E282 + index` へ戻す処理がある（`0x000D1870`～`0x000D1884`）。従って、この経路では `0x0043E282` が `0x0043E240` 由来の値を平滑化する作業領域として使われることを命令列から確認できる。
- `0x000D16A0` 内の `0x0043E00C + index` は比較・条件判定に使われるが、全体の意味は未確定。
- 全体逆アセンブル `ram-dumps/0x00000000-0x160000.txt`（SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`、24,087,035 bytes）を全文検索したが、literal `0x00402DD8` の表記は見つからなかった。これは直接アドレス参照を確認できなかったという意味に限り、間接参照・別基点からのアクセス・別バージョンの存在までは否定しない。

### 現時点での修正結論

- **確認済み:** `0x000D1340` はメーターwriterではなく、`0x000D1280` から始まる関数のレジスタ復元命令。
- **確認済み:** `0x0012921E`／`0x0012923E` は `0x001291BE` 内の64件コピー・走査ループのindex increment。
- **確認済み:** `0x000D136A` と `0x000D16A0` は `0x0042158F` を参照し、`0x0043E240` を書く経路を持つ。`0x000D16A0` はoffset 0／32を選び、16件を処理する。
- **確認済み:** `0x000D16A0` の後段に `0x0043E240` と `0x0043E282` を使う平均化処理がある。
- **未確認:** `0x0043E240` の値が実際の音声サンプルピークなのか、演奏イベント／voice状態から作る表示量なのか。今回確認したコードは `0x00402DD8` を直接参照していない。
- **未確認:** 実機PLGのMELI戻り音声が上記の `0x0043E240` 更新に影響するか。PLG接続が存在することと、メーター配列の値源であることは別の命題として扱う。

従って、§3および§3.1の「`0x00402DD8` → `0x000D1340` → `0x0043E240`」という一本の経路図は、現時点の証拠では支持できない。native側の `meter_of(part, vel)` 式はnative再現実装の事実として残すが、Firmwareの実機経路を裏付ける証拠とは分ける。


### 3.3 ループ回数の追補訂正（2026-12-07）

直前の§3.2初稿では、`R12=16` をループ件数と誤読し「16件」と記したが、これは誤り。追加で `ram-dumps/0x0D1C00-0x300.txt`（SHA `67e9dc6396effeb1f31861faafeb4d6d1ee8bb91`）の末尾を確認した。

- `0x000D1EBE`: `ADD #1,R14`
- `0x000D1EC2`: `MOV #32,R2`
- `0x000D1EC4`: `CMP/GE R2,R3`
- `0x000D1EC8`: 32未満なら `0x000D1772` へ戻る

よって、`0x000D16A0` の主ループはR14=0～31の32回。R10は `0x0042158F` に基づく0／32のbank offsetで、実対象indexはR14+R10となる。R12=16はループ境界ではなく、`0x0043E00C` のbyte値と比較する閾値に使われる。§3.2の該当説明はこの追補で置き換える。


## 3.4 PLG PartAssignと本体表示配列の接続（追加確認）

全体逆アセンブルから、PLGスロットの割り当て情報を検査して `0x0043E240` の値へ反映する経路を確認した。これは「PLG音声のサンプルピークを測定している」証拠ではないが、**PLGスロット状態と本体のパート表示配列がFirmware内で接続されている**ことを示す。

### PLGスロットのPartAssign判定

- `doc/plg-protocol.md` の既存解析では、各スロットのPartAssign（SYS表の先頭値）を `0x0041F788 + slot * 0x0841 + 1` から参照すると整理している。3スロット分である。
- `0x000C0BDA` は入力パートindexが16以上なら0を返す。16未満なら3スロットを走査し、`0x0042104E + slot * 16 + 2` のstatus byteが1であり、かつ `0x0041F788 + slot * 0x0841 + 1` のbyteが入力パートindexと一致すると1を返す。
- 従って、`0x000C0BDA(part)` は、少なくともこの呼び出し文脈では「そのパートが有効なPLGスロットのPartAssign対象か」を判定するpredicateとして読める。3スロット・stride `0x0841`・PartAssignの対応は `doc/plg-protocol.md` と一致する。

### PLGスロット値からパート表示値への取得

- `0x000C0C18(part)` は同じ3スロットを走査する。各スロットのstatus byteが1で、PartAssignが入力パートと一致する場合、`0x0042104E + slot * 16 + 12` の16bit値を読み、最大値を保持する。
- 最後に `0x001294E8` を呼び、その最大値を入力値として返却byteを計算する。`0x001294E8` は `0x001F528C` のpart→voice index、`0x00428D64 + voice_index * 0x0134` のvoice record、`0x0012C7FC` の戻り値、voice record内byte `+0x12E`、およびRAM `0x004226BE` を使い、差分を0～128にclampした後、入力値と乗算して8bit右シフトする。voice fieldの製品上の意味は引き続き照合が必要。
- `0x000D16A0` の32パート処理は、各対象indexについて `0x000C0BDA` を呼ぶ。PLG割り当てに一致する分岐では `0x000C0C18` の戻り値を `0x0043E240 + index` に格納する。従って、PLG PartAssign情報から本体のパート表示配列 `0x0043E240` までのFirmware上の接続は確認できた。

### スロット値の時間減衰

- `0x000C3410` は引数ポインタに12を加え、その位置のwordを読み、非負なら8を引き、負値になった場合は0にする。
- `0x000C2808` の3スロット処理は、各スロットrecord `0x0042104E + slot * 16` に対して `0x000C3410` を呼ぶ。従って、record +12の16bit値は周期処理で8ずつ減衰する。
- `0x000C273A` 付近では3スロットそれぞれの `+12` wordを0に初期化する。`0x000C0C18` はこの値の最大を選んで表示値計算へ渡す。
- **追跡継続:** `0x000C0B96` が `0x0042104E + slot*16 + 12` へ非ゼロ値を書き込むwriterとして確認できた（詳細§3.6）。その入力値がnote velocityか別のevent intensityか、上位callerの引数契約は未確定。

### 判定

- **確認済み:** 有効なPLGスロットのPartAssignが、`0x000C0BDA` を通じて本体の32パート処理に参照される。
- **確認済み:** PLG割り当てパートでは、3スロットの `+12` wordの最大値を `0x001294E8` でvoice情報に応じて変換し、`0x0043E240 + index` に書く経路がある。
- **確認済み:** `+12` wordは3スロットごとに保持され、周期処理で8ずつ減衰する。
- **未確認:** この `+12` wordがPLGの実音声ピークなのか、ノート／voiceイベント由来の活動量なのか。非ゼロwriterを特定するまでは「PLG音声ピーク」と呼ばない。
- **重要:** これにより「PLGは本体LCDメーターと完全に無関係」という説明も不正確になる。PLG PartAssignから表示配列への接続はある。ただし、表示配列に入る値の物理的な意味（実音声振幅か活動量か）は未解決。


## 3.5 既存RAM snapshotとの照合

private-dataの256KiB snapshot 4点を `0x00400000` 基点で読み、3 slot recordと表示配列を照合した。SH-2のword読み出し順（big-endian）で `0x0042104E + slot*16 + 12` を評価。

| Snapshot | slot status（+2） | PartAssign（`0x0041F789 + slot*0x841`） | slot value（+12 word） |
|---|---:|---:|---:|
| `boot-check.bin` | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| `play1-check.bin` | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| `play2-check.bin` | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |
| `play3-check.bin` | 0 / 0 / 0 | 0 / 0 / 0 | 0 / 0 / 0 |

- 4 snapshotとも `0x0043E240` の64byteと `0x0043E282` の64byteは全て0。
- snapshotファイルサイズはいずれも262,144 bytes（0x40000）。`0x00400000` 基点で対象アドレスを範囲内照合した。
- **判定:** これらのsnapshotは3 slotがinactive／PartAssign未設定の状態であり、PLG slot +12値の非ゼロwriterや表示配列への反映を検証できない。「play」ファイル名だけでPLG演奏中の採取とみなさない。採取時の操作条件は未確認。
- snapshot SHA: `boot-check.bin` `cd6e0d5d4f9b13cea30b1578acd46aacd3bfff9a`; `play1-check.bin` `256fe95f7b287b55c2d0a3e2e48c0c487a96b89a`; `play2-check.bin` `5264208b6e7001fa0349166901faaa88d364bbc2`; `play3-check.bin` `95d796905c1965bd1623ddd905cea17230a5024a`.
- 次の実測は、PLG slot status=1かつPartAssignが非ゼロになる条件を作り、slot +12、`0x0043E240`、`0x0043E282` を同時採取する必要がある。


## 3.6 slot +12値の非ゼロwriterとイベント入力

全体逆アセンブル `0x00000000-0x160000.txt`（SHA `9286e2818a866fe1d2b27b58c2a677453c295d6a`）で、`0x000C0B96` がslot record +12の非ゼロwriterであることを確認した。

### writer `0x000C0B96`

- 入力はR4=part index、R5=byte値。R5をunsigned byteとしてR12へ取り込み、1bit左シフト（`R12 = R5 * 2`）。
- 3 slotを走査。各slotについてrecord `0x0042104E + slot*16` のstatus byte `+2` が1で、かつPartAssign `0x0041F788 + slot*0x0841 + 1` がR4と一致した場合、R12をrecord `+12` のwordへ書き込む。
- 従って、slot +12の値はwriter入力byteの2倍。入力byteの範囲・意味はcaller側の引数契約を確認する必要がある。

### 唯一確認できた直接caller `0x00132B48`

- 全体逆アセンブルで `0x000C0B96` の直接参照は `0x00132B48` の1箇所。
- このcallerはイベント処理コード内にあり、R14はイベント／descriptor pointer、R13はその処理関数の入力R6を保持する。呼び出し直前にR4へdescriptor byte `+0xEC` を読み、R5へR13（元のR6）をセットして `0x000C0B96` へtail-jumpする。
- この分岐はdescriptor byte `+0x132` が非ゼロである場合に実行される。直前に `0x000C4316` も呼ばれ、同じdescriptor part byte・別のevent引数を渡している。
- 同じコードクラスタの `0x00132B68` はMIDI CC番号64、66、84、120、123、124、125を分岐処理する。従ってこのクラスタは少なくともMIDIイベント／コントローラー処理を含む。
- **強い推定:** `0x000C0B96` のR5入力はPLG割り当てパートに関するMIDIイベント強度値で、note-on経路ならvelocityである可能性が高い。R5を2倍してslot +12へ保存し、その値を `0x000C3410` が8ずつ減衰させる構造は、イベント強度をpeak-hold風に保持する処理と整合する。
- **未確定:** `0x00132A14`／`0x00132A34` 側へ入る上位callerがR6へ渡す値の定義。これを確定するまでは「note velocity」と断定せず、「イベント入力値（velocity候補）」と記す。

### 更新後の値生成経路

```
MIDI／event handler (0x00132A34系)
  └─ descriptor +0xEC = part index
     input R6 = event value candidate
       ↓
0x000C0B96
  └─ PartAssign一致かつslot status=1のslot recordへ
     record +12 = input byte * 2
       ↓
0x000C3410 (periodic decay: -8, floor 0)
       ↓
0x000C0C18
  └─ 3 slotの+12最大値を選択
       ↓
0x001294E8 (voice record依存のscale)
       ↓
0x000D16A0
       ↓
0x0043E240 + part index
```

- **現時点の結論:** PLG割り当てパートの本体表示値は、PLGのMELI音声波形をCPUが直接ピーク測定したものと確認されたわけではない。むしろ、PartAssignに紐づくMIDI／event値をslot recordへ保存し、時間減衰・voice依存scaleを通して表示配列へ渡す経路が強く示された。
- **次の作業:** `0x00132A14`／`0x00132A34` の上位callerと関数引数を特定し、R6がnote velocityであることを確定する。あわせてdescriptor `0x0043FB00`／`0x0043FB28` の生成元と `+0x132` flagの意味を追う。


## 3.7 event入力R6の意味の絞り込み

`0x00132A14` から `0x00132A34` へ進む処理を追加確認した。

- `0x00132A14` はdescriptor pointerをR4で受け、R0をdescriptor `+36` へ保存し、RAM `0x004226BD` を0にして `0x00132A34` へ分岐する。
- `0x00132AA8` でR14=R4（descriptor pointer）、R13=R6、R12=R5を保存する。
- `0x00132AB6` はR13（元のR6）が0なら `0x00132B4E` へ抜け、slot +12 writerへ到達しない。非ゼロ値の場合のみ後続のnote/event処理へ進む。
- 同関数はR12（元のR5）とdescriptor `+15`／`+16` の範囲を比較し、対象範囲外を除外する。R5はnote number、R6はvelocityの組み合わせと整合する。
- `0x00132B42` でR4へdescriptor `+0xEC`（PartAssign対象part）を読み、R5へR13（元のR6）を設定し、`0x000C0B96` へtail-jumpする。
- 近接する `0x00132B68` はMIDI CC番号64／66／84／120／123／124／125を個別分岐している。従って `0x00132A34` 側はnote系イベント処理である可能性が高い。
- **強い推定:** R5=note number、R6=note velocity。velocity=0相当を除外し、非ゼロR6を2倍してPLG slot +12へ書き込むため、slot +12はPLG割り当てパートのnote velocity由来peak-hold値である可能性が高い。
- **未確定:** `0x00132A14`／`0x00132A34` の上位callerがR5/R6へ渡す値の厳密な定義。上位callerとdescriptor生成元を特定するまでは「note velocity由来」と確定表現にしない。


## 3.8 event handler内のdescriptor判定とslot writer到達条件（2026-12-07追加照合）

private-dataの固定長チャンク `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`（blob SHA `436c6e5362f8f020417e1376afea522169ad33d3`）から、`0x00132A14`～`0x00132B5E` の命令列を連続範囲で再確認した。

### 命令列で確認できたこと

- `0x00132A14` はR4のdescriptor pointerを使い、まずdescriptor `+36` にR0を書き、RAM `0x004226BD` を0にして `0x00132A34` へ進む入口である。
- `0x00132A34` はdescriptor `+0x2E` が0なら終了する。descriptor `+7` が非ゼロの場合は別処理 `0x00132680` へ分岐する。
- 通常側ではdescriptor `+5` が1かどうかで処理先を分ける。値が1でない場合は `0x00133BB6` へ分岐し、1の場合は `0x0043FB00` に小さな作業descriptorを初期化して `0x001330EC` へ渡す。
- 後続のnote/event処理では、入力R5をdescriptor `+0x0F`／`+0x10` の範囲と比較し、入力R6が0ならslot +12 writerへ進まない。
- 条件を通過すると、`0x0043FB28` にR5（note number候補）とR6（event intensity候補）を格納し、descriptor `+7` や `+5` に応じた処理を呼び出す。
- descriptor `+0x132` が非ゼロの場合に限り、descriptor `+0xEC` をpart indexとしてR4へ、元のR6をR5へ渡し、`0x000C0B96` へtail-jumpする。
- したがって、`0x000C0B96` の呼び出し条件は単なるMIDIイベント一般ではなく、descriptorの有効状態、note範囲、非ゼロevent値、PartAssign対象part、slot status、および `+0x132` flagに依存する。

### 現時点の解釈と未確定点

- **強い推定:** R5はnote number、R6はnote velocityまたは同種のevent intensity。R6=0を除外し、note範囲を検査してからslot値へ保存する構造と整合する。
- **確認済み:** `0x000C0B96` に渡るbyteはR6由来であり、writer内で2倍されslot record `+12` wordへ保存される。
- **未確定:** `0x00132A14`／`0x00132A34` の上位callerがR5/R6へ設定する値の契約、descriptor `+0x132` の製品上の意味、descriptorを生成・登録する全経路。
- **注意:** `0x0043FB00`／`0x0043FB28` はこの処理内で使われる作業領域として確認した。これらの存在だけで、全descriptor tableの構造や動的dispatchの全体像が確定したとはしない。

### 次の確認

1. `0x00132A14` の上位caller／関数ポインタ登録元を特定し、R5/R6の設定箇所を追う。
2. descriptor `+0x132` のwriterを全件追い、PLG slotに限定される条件を確認する。
3. descriptor `+0xEC` の生成元とPartAssign値の変換有無を照合する。
4. 実機または条件を記録したRAM traceで、slot status=1・PartAssign一致時のslot +12と `0x0043E240` の時間変化を同時確認する。



## 3.9 周辺イベントhandlerとdescriptor entryの再照合（2026-12-07）

同じprivate-data chunk `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt` を前後へ広げ、`0x00132A14` の入口と周辺のイベント処理を照合した。

- `0x00132A14` の命令はR4をdescriptor pointerとして `descriptor+36` にR0を書き込む。その後 `0x004226BD` を0にして `0x00132A34` へ進む。現時点で、この関数入口に対する上位callerやR5/R6のセット箇所は当該chunk内では特定できていない。
- `0x00132A34` から続く処理はdescriptor byte `+0x2E` を有効判定に使い、`+7`、`+5` の状態で別処理へ振り分ける。したがって、この関数は任意のdescriptorを無条件にslot writerへ送るものではない。
- `0x00132AB6` で保存済み入力R6が0ならnote/event処理を通らず、`0x00132AC4`～`0x00132AEC` では入力R5をdescriptorのbyte `+15`／`+16` と比較する。
- 条件通過後、`0x0043FB28` に入力R5/R6を含む作業情報を書き、descriptor状態に応じて `0x001322CC`、`0x001339E4`、`0x00132C04` を呼び分ける。その後descriptor `+0x132` が非ゼロの場合だけ `0x000C0B96` へ到達する。
- `0x00132B68` 以降は別のevent/CC dispatchで、入力値64、66、84、120、123、124、125を個別分岐し、`0x001341EC`、`0x001340BC`、`0x00133DDE`、`0x0013227A` などへ振り分ける。これは周辺コードがMIDI controller系イベントも扱うことを示すが、`0x00132A34` のR6の厳密な意味を単独で証明するものではない。
- **未解決:** `0x00132A14` の関数ポインタ登録元／caller、R5/R6の上位設定、descriptor `+0x132` の全writerと意味、descriptor `+0xEC` の初期化元。

**更新した判断:** R5=note number、R6=velocityは引き続き強い推定。周辺にCC dispatchがあることを理由にR6の意味をvelocityと断定しない。次はdescriptor entryの登録・生成経路を追い、入力レジスタの設定元を確定する。


## 3.10 descriptor child-listの登録・解除経路（2026-12-07追加照合）

隣接ROM chunk `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`（blob SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）で、descriptor list操作helperとそのcallerを確認した。

- `0x0012F5A0` はR4=list header、R5=node pointerを受け、node `+32` にheader pointer、node `+36` に旧headを保存し、header `+0xF0` を新nodeへ更新する。header `+0xF4` はtail側の管理にも使われる。
- `0x0012F5BC` はnodeの `+36` linkをたどって対象nodeをunlinkし、必要に応じてheader `+0xF0`／`+0xF4` を更新する。
- `0x0012ED20` 付近は `0x00424364` を基点に `0x94` byte strideのnode領域を選び、初期化helper `0x0012F436` を呼んだ後、`0x0012F5A0` でR10が指すheaderへ登録する。登録件数は入力R14に従って反復する。
- `0x0012ED88` 付近は `0x0012F5FC`／`0x0012F61C` の状態解除helperを呼び、`0x0012F5BC` でnodeをlistから外す。
- 既に確認した `0x00132A52` はdescriptor `+7` が非ゼロの場合に `0x00133BB6` へ分岐する。
- `0x00133BB6` はR4をlist headerとして `+0xF0` からnodeを取得し、node `+0x36` のlinkをたどる。node側の `+0x81`、`+0x87`、`+0x88)、親側の `+0xD9) などを照合して分岐する。

### この解析から言える範囲

- **確認済み:** Firmwareには `+0xF0` head／`+0xF4` tail、node `+0x20` owner、node `+0x24` nextを使うlinked-list登録・解除機構がある。pool nodeのstrideは `0x94`。
- **確認済み:** `0x00133BB6` は `0x00132A34` から呼ばれるlist traversal helperであり、descriptor `+7` の非ゼロ分岐に関係する。
- **未確定:** このnode poolがnote handler descriptorそのものか、`0x00132A14` のR5/R6契約やdescriptor `+0x132` とどう結び付くか。現段階で `0x94)-stride nodeと `0x132) offset parent descriptorを同一構造体とみなさない。
- **未確定:** `0x0012ED20` の全callerとR10が指すlist headerの実体・生成元。

次は `0x0012ED20` のcaller／引数を上流へ追い、list headerの生成元を特定する。同時に `0x0012F436` の初期化範囲を調べ、node fieldと `0x00133BB6` の比較fieldを対応付ける。


## 3.11 node pool確保処理と初期化helperの役割を分離（2026-12-07追加照合）

同じROM chunk `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`（blob SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）の `0x0012ECE0`～`0x0012EDDE`、`0x0012F32C`～`0x0012F450` を再確認した。前節の「`0x0012ED20`付近」は関数入口ではなく、`0x0012ECE0`から始まる登録処理の途中である。

### 確認できた処理

- `0x0012ECE0` はR4をlist header候補としてR10に保持し、R5/R6をstackへ退避する。
- `0x0012ECAA` は `0x0043EABA` のindexを取得・更新するring/index管理処理で、上限 `0x80` を超えると0へ戻す。
- 登録ループでは `0x0012EC80` からpool indexを得て、stride `0x94` を乗算し、base `0x00424364` に加えてnode pointerを作る。
- そのnode pointerを `0x0012F436` に渡した後、R10をheaderとして `0x0012F5A0` に渡し、nodeをlistへ登録する。loop counter R11を増やし、R14との比較で反復する。
- よってnode poolは最大index 0x7Fの範囲を持つように見えるが、実際の有効node数・同時登録上限・再利用条件は別途確認が必要。
- `0x0012F436` はnode全体を初期化する関数ではない。node+0x7Fのbyteからbit 7を落とし、node byte0を引数に `0x0012E314` へtail-jumpする短いhelperである。
- `0x0012F32C`～`0x0012F38C` は別のnode状態設定経路で、node byte0やbyte +0x7Fを操作し、`0x0012E230`／`0x0012E314` へ処理を渡す。従って「node初期化」は複数helperに分散しており、`0x0012F436` 単体で全fieldを初期化すると解釈してはならない。
- `0x0012ED88` はnodeを受け、`0x0012F5FC`／`0x0012F61C` で状態解除を行い、`0x0012F5BC` でunlinkする。その後node byte0を使って `0x0012EC5C` を呼び、node内のbyte領域（+0x80以降や+0x7A周辺）を初期値へ戻す処理が続く。

### 現時点の結論と留保

- **確認済み:** 登録処理の実体は `0x0012ECE0` 起点。node pool baseは `0x00424364`、strideは `0x94`、index管理に `0x0043EABA` を使う。
- **確認済み:** `0x0012F436` はnode全体の初期化ではなく、flag bit操作と `0x0012E314` への委譲。
- **未確定:** `0x0012ECE0` の上位caller、R4/R5/R6の呼出し契約、R10 headerの実体・生成元、登録件数R14の由来。
- **未確定:** pool nodeの各fieldと `0x00133BB6` の比較fieldの完全対応、およびこのnode poolがPLG note handler descriptorにどう結び付くか。

次は `0x0012ECE0` の参照元と、`0x0012E314`／`0x0012E230` のnode field操作を追い、headerの生成元・node状態fieldを特定する。


## 3.12 node pool管理の再解釈と前節の訂正（2026-12-07）

前節§3.11のnode pool管理について、`0x0012ECAA`／`0x0012EC80`／`0x0012EC5C` の実命令を再照合した。前節にある「`0x0012ECAA` がpool indexを取得し、`0x0012EC80` がindexを読み取る」という説明は不正確なので、以下に訂正する。

### free-index ringの構造

- `0x0012ECE0` はR4をlist headerとしてR10に保持し、R5をnode pointer出力先としてstackへ保存、R6を要求node数としてstackへ保存する。
- `0x0012ECAA` はpool indexを直接返す関数ではない。RAM `0x0043EABA`（cursor）と `0x0043EABC`（count）を読み、cursor/countの差を計算する。差が負になる周回条件では `0x81` を加える。呼出側は戻り値と要求数R14を比較し、必要数を確保できるか判定する。
- `0x0012EC80` はfree-index ringから1件取り出す。cursor `0x0043EABA` を使い、`0x0043E9B8 + cursor*2` のwordをR6へ読み出す。そのentryを `0xFFFE` に置き換えて使用済み扱いとし、cursorを進める（0x80境界でwrap）。従ってnode pool indexそのものはfree-index ring内に格納されている。
- `0x0012EC5C` は解放側のfree-index ring追加処理。count `0x0043EABC` をindexとして `0x0043E9B8 + count*2` にR4を格納し、countを進める。0x80境界を超えると0へ戻す。
- `0x0012ECE0` のloopでは `0x0012EC80` が返したpool indexに `0x94` を乗算し、base `0x00424364` を加えてnode addressを作る。これを呼出側出力配列（R5由来、loop内R12）へ格納し、`0x0012F436` とlist登録 `0x0012F5A0` を実行する。
- 従って `0x0043E9B8` はfree-index ringのentry配列、`0x0043EABA` は取り出しcursor、`0x0043EABC` は追加側countと解釈できる。queueの初期化状態や同時使用時の排他制御は未確認。

### node flag helperの実体

- `0x0012F32C` はnode byte0を引数として保持し、node+`0x7F` のbit 0をsetしてから `0x0012E230` へtail-jumpする。
- `0x0012F436` はnode+`0x7F` のbit 0をclearしてから、node byte0を引数に `0x0012E314` へtail-jumpする。
- `0x0012E230` はR4の値を上位nibble／下位nibbleに分け、`0x0043E9A4` のword群と `0x001F4F38` のbit mask tableを使って該当bitをOR-setする。
- `0x0012E314` は `0x001F4F58` のpointer tableからR4 indexのentryを選び、entry+`0x12` のwordの下位byteを保持しつつ `0xF000` をORして書き戻す。
- 以上から、`0x0012F32C`／`0x0012F436` は単なるnode初期化ではなく、node内flagと、node byte0をkeyとする別管理領域の状態を対にして切り替えるhelper群と考えられる。ただし、bit 0の製品上の意味、`0xE230`／`0xE314` が操作する管理領域の意味、node byte0が何のIDかは未確定。
- `0x0012F354` 以降の `0x0012F35?` helperはnode+`0x28`へpointerを保存し、node byte0や関連recordを使って `0x0012A8E8`／`0x0012DE48` 等を呼ぶ。さらに `0x0012F32C` または `0x0012E314` へ分岐するため、node構築処理は複数段階に分かれる。

### 引数契約の修正

- **確認済み:** `0x0012ECE0` のR4=list header、R5=確保node pointerの出力先、R6=要求node数。関数内でR5/R6をstackへ保存し、R10にR4を保持する。
- **確認済み:** `0x0012ECE0` はfree-index ringの空き数を先に確認し、足りる場合に要求数分のnodeを確保して登録する。
- **未確定:** `0x0012ECE0` の上位caller、出力node pointer配列の利用者、list headerの生成元、node byte0のID体系、flagの意味。


## 3.13 node構築時のrecord初期値生成（2026-12-07追加照合）

node関連helperの呼出先 `0x0012DE48` を追加確認した。

- `0x0012F354` 付近のnode構築経路は、node+0x28へR5由来pointerを保存し、node+0x02へ0、node+0x01へ2を設定する。その後、nodeと関連recordを使って `0x0012A8E8`、`0x0012DE48` を呼ぶ。
- `0x0012DE48` はR4をkey/indexとして保持し、`0x001F4F58` のpointer tableから対応record pointerを得る。そのrecordへ複数wordを書き込む。
- recordの+0、+2、+4、+6、+8、+10、+12、+14、+16等のwordを、RAM `0x0043E95C`～`0x0043E98A`、`0x001F4DB8`、`0x001F4E38` 等のtable/状態値を組み合わせて生成している。
- 特にrecord+`0x12` ではなく、ここで確認した `0xDE48` の書き込み先はrecord baseから+0～+0x10の複数offsetである。一方、`0x0012E314` が操作するrecord+`0x12` wordとは別のフィールドなので混同しない。
- `0x0012DE48` は単純なflag setではなく、現在の機器状態・設定値からrecord内の複数wordを組み立てる初期化／再構成処理とみられる。各wordの意味は未確定。
- `0x0012A8E8` はnode pointerを受け、`0x0012B0A4`、`0x0012AA80`、`0x0012B72C`、`0x0012AD20`、`0x0012A964`、`0x0012ABC8`、`0x0012ADD0`、`0x0012AE80` 等を順に呼ぶ複合処理。nodeの付随情報構築に関与するが、各fieldの対応は未調査。
- **未確定:** `0x001F4F58` pointer tableの各indexと実体recordの対応、`0xDE48` が書くwordの意味、node byte0のID体系、`0x0012A8E8` のnode field map。

この結果から、node pool entryは単にlist linkを持つだけではなく、node byte0をkeyにしたrecord群の初期化・状態同期と結び付いている可能性が高い。ただし、PLG note handler descriptorとの同一性はまだ示せない。


## 3.14 node構築helperの実処理とdescriptor参照（2026-12-07追加解析）

RAM dumpの 0x128000-0x12BFFF 範囲を再照合し、0x0012A8E8 の呼出順と一部helperのデータフローを確認した。

### 0x0012A8E8 の引数・呼出順

- **確認済み:** R4=node pointer、R5/R6は別入力pointerまたは値として保持される。関数内でR14=node、R13=元R5、R12=元R6に退避。
- 呼出順は 0x0012B0A4 → 0x0012AA80 → 0x0012B72C → 0x0012AD20 → 0x0012A964 → 0x0012ABC8 → 0x0012ADD0 → 0x0012AE80 → 0x0012AC98 → 0x0012AED0 → 0x0012C360 → 0x0012AF96 → 0x0012AFCE。
- 最後にnode+0x77のbyteから 0xFF - 2*value を計算してnode+0x73へbyte storeし、node+0x0E wordを0にする。
- この関数は単一のfield初期化ではなく、node・参照先descriptor・複数のglobal work areaを順に同期させる初期構築処理。

### descriptor byte列のglobal work areaへの展開

0x0012A964 は入力R5から +0x24 のpointerを読み、その参照先のbyte列を複数のglobalへ転送する。

- 参照先 +4 → 0x0043E986
- +8 → 0x0043E987
- +12 → 0x0043E973
- +9..+11 を24-bit値として合成 → 0x0043E974
- +13..+15 を同様に合成 → ローカルR12（後続処理で利用）
- +5..+7 を合成 → ローカルR5（後続処理で利用）
- 0x0043E987のbit7や入力R4の状態に応じて境界・差分を計算し、最終的に0x0043E974、0x0043E97C、0x0043E978を更新する。
- **未確定:** これらの24-bit値がアドレス・範囲・時間/周波数パラメータのどれに該当するか。ここでは数値の組み立てと転送先のみを確定事項とする。

### 0x0012AA80 のnode+0x10生成

- node+0x20から得た関連pointerをR11に保持し、元R6が指す構造体のbyte+1をnode+0x03へコピー。
- 元R6側のbyte+6、参照先構造体のbyte+1/+2、node側のbyte+2、node+0x20先のbyte+0x1A、byte+0x1Bまたは+0x1C等を組み合わせて演算。
- 追加でglobal 0x004226CC、table 0x001E696B、node+0x20先のbyte+0x3A以降を参照する分岐がある。
- 生成値をnode+0x10 wordへ保存する。処理中に符号・範囲補正を行う。
- **確認できたこと:** node+0x10は単純な固定初期値ではなく、関連構造体・global状態・tableを合成した計算値。
- **未確定:** 各入力byteの製品上の意味と単位。

### 0x0012B0A4 のdescriptor+0xEC照合

- node+0x20先のdescriptor byte+0xECを読み、0x0012B0FAで識別値へ変換。
- 変換helperはRAM 0x00410F61のbyte+0x0C、+0x2E、+0x50、+0x72と入力値を比較し、一致した場合にそれぞれ0x10、0x12、0x14、0x16を返す。
- 追加条件では0x004226A4のword状態、0x00410F24のbyte+0x1A/+0x1Bを参照し、0x30、0x40、または0を返す経路がある。
- 変換結果をnode+0x7Eへ格納し、node byte0の値域に応じて0x0043E998／0x0043E99A／0x0043E99Cを参照する別処理へ分岐する。
- **未確定:** この識別値が機器種別、音源/ポート種別、処理モードのどれを表すか。descriptor+0xECとPartAssignの直接対応も未確認。

### 0x0012B72C のtable参照

- node+0x20先のdescriptor byte+3をindexとして、0x001E6A10、0x001E6A90、0x001E6B10の各byte tableを参照。
- 得られた値をnode+0x68、node+0x70へ格納し、3つ目のtable値を戻り値として返す。
- node+0x02、global 0x004226BC、descriptor byte+1が一定範囲かどうかでtable参照経路とdefault値（node+0x68=14、node+0x70=1、戻り値=0）を切り替える。
- **確認できたこと:** descriptor byte+3は少なくとも3つのindex tableを引くkeyとして使われる。
- **未確定:** 各tableのエントリ値が示す実機パラメータと、node+0x68/+0x70の意味。

### 追加で確認した補助処理

- 0x0012ABC8は関連pointer側のbyteをnode+0x78へ写し、descriptor/設定値とtable計算を用いてnode+0x76、node+0x77等を更新する。
- 0x0012AB70以降ではnode+0x10、node+0x16、node+0x38、node+0x3Cなどの計算結果を使い、0x0043E9A0、0x0043E9A2、0x0043E96C等のglobal work areaを更新する。
- 0x0012B72Cはnode+0x68/+0x70の値設定、0x0012A964はdescriptor byte列からglobal work areaへの転送、0x0012AA80はnode+0x10の計算、という役割分担が見える。

### 現時点の結論と留保

- **確認済み:** 0x0012A8E8はnode構築時にdescriptor由来データを複数global work areaへ展開し、node内の複数fieldを計算・初期化する複合処理。
- **確認済み:** descriptor+0xECは識別処理に使われ、descriptor+3は複数tableのindexとして使われる。
- **強い推定:** nodeは音源/ポート設定を反映した実行時状態recordであり、単なるlist管理nodeではない。
- **未確定:** 各fieldの製品上の名称・単位、node byte0のID体系、descriptorとPLG note handler descriptorの同一性、PartAssignとの対応。


## 3.15 node構築helperの追加field map（2026-12-07追加解析）

0x0012A8E8本体のcall siteを再確認し、各helperへ渡るR4/R5/R6とnodeへの書込offsetを整理した。R4はnode pointer。R5/R6はnode構築元の関連構造体pointerとして各helperへ引き継がれるが、正式な構造体型名は未確定。

### call siteで確認した順序

0x0012A8E8は以下の順でhelperを呼ぶ。

1. 0x0012B0A4(R4=node)
2. 0x0012AA80(R4=node, R5=source R5, R6=source R6)
3. 0x0012B72C(R4=node, R5=source R5)
4. 0x0012AD20(R4=node, R5=source R5)
5. 0x0012A964(R4=source R5, R5=source R6)
6. 0x0012ABC8(R4=node, R5=source R5, R6=source R6)
7. 0x0012ADD0(R4=node, R5=source R5, R6=source R6)
8. 0x0012AE80(R4=node, R5=source R5)
9. 0x0012AC98(R4=node, R5=source R5, R6=source R6)
10. 0x0012AED0(R4=node, R5=source R5, R6=source R6)
11. 0x0012C360(R4=node)
12. 0x0012AF96(R4=node)
13. 0x0012AFCE(R4=node)

### 0x0012AD20 — node+0x4C/+0x0A/+0x6Bとglobal状態

- R4=node、R5=source R5。
- source R5+8のbyteを条件判定し、0の場合はnode+0x4C wordを0、global 0x0043E96Eを0にする経路。
- それ以外では0x0012B06Cの戻り値を0x7FFFでmaskしてnode+0x4C wordへ格納し、global 0x0043E96Eへbyte書込。
- source R5+7のbyteをnode+0x6Bへ格納。値が2以上ならnode+0x0Aを4、そうでなければ0にする。
- source R5+7をindexとしてtable 0x001E69EBを引き、そのbyteをglobal 0x0043E961へ格納。
- さらに0x00127C76、0x00129CB0、0x0012A0FCへnode/source pointerを渡す。
- **未確定:** node+0x4Cの値の単位、+0x0Aの状態コードの意味、+0x6B/tableの製品上の分類。

### 0x0012ABC8 — node+0x78/+0x76/+0x77/+0x72/+0x75

- source R6+0x24のpointer先にある先頭byteをnode+0x78へコピー。
- node+0x20が指す関連構造体の+0xF8からpointerを得て、その+1 byteとsource R5+0x39 byteを掛け合わせ、0x0014523Cで変換。
- node状態に応じて0x0012C1C0を呼び、source R6+8のbyteを加算する経路がある。値は0～0x80にclamp。
- その値をnode+0x76へ格納。0x00128DA0の戻り値をnode+0x77へ格納。
- node+0x72を0にし、0x0012A404の戻り値をglobal 0x0043E96Aとnode+0x75へ反映。
- **確認済み:** +0x76は上限0x80の範囲値、+0x77は別helperの戻り値、+0x75はglobal 0x0043E96Aと同期するbyte。
- **未確定:** 各値の物理単位・音源パラメータ名。

### 0x0012ADD0 — node+0x6Dとglobal 0x0043E988/0x0043E98A

- source R5+0x45のbyteとsource R6+1のbyteを読み、source R5+0x44のbyteを係数にして積算・符号補正し、node+0x6Dへbyte store。
- node+4が非zeroで、node+0x8Cがzeroの場合は0x001273FEへ分岐する。
- それ以外はsource R5+0x4B/+0x4Cから127 - valueを計算してglobal 0x0043E988/0x0043E98Aへ格納。
- 2つのglobal値を比較し、条件によりnode+0x72へ0xFFを設定。
- node+2の状態に応じて0x00126FD0または0x00127054へtail-jump。
- **未確定:** node+0x6Dの演算値の単位、+0x72=0xFFの製品上の意味、global値の信号上の意味。

### 0x0012AE80 — node+0x0E/+0x72

- source R5+0x46のbyteを読む。
- 値が非負扱いの範囲ならtable 0x001E69F0をword index参照し、node+0x0Eへ格納。node+0x72を1にする。
- それ以外はnode+0x0Eを0にする。
- 有効値の場合はnode byte0をR4として0x0012C4C4へtail-jump。
- **確認済み:** node+0x0Eはsource R5+0x46とtable 0x001E69F0で決まるword。node+0x72は有効table値の経路で1に設定される。
- **未確定:** table値の意味とnode+0x0Eの単位。

### 0x0012AC98 — node+0x18/+0x1A/+0x54

- source R5+0x23をindex候補として読み、node+2の状態によって0x00127FA4を通す経路を選ぶ。
- table 0x001E5B58からwordを取得し、0x0012C1E4の戻り値、source R6+4のwordを加算。負値を0、上限を0x0FFFにclampしてnode+0x18へword store。
- 0x0012887Aの処理後、node+0x1A wordを加算し、node+0x54 byteへ0xF0を書き込む。
- 0x00127E08を呼び、node+0x54へ0xC1を書き込み、0x0012806Aへtail-jump。
- **未確定:** +0x18の計算値の単位、+0x1Aの元の意味、+0x54の状態遷移コード。

### 0x0012AED0 — node+0x7B/+0x7C/+0x7D/+0x52

- node+2やnode+0x2C先構造体のbyte+4を条件にnode+0x7Bを設定。
- node+0x7Bが有効になる場合、0x0012B06Cの戻り値とtable 0x001E6B90を使ってnode+0x7D等を生成する経路、またはsource R5+0x43とtable 0x001E68EB/0x001E68DCを使う経路へ分岐。
- node+0x7Cを0～0x7Fへclampして格納し、0x0012B794を呼ぶ。
- 戻り値をnode+0x52 wordとglobal 0x0043E984へ格納。
- **未確定:** +0x7B～+0x7Dの分類・値域の製品上の意味、+0x52の単位。

### まとめ

- **確認済み:** node構築ではsource descriptor/設定構造体から複数の計算値を生成し、nodeの+0x0A、+0x0E、+0x18、+0x1A、+0x4C、+0x52、+0x54、+0x6B、+0x6D、+0x72、+0x75～+0x78、+0x7B～+0x7D等へ書き込む。
- **強い推定:** nodeは音源/ポート等の構成を反映した実行時パラメータ集合であり、list linkだけを持つ管理nodeではない。
- **留保:** field offsetから製品上の意味を命名するのはまだ早い。PLG note handler descriptorとの同一性、PartAssignとの直接対応も引き続き未確定。


## §3.16 node構築後半の設定変換処理（追加調査）

対象: RAM/ROM disassembly chunks `0x124000-0x127FFF`、`0x128000-0x12BFFF`、`0x12C000-0x12FFFF`。

### `0x0012C360`

- `0x0012A8E8` からR4=node pointerで呼ばれる。
- node+32の参照先構造体をR13として扱い、offset `+17`～`+20` のbyteを読み出す。
- 条件に応じて参照先をnode descriptor側（R4+44またはR4+48のpointer先）へ切替え、offset `+5/+6/+7` のbyteを使った積算・8bitスケーリングを行う。
- `0x001F2198` のbyte table、`0x001B99B8` のbyte tableを参照し、複数の結果を `0x0043E966`～`0x0043E969` に書き込む。
- 最初に `0x0043E967` をtable値+24（上限255）で更新する。
- **確認済み:** node descriptorの複数byteとglobal tableを用いて、4つの連続global byte work areaを更新する。
- **未確定:** 各byteの製品上の意味、table値の意味、mode条件の意味。

### `0x0012AF96` / `0x0012AFCE`

- `0x0012AF96`: descriptor/node側のbyte `+2` が非zeroなら `0x001286B6` へtail-jump。zeroの場合はnode参照先のbyte `+106/+107/+110/+111` を読み、`0x0012C110` へR4～R7相当の値を渡す。
- `0x0012AFCE`: byte `+2` が1の場合、R4+48のpointerを選択し、それ以外はR4+40のpointerを選択。選択先byte `+80` と、node参照先byte `+120` 等を組み合わせて値を算出し、範囲制限・mask処理後に `0x0043E99E` へword storeする。
- **確認済み:** descriptor byte `+2` が処理経路と参照pointerの選択に関与し、`0x0043E99E` にnode設定由来のword値が書かれる。
- **未確定:** `0x001286B6`／`0x0012C110` の製品上の役割、`0x0043E99E` の単位・用途。

### `0x00126FD0` / `0x00127054`

- `0x00126FD0` はnode descriptorのbyte `+71`～`+74` を個別の変換関数（`0x00127288`、`0x001272F4`、`0x00127338`、`0x00127384`）へ渡す。
- 結果をnode+108、node+110、node+111、node+113等、およびglobal `0x0043E96F`、`0x0043E972`、`0x0043E989`、`0x0043E970`へ保存する。byte値が上限域にある場合はnode+113相当のglobal byteを0にする分岐がある。
- `0x00127054` は同じ4系統の設定値を扱い、特定modeでは関連descriptor（R4+44側）のbyte `+13/+14/+15` を加算して0～127へclampしてから変換関数へ渡す。
- **確認済み:** 4つの設定byteが独立に変換され、node fieldとglobal work areaの双方へ反映される。mode条件で参照元・補正値が切り替わる。
- **未確定:** 4設定の機能名・単位、変換関数の係数テーブルの意味。

### `0x001273FE`

- node descriptor byte `+76)、`+75)、`+72)、`+73)等を参照し、global `0x0043E988`／`0x0043E98A`、`0x0043E96F`／`0x0043E972)、node+108等を更新する。
- `0x001E5554` のword table、`0x00127288`／`0x001272F4`／`0x00127338`、`0x00127594`／`0x001275C4`／`0x001275E6` を組み合わせる。分岐によりglobal値をzero化する経路もある。
- **確認済み:** node descriptorの複数設定byteとtable値から、複数のglobal work areaおよびnode内byteを再計算する。
- **未確定:** 個々の設定の意味・単位、table `0x001E5554` の意味、node+75～+76の製品上の名称。

### §3.16時点の結論

- **確認済み:** `0x0012A8E8` のhelper列後半は、node参照先の設定byteを読み、table変換・clamp・mode依存補正を行ってnode fieldと複数global work areaを同期更新する。
- **強い推定:** nodeは音源／ポート等の設定を実行時に利用可能な値へ展開した構造体であり、global work areaはその計算・後続処理の共有領域。
- **未確定:** 各fieldの機能名と単位、PLG note handler descriptorとの同一性、PartAssignとの直接対応。


## §3.17 設定値変換関数とnode補助演算（追加調査）

対象: `0x00127288`、`0x001272F4`、`0x00127338`、`0x00127384`、`0x00127594`、`0x001275C4`、`0x001275E6`。

### 4系統の変換関数

- `0x00127288`: R4=node pointer、R5=入力byte。node+32の参照先descriptor byte `+26` を読み、64を基準にした符号付き差分を計算。差分が負側の場合は入力値との差分／2を作り、`0x001E54A4` byte tableを参照して上限を判定する。結果を0～63相当へ制限し、最後に2倍してreturn。
- `0x001272F4`: R4=node pointer、R5=入力値。node+32のdescriptor byte `+26`、node byte `+109` を使う。64基準の差分を符号付きで扱い、負側では差分の1/4相当+2を計算して入力値に対する上限候補とし、node+109の補正を加える。1～63へ制限し2倍してreturn。
- `0x00127338`: descriptor byte `+27` とnode+109を使う。descriptor値が64以上の場合は差分に112を乗算し、word上位byte相当を取り出す。入力値との差を求め、node+109を加算して0～63へclampし、2倍してreturn。
- `0x00127384`: descriptor byte `+28`、node+112、table `0x001E54E4`を参照。入力R5とtable値を比較し、範囲内ならtable byteを採用、範囲外なら入力値を保持する分岐を持つ。node+109を加算して1～63へclampし、2倍してreturn。
- **確認済み:** 4関数はいずれもdescriptorのbyte設定を参照し、node側の補正byteやtableを使って入力値を制限・補正し、偶数値（2倍値）をreturnする。
- **強い推定:** これらは4つの独立した制御パラメータの範囲／カーブ変換関数。ただし機能名（音量、パン、フィルター等）は未確定。

### 共通補助関数

- `0x00127594`: R4/R5のbyte差を計算し負値は0に丸める。差分を16bit上位側へ移し、R6をindexとしてtable `0x001E5554` のwordを取得。取得値と差分をR1/R0として `0x0014523C` を呼び、return値を0xFFFF以下にclampする。**確認済み:** table係数と差分を使う共通変換／補間処理。
- `0x001275C4`: node+120へR5を加算。さらにR5を2倍しnode+117のbyteを加えて0xFF以下へclampし、node+117へ保存。**確認済み:** node内2つのbyte accumulatorを更新する処理。
- `0x001275E6`: R4+R5を計算し、127を上限にした補数（127 - min(R4+R5,127)）をreturn。**確認済み:** 0～127範囲の反転・残量計算。

### 解釈上の注意

- 4関数のreturn値が2倍されていることは命令列から確認できるが、単位やMIDI値との対応は未確定。
- `0x001E54A4`、`0x001E54E4`、`0x001E5554` のtable名・役割は未確定。
- node+109／+112の製品上の意味、4系統のパラメータの機能名は未確定。
- **結論:** node構築時の設定変換は、単純なlinear scalingだけでなく、符号付き差分、lookup table、補正byte、範囲clampを組み合わせている。


## §3.18 固定小数点除算とglobal work areaのrecord反映（追加調査）

### `0x00127594` と `0x0014523C` の演算関係

- `0x00127594` はR4/R5をbyteとしてzero-extendし、`max(R4-R5, 0)` を作る。差分を16bit左シフトし、32bitの分子としてR1へ渡す。
- R6をbyte indexとして `0x001E5554 + 2*R6` からword係数を取得し、zero-extendしてR0へ置く。
- `0x0014523C` を呼び、戻り値をR0で受ける。`0x0014523C` は `DIV0S`／`DIV1` の反復による32bit unsigned integer division routineで、R1の分子をR0の除数で割り、商をR0へ返す。`0x00127594` は結果を `0xFFFF` 以下へclampする。
- したがって式は `min(0xFFFF, (max(R4-R5,0) * 0x10000) / table_word[R6])`。table wordが0の場合、除算routineは `0x0043DAC4` に `0x0000044E` を書き、0を返す経路を持つ。
- **確認済み:** これは補間関数ではなく、table wordを除数とする16.16固定小数点比率計算。前節の「共通変換／補間処理」は「固定小数点除算による比率変換」へ訂正する。
- **未確定:** `0x001E5554` の係数値・並び・製品上の意味、R4/R5の呼出元での意味。

### global work areaの読み出し側

- `0x0012DE82` 付近のrecord再構成経路は、global `0x0043E99E` をwordで読み、`0x8000` をORして対象recordの+4へ保存する。続いて `0x0043E95C`、`0x0043E963` 等を使ってrecord+8/+10を生成する。
- 同経路はglobal `0x0043E96F` と `0x0043E970` を組み合わせ、table `0x001F4DB8` を介したword値をrecord+12へ保存する。
- global `0x0043E972` と `0x0043E988` を組み合わせ、table `0x001F4E38` を介したword値をrecord+14へ保存する。さらに `0x0043E989`／`0x0043E98A` も同tableを介してrecord+16へ反映する。
- `0x0012E0B0` 付近ではglobal `0x0043E967`／`0x0043E966` を上位・下位byteとして結合し、wordを対象record+102へ保存する。`0x0043E968`／`0x0043E969` も同様に結合し、record+104へ保存する。
- 同経路は `0x0043E99C`、`0x0043E99A`、`0x0043E998`、`0x0043E98C`、`0x0043E98E`、`0x0043E990`、`0x0043E992`、`0x0043E994`、`0x0043E996` 等のwordをrecord内の別offsetへ転送する。
- `0x0012E53C` 付近にも、`0x001F4F58` pointer tableで選んだrecordの+102/+104/+106/+108/+110へ、global `0x0043E966～0x0043E969` および `0x0043E99C/0x0043E99A/0x0043E998` を反映する別経路がある。
- **確認済み:** `0x0043E966～0x0043E969`、`0x0043E96F`、`0x0043E970`、`0x0043E972`、`0x0043E988`、`0x0043E98A`、`0x0043E99E` は孤立した値ではなく、pointer table経由で選択されるrecordのword fieldを構築・更新する入力として読み出される。
- **留保:** recordの+12/+14/+16や+102以降の各fieldの製品上の名称・単位、recordとnode pool entryの同一性は未確定。pointer tableが使われることだけで同一構造と断定しない。

### node／record fieldの初期値・更新経路

- `0x0012B3B0` 付近は `0x001F4F58` pointer tableの複数entryを走査し、参照先recordの+112/+114/+116/+118/+120/+122付近へword初期値を設定する。indexごとに `0x0100`、`0x0400`、`0x4000` 等の異なる初期値群を使う。
- `0x0012E53C` 付近はpointer tableでrecordを選び、+102/+104へ2byte結合値、+106/+108/+110へglobal word値を格納する。
- `0x001275C4` はR4が指す構造体のbyte+120へR5を加算し、byte+117へ `min(0xFF, old_value + 2*R5)` を格納する。従って+117/+120は少なくともbyte accumulatorとして扱われる。
- **確認済み:** pointer-table recordには+102以降と+112以降に複数のword fieldがあり、初期化経路とglobal work areaからの更新経路が存在する。一方、`0x001275C4` が扱う+117/+120はbyte accessであり、同じoffset番号でもアクセス幅を区別する必要がある。
- **未確定:** `0x001275C4` のR4対象がpointer-table recordのどの種類に当たるか、+117/+120の機能名、+109/+112を参照する各変換関数との正確な構造対応。

### §3.18時点の結論

- **確認済み:** `0x00127594` は16.16固定小数点比率計算。変換後のglobal work areaは `0x0012DE82`／`0x0012E0B0`／`0x0012E53C` 等でpointer-table recordへ結合・転送される。
- **強い推定:** node構築helperが更新するglobal群は、後続のrecord再構成処理が参照する共有work areaとして機能する。
- **未確定:** table係数の実値と意味、各record fieldの機能名・単位、node poolとpointer-table recordの同一性、PLG note handler descriptor／PartAssignとの対応。

### §3.17記述の訂正

- `0x00127594` の `0x0014523C` 呼出しを「共通変換／補間処理」とした説明は誤り。正しくは32bit unsigned integer division routineを使った16.16固定小数点比率計算。
- `0x0014523C` の除数0経路は `0x0043DAC4` に `0x0000044E` を書き、R0=0でreturnする。

## §3.19 node pool indexと`0x001F4F58` pointer tableの対応（追加調査）

### 解析対象データの範囲を再確認

- `ram-dumps/chunks-0x4000/README.md` は、chunk群を `../0x00000000-0x160000.txt` から作成した **Full ROM disassembly** と説明している。`manifest.json` でもsourceは `ram-dumps/0x00000000-0x160000.txt`、対象区間は `[0x000000,0x160000)`、chunk sizeは0x4000、全720,896行が分類済みと確認できる。
- 従って、今回使っているのはRAMの実行時スナップショットではなく、アドレス付きROM disassemblyである。ディレクトリ名に引きずられた「RAM dump」という呼称は不正確なので訂正する。
- `0x001E54A4`、`0x001E54E4`、`0x001E5554`、`0x001F4F58`、`0x001F4DB8`、`0x001F4E38`などはsource区間 `[0,0x160000)` の外にある。現在のchunk群からこれらのtable実データやpointer値を直接抽出することはできない。

### node poolのindexとaddress

- `0x0012ECE0` は `0x0012ECAA` でfree-index ringの空き数を確認し、必要数分 `0x0012EC80` を呼ぶ。
- `0x0012EC80` はRAM `0x0043EABA` のcursorを使い、`0x0043E9B8 + cursor*2` のwordを取り出す。entryを `0xFFFE` に置換して使用中扱いにし、cursorを進める。境界は `0x80` でwrapする。
- `0x0012ECE0` は戻り値indexに `0x0094` を乗算し、base `0x00424364` を加えてnode pointerを作る。式は `node = 0x00424364 + index*0x94`。
- **確認済み:** free-index ringは0x80境界で周回し、node slotのstrideは0x94 byte。従って管理indexの範囲は0～127、pool全体の計算上のspanは `0x80*0x94 = 0x4A00` byte。

### `0x001F4F58` pointer tableを使う処理

- `0x0012E314` はR4をword indexとしてzero-extendし、`index*4` を `0x001F4F58` に加えてpointerを取得する。取得先の `+0x12` wordに `0xF000` をORして書き戻す。
- `0x0012E230` もR4をkeyとして使い、`0x001F4F38` のword mask tableと `0x0043E9A4` のword群を使ってbit setする。ここでのkey分割は上位nibble／下位nibble。
- `0x0012DE48` はR13をindexとして `0x001F4F58 + index*4` からpointerを取り、対象recordの+0/+2/+4/+6などをglobal work area由来の値で初期化する。
- `0x0012E53C` 付近も同じtableをindex*4で引き、選択先の+102/+104/+106/+108/+110へglobal work areaのword値を反映する。
- `0x0012F436` はnode pointerの先頭byteを読み、そのbyte値をR4として `0x0012E314` へ渡す。`0x0012F32C` もnode先頭byteをkeyとして `0x0012E230` へ渡す。
- `0x0012F354` のnode構築はnode+1=2、node+2=0、node+0x28=R5、node+0x90=descriptor+0x0Cを設定するが、node byte0自体はこの範囲では書き換えない。従ってbyte0はpool slotに先行して設定された識別値である可能性が高い。

### pointer table側の初期化パターン

- `0x0012B3B0` は `0x001F4F58` を基点に、table byte offset `0x40`～`0x164`（4byte entry換算でindex 16～89）のpointerを順に取得する。
- 各参照先の+112/+114/+116/+118/+120/+122 wordを初期化する。値には `0x0100`、`0x0200`、`0x0400`、`0x0800`、`0x1000`、`0x2000`、`0x4000`、`0x00FF`、`0xFFFF`、`0xFF00`などが使われ、+120/+122を0にするentryもある。
- **確認済み:** pointer tableは少なくともindex 16～89のentryを使い、各pointer先は+122までアクセス可能なrecordとして扱われる。entryは4byte pointer配列。

### poolとpointer tableの関係の評価

- node poolのindexは0～127で、各slotは0x94 byte。pointer tableも4byte entryで同じkey indexを使い、node先頭byteがそのkeyとして利用される。
- pointer table参照先の+0x12、+112～+122は0x94 byte slotの範囲内に収まる。`0x0012F436`／`0x0012F32C`がnode byte0をkeyとして同tableを引く点も、pool slotとtable entryの対応を支持する。
- **強い推定:** `0x001F4F58` はnode poolのslot indexをkeyにして各slot recordを引くtableであり、pointer table entryは `0x00424364 + index*0x94` に対応するnode slotを指す可能性が高い。
- **未確定:** pointer table entryの実ポインタ値、node byte0がpool indexそのものかどうか、pointer先がpool slot本体か別の並行recordか。ROM disassembly範囲外のtable値がないため、アドレス一致はまだ証明できない。

### §3.19時点の結論

- **確認済み:** free-index ringは128件を管理し、node poolはbase `0x00424364`、stride `0x94`。`0x001F4F58` は4byte pointer tableとしてindex*4で参照され、node byte0をkeyにするhelperが存在する。
- **強い推定:** node poolとpointer tableは同じslot/index namespaceを共有し、pointer tableはpool slotまたはそれと1:1対応するrecordを指す。
- **未確定:** tableの実値とpointer equality、byte0の初期設定箇所、各record fieldの製品上の意味、PLG note handler descriptorとの同一性。

### データ取得上の次の課題

- 変換table `0x001E54A4`／`0x001E54E4`／`0x001E5554` とpointer table `0x001F4F58` は現在のROM disassembly区間外。次はフルアドレス範囲のROM image、別途table dump、またはリンク済みmap/初期化データを探す。
- 並行して、node byte0の初期設定箇所とfree-index ring初期化箇所を追い、pool indexとの一致を確かめる。

## §3.20 free-index ringの初期化とpool indexの再利用

### free-index ring初期化（0x0012EBC4～0x0012EC54）

- `0x0012EBCA` は `0x00136832` を呼び、global byte `0x0043FB5C` の値を取得する。`0x00136832` は当該byteを読む短いgetter。byteの製品上の意味は未確定。
- ring baseは `0x0043E9B8`、pop cursorは `0x0043EABA`、push countは `0x0043EABC`。entryはword配列。
- getter結果が0の経路では、index 0～127を順にringへ書き、entry 128（byte offset `0x100`）へ `0xFFFE` を置く。cursor=0、count=128を設定する。
- getter結果がnonzeroの経路では、まずindex 0～63を書き、続いてindex 64～125をentry 64～125へ書く。entry 126／127へ `0xFFFE` を置き、cursor=0、count=126を設定する。
- **確認済み:** 初期化はglobal `0x0043FB5C` に依存する2モードを持つ。通常経路は128 index（0～127）をfreeとして登録し、nonzero経路は126 index（0～125）をfreeとして登録し、126／127を初期free listから除外する。
- **未確定:** `0x0043FB5C` の意味、index 126／127が何に予約されるか、nonzeroモードの発生条件。

### ringのpop／pushと空き数

- `0x0012EC80` はcursorでring entryを選び、読み出したindexを返すと同時にentryを `0xFFFE` に置換する。cursorは128境界でwrap。
- `0x0012EC5C` はcount位置へ解放indexを書き戻し、countを進める。countが128を超える場合は0へwrap。
- `0x0012ECAA` はcursorとcountの差を計算し、countがcursorより小さい周回状態では `0x81` を加算して空き数を返す。従って128件管理を前提にしたringである。
- **留意:** nonzero初期化時のcount=126は初期free entry数を表す。cursor/countの差分演算自体は引き続き128境界のringとして扱われる。

### pool indexを列挙する別管理配列

- `0x004223A0` はbyte配列、`0x0043E950` はその登録件数wordとして参照される。
- `0x0012C4C4` はR4のbyte値を `0x004223A0[count]` に追加し、`0x0043E950` を増やす。`0x0012C4E0` は同配列を走査して指定byte値の位置を探す。
- `0x0012C53E` はこの配列を走査し、各byte indexについて `0x00424364 + index*0x94` のnode addressを計算して関連helperを呼ぶ。
- **確認済み:** free-index ring（未使用indexのstack/queue管理）と、`0x004223A0`／`0x0043E950`（別途登録されたindexのbyte配列＋件数）は別の管理領域。後者はindex検索・列挙に使われる。
- **未確定:** `0x004223A0` の製品上の役割、登録／解除される条件、node byte0との厳密な対応。

### node byte0の初期設定について

- `0x0012ECE0` はfree ringから得たindexを `0x00424364 + index*0x94` へ変換し、`0x0012F436` とlist登録helperへ渡す。
- `0x0012ED88` の解放経路はnode byte0を読み、`0x0012EC5C` へ渡してfree ringへ戻す。
- `0x0012F354` のnode構築範囲ではbyte0を設定せず、`0x0012F436` もbyte0をkeyとして利用する側である。
- **強い推定:** node byte0はpool slotの存続期間を通じたindex/keyであり、毎回のallocate時ではなく、pool構築・初期化時に設定される。
- **未確定:** byte0へのstore箇所と、値がpool indexと一致することの直接証明。今回確認したring初期化はfree-index配列を初期化するもので、node slot本体のbyte0初期化とは別処理。

### §3.20時点の結論

- **確認済み:** free-index ringの初期化は `0x0043FB5C` によって128件モード／126件モードを切り替える。ring entryはindex 0～127を保持し、使用中entryには `0xFFFE` を置く。pool addressは `0x00424364 + index*0x94`。
- **確認済み:** `0x004223A0`／`0x0043E950` はfree ringとは別のindex登録配列・件数wordとして使われる。
- **強い推定:** node byte0はpool index/keyとして使われるが、node slotへの初期storeはまだ未発見。
- **未確定:** `0x0043FB5C` の意味、予約index 126／127の用途、node byte0の設定元、pointer table `0x001F4F58` の実pointer値。


## §3.21 hardware mode flag・pointer table全件初期化・index registryの寿命管理

### `0x0043FB5C` の実体を再照合

- `0x00136832` は `0x0043FB5C` のbyte getter。
- `0x001367FC` は同byteを読み、値が1でなければ `0x00132068` を呼んでからbyteを1にし、MMIO候補 `0x0080069C` にword `0xA100`、`0x0080269C` にword `0xE100` を書く。既に1なら再設定を省略。
- `0x00136822` は `0x0043FB5C` と上記2アドレスのwordを0にする。
- **確認済み:** `0x0043FB5C` はhardware register設定処理と連動するstate byte。従って§3.20の128-entry／126-entry free-ring初期化分岐は、単なる抽象pool modeではなく、このhardware setup stateに依存する。
- **未確定:** `0x0080069C`／`0x0080269C` の機器上の意味、`0x00132068` の詳細な役割、hardware state=1でindex 126／127をfree listから除外する理由。アドレスがMMIO領域らしく見えても、機能名は未命名のまま保持する。

### `0x001F4F58` pointer tableの全128 entry初期化

- `0x00129702` は `0x0012E206` を呼び、R5=`0x001F4F58`、R4=`0x00424364`、stride=`0x94`、loop count=`0x80` を設定する。
- loop内でpointer tableから4byte pointerを1件ずつ読み、参照先 `+0x12` wordへ `0xF0FF` を書く。同時にpool node側 `+0x7F` byteのbit7をclearする（`& 0x7F`）。128 entryを処理する。
- `0x0012974C` は同様に `0x0012E206` を呼び、pointer table全entryの `+0x12` wordを `0xF0FF` に設定し、node `+0x7F` bit7をclearする別経路を持つ。
- **確認済み:** `0x001F4F58` は少なくともこの初期化経路ではindex 0～127の128 entryすべてを走査する。以前の§3.19で確認したindex 16～89の選択的初期化は、別の初期値設定処理であり、table全体の範囲を示すものではなかった。
- **留意:** table entryの実pointer値は依然としてsource範囲外で未取得。node base+index*0x94とtable pointerが同一アドレスかは未証明。

### `0x004223A0` index registryの追加・削除・定期走査

- `0x0012C4C4` は `0x0043E950` のcount位置へR4のbyte indexを `0x004223A0` に追加し、countを1増やす（countが0x80以上なら追加しない）。
- `0x0012C4E0` はcount件を線形検索し、指定indexの位置を返す。見つからない場合は非該当値を返す。
- `0x0012C50E` は指定位置を削除する。countを1減らし、削除位置へ末尾entryを移す。順序を保持しないcompact remove。
- `0x0012C53E` は登録indexを走査し、各indexから `0x00424364 + index*0x94` のnode addressを計算して `0x0012C598` を呼ぶ。戻り値が0ならregistryから該当indexを削除し、非0なら登録を維持。
- `0x0012C598` はnode+`0x0E` wordから5を減算して保存。結果が非負なら1を返す。負側へ到達した場合はnode+`0x72` を0にし、`0x0012F32C`、`0x0012E39C`（R4=node byte0）、`0x0012E252`、`0x0011CEE8` を呼び、0を返す。
- **確認済み:** `0x004223A0` は単なる任意index一覧ではなく、node+`0x0E` のwordを周期的に減算して生存判定／cleanupを行う対象nodeのregistryとして機能する。削除時は末尾entryとのswapでcompact化する。
- **強い推定:** node+`0x0E` は定期走査ごとに5ずつ減る寿命／残時間カウンタに相当する。ただし単位と呼出周期は未確定。
- **未確定:** registryへ追加する上位caller、走査周期、node+`0x0E` の時間単位、cleanup helper列の製品上の意味。

### §3.21時点の結論

- **確認済み:** `0x0043FB5C` はhardware register setup stateであり、128／126 free-index初期化を切り替える条件。`0x001F4F58` は別初期化経路で128 entry全件が走査される。`0x004223A0`／`0x0043E950` はnode寿命管理を伴う別registry。
- **強い推定:** free-index ring、pointer table、active/timed node registryは、同じ0～127のslot index空間を共有する複数の管理層。
- **未確定:** pointer entry実値とpool addressの一致、node byte0への初期store、hardware modeで2 slotを除外する理由、timer単位、PLG note handler descriptor／PartAssignとの対応。


## §3.22 active/timed nodeの登録元とpool全体初期化の再確認

### 0x0012AE80 — active/timed node registryへの登録caller

- R4=node pointer、R5=source descriptor pointer。
- source descriptor byte +0x46を符号付き判定し、nonnegativeならword table 0x001E69F0をindex参照し、変換値をnode +0x0E wordへ保存。
- 続いてnode +0x72 byteへ1を保存し、node先頭byteをR4として0x0012C4C4へtail-jumpする。従ってnode構築中にregistry 0x004223A0へ登録される。
- source byteが負側ならnode +0x0Eを0にしてreturnし、registry登録へ進まない。
- **確認済み:** registry登録はdescriptor byte +0x46の有効経路に限られる。node+0x0Eにはtable変換値が入り、node+0x72=1としてからnode byte0をkeyに登録する。
- **未確定:** table 0x001E69F0の実値・変換意味、descriptor byte+0x46の機能名、node+0x0Eの単位と周期。

### 0x0012C53E／0x0012C598 — registry走査の再解釈

- registry走査は0x0043E950件数分を走査し、各byte indexから0x00424364 + index*0x94のnode pointerを作る。
- 0x0012C598はnode+0x0E wordを読み、符号付き非負なら5を減算。減算後も非負ならregistryに残す。負側へ到達した場合はnode+0x72を0にし、0x0012F32C、0x0012E39C（node byte0 key）、0x0012E252、0x0011CEE8を呼んでcleanupし、0を返す。callerの0x0012C53Eは0を受けたentryを0x0012C50Eでregistryから削除。
- **強い推定:** node+0x0Eはdescriptor byte+0x46由来のtable変換値を初期値とするcountdown／寿命値。registry走査ごとに5ずつ減る。
- **未確定:** 0x0012C53Eの上位callerまたは実行周期。ROM範囲内の直接参照検索では呼出元を確定できていない。

### 0x00132068 — node pool 128 slot初期化

- R14を0x00424364から開始し、stride 0x94で128 slotを走査。各slotで0x0012F520を呼び、node addressをR4で渡す。
- 0x0012F520は0x0012F3CAを呼んだ後、node+0x7F bit7をclearし、node byte0をkeyとして0x0012E314を呼ぶ。さらにnode+0x89、+0x73、+0x16 word、+0x14 word、+0x01、+0x6E等を初期化する。
- **重要:** このpool全体初期化経路でもnode byte0自体へのstoreは確認できない。byte0は0x0012E314のkeyとして読み出される。byte0は別の初期化段階または別処理で設定される可能性が残る。
- 同じ0x00132068は続いて0x00428D64をstride 0x134で64件走査し、descriptor側の+0xEA、+0xE5、+0xDB、+0xDA、+0xDFを初期化。最後に0x0042DBC4を0にして0x001292D4へtail-jump。
- **確認済み:** 0x00132068はnode pool 128 slotと別の64件descriptor配列をまとめて初期化する大域routine。free-index ring初期化0x0012EBC4もnode pool初期化直後に呼ばれる。
- **未確定:** node byte0の初期値設定元、64件descriptor arrayの製品上の役割。

### hardware stateのset／clear caller

- 0x0013AFA8は0x001367FCを呼び、hardware stateをsetした後、0x0042DBD8を1にし、関連初期化とregister設定を行う。
- 0x0013B0C8は条件値が0x0200と一致した場合に0x00136822でhardware state/registerをclearし、続いて0x00132068を呼んでpool／descriptor群を再初期化。その後0x0042DBD8を0にする。
- **確認済み:** hardware state set／clearは上位初期化／終了経路に組み込まれ、clear後にはpool／descriptor群の再初期化が行われる。
- **未確定:** 0x0013AF7C付近のmode選択条件と製品上の意味。

### §3.22時点の結論

- **確認済み:** descriptor byte+0x46の有効経路でnode+0x0Eへtable変換値を設定し、node+0x72=1としてregistryへ登録する。registry scanは同wordを5ずつ減算し、負側でcleanup・登録解除する。
- **確認済み:** 0x00132068はpool 128 slotと64件descriptor arrayを初期化し、free-index ring初期化も実行する。ただしnode byte0はこの関数と0x0012F520の範囲では書き込まれず、keyとして読み出される。
- **強い推定:** active/timed registryはdescriptor設定に基づいて一定期間追跡するnode集合。
- **未確定:** descriptor byte+0x46の機能名、table値の単位、registry scan周期、node byte0の初期store、pointer table実値とpool node addressの一致。


## §3.23 Bパート内部index 16～31の音量格納先・更新経路（2026-12-07）

今回の依頼に合わせ、Native EngineのMIDI受信後の経路と、実機Firmware ROMのメーター更新経路を分けて再整理した。ソース解析基準コミットは `4032712f56184d795e8d739036dd6b4915d524ab`。

### Native Engine側：B indexはどこまで保持されるか

1. **受信先決定:** `native_driver::rcv_part(port,ch)` は `want=port*16+ch` を作り、RAMの `part_base(p)+0x04` と照合して内部part indexを返す。既定設定のMIDI IN B（port=1）は16～31。受信先設定が変更されていれば戻り値は変わる。
2. **発音管理:** ノート処理は戻り値 `part` をNativeイベントへ渡す。Firmware委譲時の `m_fw_notes[64]` は `m_fw_notes[part]` を更新するため、B index 16～31も発音数として保持できる。
3. **Native slotからの集計:** `native_driver::fill_meter(dst,n)` は `m_slot` の `slot_use.part` を走査するが、`s.part >= n` を除外する。現行呼び出しは `fill_meter(m_meter_lv,16)` のため、B index 16～31は `m_meter_lv` に集計されない。
4. **Firmware委譲音の音量記録:** `mu2000::note_on` 相当の処理では `m_fw_notes[part]` は64要素範囲で更新される一方、メーター値の書き込みは `if (part < 16)` の内側だけで行われる。書き込み先は `m_fw_meter[part]` と `m_fw_meter_at[part]`。どちらも16要素なのでB indexは対象外。
5. **周期更新:** 約25msごとに `m_ndrv.fill_meter(m_meter_lv,16)` を呼び、Firmware委譲音の合成ループと `m_meter_smooth[16]` の平滑化ループも `p=0..15` のみ。したがって後段でB indexの値を復元する経路はない。
6. **LCD描画:** `draw_meter()` は `m_meter_smooth` の16値を使い、8列×左右2パートの固定レイアウトへ描く。`m_meter_cell[16]` は音量値配列ではなく、LCDの下段8セル・上段8セルに前回書いた文字を記憶する所有権／描画キャッシュである。

### Native側の格納先一覧

| 配列・変数 | 要素数／役割 | B index 16～31 |
|---|---|---|
| `part` | `rcv_part()` の戻り値。イベントに渡す内部index | 受信先が既定なら保持 |
| `m_nq` | Nativeイベントキュー。イベントにpartを含む | part値を渡す |
| `m_slot[].part` | 発音slotが保持するpart index | Native発音slotに入った場合は保持対象 |
| `m_fw_notes[64]` | Firmware発音数 | 保持可能 |
| `m_meter_lv[16]` | Native音量目盛りの集計先 | 集計対象外 |
| `m_fw_meter[16]` | Firmware委譲音の目盛り | 書き込み条件で除外 |
| `m_fw_meter_at[16]` | 上記目盛りの更新時刻 | 書き込み条件で除外 |
| `m_meter_smooth[16]` | Native表示用の平滑化値 | 更新対象外 |
| `m_meter_cell[16]` | LCD文字セルの描画状態／所有権キャッシュ | 論理part indexとは別物 |

### 実機Firmware ROM側：別系統の32 index走査

private-dataの `ram-dumps/chunks-0x4000/0x0D0000-0x0D3FFF.txt`（blob SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`）で、ROM PC `0x000D16A0` の処理を確認した。

- `0x000D16A0` は `R14=0` から始まる32回のindex走査を行う。
- `0x0042158F` から選択されるbank offsetは0または32（R10）。各反復で入力側の参照indexは `R14 + R10` となる。
- 選択した値は、表示用の作業領域 `0x0043E240 + R14` へbyte storeされる。したがってoffset 0のbankではR14=16～31、すなわちBパート範囲の値が `0x0043E250`～`0x0043E25F` に相当する位置へ書かれる。
- 平滑化処理では `0x0043E240 + R14` と `0x0043E282 + R14` の値を読み、平均値を後者へ書き戻す。B範囲はoffset 0のbank処理時に `0x0043E292`～`0x0043E2A1` に相当する位置が対象になる。
- `0x0043E00C` は同じ処理内でindexとbank offsetを加えた位置から読み出され、閾値比較等に使われる。今回の確認だけで、その配列全体の製品上の意味までは確定しない。

### 判定

- **確認済み:** Native EngineではB indexは受信・発音数管理までは維持されるが、現行メーター集計・Firmware委譲音量記録・平滑化・描画データは16要素のため、音量表示経路から欠落する。
- **確認済み:** 実機Firmwareの `0x000D16A0` は32 indexを走査し、offset 0のbankではindex 16～31を `0x0043E240` および `0x0043E282` の対応位置へ反映する。
- **重要な区別:** Firmware ROMの32 index処理はNative Engineの16要素配列とは別実装。Firmware側でB範囲を処理できることは、現行Native側のBメーター表示を保証しない。
- **未確認:** `0x0043E240`／`0x0043E282` の実行時RAM値と、実機LCD表示との同時差分。今回のprivate-data資料はROM逆アセンブルであり、実行時RAMTRACEではない。

参照ソースとblob SHA:
- `src/mu2000.cpp`: `bfaa708c5ecd21b531e6987304d04bba4257cdc3`
- `src/mu2000.h`: `ba9011ac86137bcd6c43b9490c9ca6a872784812`
- `src/xg/native_driver.h`: `89fa88d31ab26408393c4a633d2a406792982d90`
- ROM chunk: `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`

RAM/ROMダンプ本文は転載していない。ROM側の参照はアドレスとblob SHAで識別する。


## §3.24 BパートindexのNative slot保持・メーター寿命・初期化（2026-12-07追跡続行）

### Native event queueから発音slotまで

- `native_pump()` は期限到来した `m_nq` のイベントを取り出し、kind=1を `m_ndrv.note_on(e.part, e.d0, e.d1)`、kind=0を `m_ndrv.note_off(e.part, e.d0)` へ渡す（`src/mu2000.cpp`、基準commit `4032712f56184d795e8d739036dd6b4915d524ab`）。
- `native_driver::fresh(part,note)` は新規 `slot_use` を作る際に `s.part = part` を設定する。従ってB index 16～31もNative slotへ格納できる（`src/xg/native_driver.h`、概ね3736行付近）。
- `fill_meter(dst,n)` はslotの `s.part` が0以上かつ `n` 未満であることを条件に集計する。鍵を離した後も `s.rel` と `METER_TAIL` の範囲内なら集計対象に残る。従ってpart indexはrelease tail中もslotに保持されるが、`n=16` の呼び出しでB範囲が除外される点は変わらない（同ファイル、概ね2496行付近）。
- slot再利用時には `fresh()` で新しいpartへ置き換える。確認した範囲では、release開始と同時に `part` を別値へ書き換える処理ではない。

### 16要素メーターの更新周期と寿命

- `m_meter_next` を超えたときだけ更新し、次回時刻を `m_ne_clock + 44100/40` とする。44.1kHz基準で約25ms間隔（40Hz）。
- 各周期で `m_ndrv.fill_meter(m_meter_lv,16)` を実行し、Firmware委譲音の補完も `p=0..15` のみ。補完条件は `m_fw_notes[p]` が非zero、保持目盛りがnative集計値より大きいこと、打鍵時刻から `FW_METER_HOLD`（4秒）未満であること。
- 続く平滑化も16要素を対象に、`now + (tgt-now)/2` で目標値へ半分ずつ寄せる。
- `draw_meter()` は16個の平滑化値を8列の左右ペアとして描画する。描画キャッシュ `m_meter_cell[16]` は音量値の保持領域ではなく、LCD下段8・上段8セルの前回描画文字。
- Native初期化経路では `m_fw_notes[64]`、`m_fw_meter[16]`、`m_fw_meter_at[16]`、`m_meter_lv[16]`、`m_meter_smooth[16]`、`m_meter_cell[16]` を0へ戻し、`m_meter_next` も0へ戻す（`src/mu2000.cpp`、概ね1638行付近）。発音数64要素に対し、メーター関連は16要素である。

### この追跡で確定した範囲

- **確認済み:** B indexはevent queueを経由してNative発音slotの `slot_use.part` に格納される。release tail中もpart indexを使ってメーター対象判定する設計。
- **確認済み:** 25ms周期のメーター集計、Firmware音補完、平滑化はすべて0～15のみ。Firmware補完の打鍵保持上限は `FW_METER_HOLD=44100*4`。
- **確認済み:** 初期化はメーター配列とタイマーをゼロクリアするが、16要素という構造自体は変えない。
- **未確認:** 実機LCDとNative slotの同時トレース、およびB indexを含む64要素メーターへ拡張した場合の表示レイアウト・互換性。今回の調査は既存コードの静的追跡であり、実行時ログによる動作確認ではない。

参照：`src/mu2000.cpp` SHA `bfaa708c5ecd21b531e6987304d04bba4257cdc3`、`src/mu2000.h` SHA `ba9011ac86137bcd6c43b9490c9ca6a872784812`、`src/xg/native_driver.h` SHA `89fa88d31ab26408393c4a633d2a406792982d90`。


## §3.25 Firmware ROM側のbank selectorとdestination indexの再区分（2026-12-07訂正）

- `0x000D16A0` は `0x0042158F` を読み、値が64未満なら5回右シフトした値を16倍してR10へ設定する。従ってselector 0～31はoffset 0、32～63はoffset 16。64以上は別分岐で、意味は未確定。
- 後続ではsource側の実効パートindexに `R14+R10` を使う箇所がある一方、作業値のdestinationは `0x0043E240+R14`、平滑化値のdestinationは `0x0043E282+R14`。sourceのB index 16～31が同じindexのdestinationへ直書きされる、という説明は成立しない。
- `0x0042158D` は `0x0D10B4～0x0D10F6` の呼び出し側で値0/1/2に応じた処理関数選択に使われる。値1は `0x0D16A0`、値2は `0x0D1F04`、値0は `0x0D136A` を呼ぶ。
- 以前の§3.23にある「32 indexを走査してB範囲をdestination同indexへ反映」という要約は強すぎるため、本節および [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24.10 の訂正を優先する。
- 未確定事項：selector 64以上の別分岐、R14ループの完全な終了条件、各RAM領域の意味と実行時値、LCDとの対応。ROM逆アセンブルの静的解析でありRAMTRACEではない。


## §3.26 selector mode 0/1/2の関数比較（2026-12-07）

- 呼び出し側 `0x0D10B4～0x0D10F6` は `0x0042158D` の値0/1/2により `0x0D136A`／`0x0D16A0`／`0x0D1F04` を選択する。
- mode 0の `0x0D136A` は呼び出し時R4を反復上限として保存し、R14を0から増加させる可変長ループ。呼び出し側は関数復帰後にR4=16を設定するため、復帰後の値を関数入力と取り違えないこと。
- mode 1の `0x0D16A0` は `0x0042158F` からbank offsetを算出し、R12=16を上限にR14+R10を使う。source indexと `0x0043E240+R14`／`0x0043E282+R14` のdestination indexは別物。
- mode 2の `0x0D1F04` はR13=16、R12=0で開始し、R12を16まで進める固定16ローカルindexのループ。作業値は `0x0043E240+R12`、平滑化値は `0x0043E282+R12` に書く。
- したがって3関数を一括して「32 index走査」と表現できない。特に旧節の「32 index走査」は訂正する。mode番号のUI上の意味、selector 64以上の処理、補助RAM領域の実データ意味は未確定。
- 解析根拠：ROM chunk `0x0D0000-0x0D3FFF.txt`（blob SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`）、`0x0D10B4～0x0D10F6`、`0x0D136A～0x0D169C`、`0x0D16A0～0x0D19FE`、`0x0D1F04～0x0D22C2`。


## §3.27 selector設定元・64以上のfallback・mode 3（2026-12-07）

- `0x0042158F` はROM内で `0x0D0C24`、`0x0D0C88`、`0x0D136C`、`0x0D16A4`、`0x0D3ED0` から参照される。
- `0x0D0C88` は入力R14をselectorへ書く経路。ただしR14が64以上の場合は書き込みをスキップする。
- `0x0D0C24` はselector値が66なら `0x00421590` のbyteを読み、`0x0042158F` へコピーする。その後 `0x0042158D` へ入力由来の値を書き込む。66の意味は未確定。
- `0x0D3ED0～0x0D3EDA` は算出値を `0x0042158F` に書き、同じ処理で `0x0042158D` へ別のbyteを設定する。両者は制御フロー上連動するが番号体系は未確定。
- `0x0D16A0` はselector 64以上でR14(初期値0)をR10へ移すため、bank offsetは0となる。64以上の値を別bank offsetとして使う処理ではない。
- `0x0042158D` は少なくとも `0x0D10B4` で値3も判定。値3は `0x0D136A` を呼ぶ。mode 0も同じ関数だが、R4はそれぞれ16と3であり、呼び出し時のループ上限が異なる。
- `0x0D136A` はselector<64の場合に `0x0014523C` の戻り値とR4を掛けてR12を算出し、selector>=64ではR12=0。source indexにR14+R12、destinationにR14ローカルindexを使う。
- mode 3のUI上の名称、selector 66の意味、`0x00421590` の番号体系、`0x0014523C` の戻り値の意味は未確定。

解析根拠：ROM chunk `0x0D0000-0x0D3FFF.txt`、`0x0D0BA8～0x0D0C8A`、`0x0D10B4～0x0D10F6`、`0x0D136A～0x0D169C`、`0x0D16A0～0x0D16FC`、`0x0D3EC0～0x0D3EDA`。


## §3.28 `0x0014523C` 除算ルーチン確認とbank offset式の訂正（2026-12-07）

- `0x0014523C`（ROM chunk `0x144000-0x147FFF.txt` の `0x14523C`）はSH系の除算ルーチン。R1をR0で割った商をR0へ返す。0除算時は `0x0043DAC4` へ `0x0000044E` を書く例外処理。
- `0x0D136A` はselectorをR1、呼び出し時R4をR0として除算し、戻り値の商にR4を掛けてR12へ保存する。式は `floor(selector / R4) * R4`。selectorをR4単位で切り下げたbank offsetである。
- mode 0（R4=16）ならoffsetは0/16/32/48、mode 3（R4=3）ならselectorを3単位で切り下げた値。selector>=64は除算をせずR12=0。
- これまでの「selectorとR4を乗算する」という読み方は誤り。除算の商をR4倍している点を優先する。
- `0x0D16A0` は別アルゴリズムで、selector<64なら `floor(selector/32)*16`、64以上ならR10=0。
- 未確定：bank offsetのUI上の意味、selector値のユーザー設定との対応、0除算経路の実到達性。ROM静的解析のみ。


## §3.29 mode 3 R4値とselector setterの64以上ガードを訂正（2026-12-07）

- **訂正：mode 3のR4は3ではなく32。** `0x0D10F6` のBSR `0x0D136A` のdelay slot `0x0D10F8` が `MOV #32,R4`。mode 0は `0x0D10D6` のBSR delay slot `0x0D10D8` が `MOV #16,R4`。
- `0x0D136A` のbank offset式 `floor(selector/R4)*R4` より、mode 3はselector<64ならoffset 0または32。mode 0は0/16/32/48。以前のmode 3=3という記述を訂正。
- selector setter `0x0D0C40～0x0D0C8E` は入力R14>65で処理を抜けるが、64以上の書き込み抑止は全経路ではない。`0x0043E23A` のstate=55経路だけ `R14>=64` を判定して書き込みをスキップ。state=0/1経路とその他のstate経路はselectorへ書き込む分岐があり、64/65を書き得る。
- `0x00421590` の参照は今回対象の `0x0D0000～0x0D3FFF` chunk内では `0x0D0C2E` のみ。selector=66のとき値を読み `0x0042158F` へコピーする。chunk外の設定元は未確認。
- 詳細は `01-display-and-meter-core.md` §21.24.14。


## §3.30 selector=66のfallback処理を別ルーチンでも確認（2026-12-07）

`0x0D4000～0x0D7FFF` の `0x0D474A～0x0D4758` にもselector=66処理を確認。`0x0042158F==66` の場合、`0x00421590` のbyteを読み `0x0042158F` へ書き戻す。これは `0x0D0C24～0x0D0C32` と同型。置換後のselectorは `0x0D475C` で読み込まれ、後続の `0x00125EC0` と `0x000D5AC4` に渡される。

`0x0C0000～0x0C3FFF`、`0x0D4000～0x0D7FFF`、`0x0E0000～0x0E3FFF`、`0x140000～0x143FFF`、`0x144000～0x147FFF` を検索。`0x00421590` の明示的参照は最初の2つのD領域chunk内で各1箇所。全ROM網羅ではないため、参照総数とはしない。設定元・初期値・意味は未確定。

詳細は `01-display-and-meter-core.md` §21.24.15。

## §3.31 selector=66置換処理を0x0FA7xxでも確認（2026-12-07）

`0x0F8000～0x0FBFFF` のルーチン `0x0FA71C～0x0FA912` 内に3箇所のselector=66 fallbackを確認：
- `0x0FA7F2～0x0FA7FA`
- `0x0FA85A～0x0FA868`
- `0x0FA870～0x0FA87C`

いずれも `0x0042158F==66` の場合、`0x00421590` を読み `0x0042158F` に書き戻す。複数分岐に共通する正規化処理と考えられる。
同じ関数内の別分岐 `0x0FA80E～0x0FA81C` は `0x0043E0F0` に66を書いて `0x000D0884` を呼ぶが、書き込み先が異なるためselector=66の直接設定元とはまだ言えない。
追加chunkのselector参照とstate `0x0043E23A` 参照は複数見つかった。state byteの意味は未確定。
詳細は `01-display-and-meter-core.md` §21.24.16。
## §3.32 selectorの直接設定経路を2系統に整理（2026-12-07）

- `0x0D0C8A`: 入力R14を `0x0042158F` に直接書く。`0x000CF044` の戻り値=1、R14<=65が前提。state=55だけ64以上を抑止し、他state経路では64/65も通り得る。
- `0x0D3ED4`: `(byte[@R4] * 16) + byte[@R14] + 0xF0` の下位byteをselectorへ書き、続けて `byte[@R14]` を `0x0042158D` へ書く。selector=66の実生成条件は入力制約とcaller未確認のため保留。
- `0x0D136A` はselectorの読み取り／bank offset計算側であり、直接setterではない。
- `0x0043E23A` は `0x0F9F48～0x0F9F4C` で `0x0D0C92` の戻り値ポインタ+1から設定される。`0x0D0C92` は `0x0043DFF8` のmode byteに基づいてレコードを選ぶ。state byteの意味は未確定。
- selector=66 fallback 5箇所は §21.24.16 までの記録を維持。
## §3.33 selector更新分岐の入力とstateレコード

- `0x0D3ED4` は `0x0D3D1C` 開始ルーチン内のジャンプテーブル分岐。初期化経路では `R4=0x0043E311`、`R14=0x00115F62` が設定され、該当分岐は `((byte[0x0043E311] << 4) + byte[0x00115F62] + 0xF0) & 0xFF` を `0x0042158F` に格納し、`byte[0x00115F62]` を `0x0042158D` に格納する。
- ただしジャンプテーブルの該当entry条件と2つの入力RAM byteの生成元／値域は未確認。selector=66が生成されると断定しない。
- `0x0D0C92` はmode `0x0043DFF8` に応じてレコードを選択。mode 0はselector byte `0x0043DFF9`、基底 `0x001D23F0`、mode 1/2は `0x0043DFFA`、基底 `0x001D2450` / `0x001D24EC`。各レコードは12-byte stride。`0x0043E23A` は選択レコードの+1 byte。
- `0x00421590` は今回見たchunkではselector=66 fallback時の読み出しのみ。直接storeは未発見。ただしROM全域調査ではない。
- 次は `0x0043E311` と `0x00115F62` のRAM書き込み元、ジャンプテーブルentry値、`0x00421590` の初期化経路を追う。
## §3.34 selector=66生成条件の絞り込み

- `0x0D3E48` は `R14=0x00115F62`、`R4=0x0043E311` を設定。`byte[0x00115F62]` が36未満なら `0x0D3E64` のwordジャンプテーブルを使う。
- テーブルindex 0～3はすべて `0x0D3ED4` へ分岐。従ってこのsetter分岐の到達条件は `byte[0x00115F62]=0..3`。
- setter式は `(0xF0 + 16*x + y) & 0xFF`（x=`byte[0x0043E311]`、y=`byte[0x00115F62]`）。selector=66には y=2 かつ x mod 16=5 が必要。算術上の条件であり、実行時に成立するかは未確認。
- `0x0D3D1C` への同chunk内の明示的な遷移は `0x0D3BEE` のBRA。BSR callではない。検索済みの他3 chunkでは直接BSRを見つけていないが、ROM全域のcaller調査ではない。
- 次は `0x0043E311` の書き込み元と実行時値、`0x00115F62` の上流設定条件を追う。`0x00421590` の初期化元も引き続き未解決。

## §3.35 setter入力RAMの近傍フィールド調査

- `0x0043E311` は `0x0D3E48` でポインタとして設定され、`0x0D3EC0` でbyte読み出しされる。
- 同じ近傍では `0x0D4084` が `0x0043E30C` を条件付きで0クリアし、`0x0D411C` 以降が `0x0043E30D～0x0043E310` を読み書きする。`0x0D4352` 以降にも同フィールド群へのアクセスがある。
- 今回確認したアクセスから `0x0043E30C～0x0043E310` の状態フィールド群を追跡できるが、`0x0043E311` 自体のstoreはまだ特定できていない。
- 近傍byteの意味を `0x0043E311` に外挿しない。引き続き別chunkと間接ポインタ経由の書き込みを調べる。

## §3.36 `0x00115F62` のwrite path

- `0x0D3E46` がR14=`0x00115F62` を設定し、共通出口 `0x0D3F18` の `MOV.B R12,@R14` がR12下位byteを書き込む。
- 前段は `0x0D3BEE` のBRAから `0x0D3D1C` へ移行。`0x0D3B44` 内の `0x0D3C28` 呼び出しはR12を保存・復元するため、保存対象のR12入力値が後段へ引き継がれる。
- よってselector table indexとなる `0x00115F62` は、少なくともこの経路では上流から渡されたR12 byteで更新される。R12の最上流設定元と0～3になる条件は未解決。

## §3.37 `0x00421590` の13 chunk再検索

- 13個の0x4000-byte ROM chunkで絶対アドレス表記を再検索。検出は `0x0D0C2E`、`0x0D4754`、`0x0FA370`、`0x0FA7F6`、`0x0FA862`、`0x0FA878`。
- いずれもfallback byteのloadまたはload pointer設定。`0x0FA370` のR9は `0x00421590` を指し、後続 `MOV.B @R9,...` は読み出し。
- `0x0FA89A MOV.B R9,@R13` はR9の下位byteをselector `0x0042158F` 側へ書く命令で、`0x00421590` へのstoreではない。
- 13 chunk内で直接storeは未発見。未取得chunkや間接アクセスを含む全ROMの否定ではなく、初期化元は引き続き未解決。

## §3.38 メーター配列と実際の書き込み箇所

Native LCD meterの具体的な格納先は次の通り。

- `m_meter_lv[16]`（`src/mu2000.h`）: 生の集計値。`src/mu2000.cpp` の25ms更新部で `m_ndrv.fill_meter(m_meter_lv,16)` が書き込み、Firmware delegated値が大きければ `m_meter_lv[p] = m_fw_meter[p]` で上書き。
- `m_meter_smooth[16]`: 平滑化値。25ms更新部で `now + (tgt-now)/2` を書き込む。
- `m_fw_meter[16]`: Firmware発音分の一時値。note-on fallback処理で `m_ndrv.part_meter(part,vel)` を書く。`m_fw_meter_at[16]` はその時刻。
- `m_meter_cell[16]`: `draw_meter()` がLCD DDRAMへ書いた棒の文字コードのキャッシュで、音量値そのものではない。

Native発音分の元データは `native_driver::slot_use::vel`。note-on slot構築で `su.vel=vel` と保存し、`fill_meter()` がslotを走査して `dst[s.part]` に最大meter値を書く。計算は `meter_of()` がワークRAM `PART_GAIN` を読み、`(vel * (PART_GAIN-1)) >> 7` を127でクリップする。

CC7/CC11の `part_cc::vol` / `expr` は音量制御値であり、メーター配列ではない。`sync_cc()` はRAM `+0x0B` / `PART_EXP` から同期する。

## §3.39 メーター配列の宣言サイズと初期化（2026-12-07）

ソース宣言とNative engine切替時の初期化を照合した。

- `m_meter_lv[16]`、`m_meter_smooth[16]`、`m_meter_cell[16]` は `src/mu2000.h` 1027～1029行。
- `m_fw_meter[16]`、`m_fw_meter_at[16]` は同1079～1080行。
- `m_fw_notes[64]` は同1075行で、発音中の音数は64パート分管理するが、メーター値は16パート分だけ。
- `src/mu2000.cpp` 1641～1645行でFirmware側3配列を全要素初期化し、1663～1669行でNative meter3配列と更新時刻を初期化する。

この非対称性は、Firmware発音状態の64パート管理とLCD meter経路の16パート制限が別々に実装されていることを示す。

## §3.40 LCD描画の固定indexと表示容量

`draw_meter()`（`src/mu2000.cpp` 2292行以降）は列1～8を描き、各列で `m_meter_smooth[(c-1)*2]` と `m_meter_smooth[(c-1)*2+1]` を読む。参照範囲は0～15に固定される。上下段のLCD DDRAMへ各列の棒を描き、`m_meter_cell[0..7]` / `m_meter_cell[8..15]` に文字コードを保存する。

描画は演奏画面であることとLCDセルの所有権を確認してから実行される。従って配列容量を64へ変えるだけではB側の値は表示されず、表示ページやパート選択の仕組みを別途設計する必要がある。

## §3.41 Native driver側64パート上限との比較

`native_driver::PARTS=64`（`src/xg/native_driver.h` 37行）。`fill_meter(dst,n)` は `s.part>=n` のslotを除外する汎用実装だが、現在の呼び出しは `fill_meter(m_meter_lv,16)`。つまりdriver側の64パート上限ではなく、呼び出し側が16に切っている。

さらにFirmware meter書き込みは `part<16`、Firmware値mergeと平滑化も16回ループ。64パートの内部値を保持する改修では、これらの配列容量・ガード・ループ上限を一緒に見直す必要がある。LCDキャッシュ `m_meter_cell` は表示文字用なので数値配列と同列に拡張しない。

**結論:** 内部64パートメーター化とLCD表示64パート化は別課題。前者は配列・集計・merge・smoothingの境界修正、後者は現行8列表示を踏まえた選択／ページ方式の設計が必要。調査のみ実施し、ソースコードは未変更。


## §3.42 Firmware ROM側mode byteと16／32 index処理（2026-12-07）

ROM chunk `0x0D0000-0x0D3FFF`（blob SHA `f95559f2f0a4a7fb7a00bac6e4a6281c5f03f5c7`）を追加解析した。

`0x0D10B4～0x0D10FE` はRAM byte `0x0042158D` により処理を分岐する。

- mode 0: `0x0D136A`、R4=16、local index 0～15
- mode 1: `0x0D16A0`、16回。selector `0x0042158F`からsource bank offset 0または16を選択（selector>=64ではoffset 0）
- mode 2: `0x0D1F04`、固定16回
- mode 3: `0x0D136A`、R4=32、local index 0～31

mode 0/3のselector bank offsetは、selector<64なら `floor(selector/R4)*R4`。従ってmode 0はoffset 0/16/32/48、mode 3は0/32となる。work/smoothing RAMとして `0x0043E240` と `0x0043E282` が使われるが、Native側配列との厳密な構造対応やLCDへの最終反映は未確定。

**注意:** Firmware ROMに32 local indexのmodeがある事実は、Bパート表示が可能であることの直接証拠ではない。selector modeのユーザー操作上の意味、RAM領域の構造、LCD表示への最終反映を引き続き調べる。


## §3.43 mode byteの2つの設定経路と第2 dispatcher（2026-12-07）

ROM chunk `0x0D0000-0x0D3FFF` の追加追跡で、`0x0042158D` の設定経路を2つ確認した。

1. `0x0D0BA8～0x0D0C36`: 入力R4を検証し、3以上を拒否してから `0x0042158D` へ書く。したがってこのsetterが設定する値は0～2。
2. `0x0D3E48～0x0D3EDA`: `0x00115F62` の値が0～3のtable entryに入ると `0x0D3ED4) へ到達し、そのbyte値を `0x0042158D` に書く。こちらはmode 3も設定し得る。ただし値0～3を生成する上流操作は未確定。

また、同じmode byteを読む第2 dispatcher `0x0D126C` を確認した。mode 0/1/2はそれぞれ `0x0D136A` / `0x0D16A0` / `0x0D1F04` だが、mode 3は `0x0D12DA` の別処理へ分岐する。従って、先に確認した `0x0D10B4` dispatcherでmode 3がR4=32を `0x0D136A` に渡す事実を、全てのmode 3経路へ一般化してはいけない。

さらにselector `0x0042158F` を更新する `0x0D0C40～0x0D0C8A` は別経路であり、入力R14の上限65、state=55時の64以上拒否がある。mode byteとselector byteは別々の制御値である。


## §3.44 重要訂正：0x00115F62はmode値ではなく関数コード

ROM chunk `0x114000-0x117FFF` で `0x00115F62` を確認したところ、先頭は命令 `4F22 STS.L PR,@-R15`。R4を一時保存し、RAM `0x0043E8AE` を `AND #248` した後、保存したR4をORして書き戻し、`0x00116020` を呼ぶ関数である。つまりbyte値変数ではなくコード入口であり、mode byte `0x0042158D` と同じものではない。

## §3.45 0x0D3E48 table経路からmode 3を設定するという推定を撤回

`0x0D3E46` でR14へ `0x00115F62` をロードし、`0x0D3E4A` で先頭byteを読む。静的ROM dumpの先頭byteは命令word `0x4F22` の `0x4F`（79）であり、`CMP/HS #36` により `0x0D3F18` へ分岐するため、静的ROM像ではtable dispatchへ進まない。

`0x0D3F18` はR12を `@R14` へ書こうとするが、R14はコード入口アドレス。ROM shadow／RAM overlay等の実機memory mappingとwrite反映は未確認。従ってtableのentry 0～3をmode 0～3の設定経路とみなした前回の推定は撤回する。mode 3の確実な設定元は未確認。

## §3.46 mode byte 0x0042158Dの確認済み更新／復元

追加で確認した更新経路:

- `0x0CFBF8～0x0CFB02`: 初期化で `0x0042158D` と退避用byte `0x0042158E` を0にする。
- `0x0CBE6C～0x0CBE70`: 条件成立時に `0x0042158D=0)。
- `0x0D0BA8～0x0D0C36`: mode setterは入力3以上を拒否し、0～2を書き込む。
- `0x1083EC～0x108400`: 現在のmodeを `0x0042158E` に退避してから `0x0042158D=2)。
- `0x0C50DC～0x0C50E2`、`0x0CF600～0x0CF606`、`0x108514～0x10851A`: `0x0042158E` から `0x0042158D` へ復元。

現時点の確認範囲では、mode 0/2と退避値復元は追えたが、mode 3を実際に設定する確実なstoreは見つかっていない。dispatcherにmode 3分岐があることと、mode 3へ到達する設定経路が確認できたことは別である。


補足: helperは `AND #248` の後にR4をそのままORし、R4自体を `&7` でマスクしていない。R4が0～7なら下位3bitの更新として説明できるが、R4=8等では他bitもセットされ得る。関数名・引数の有効範囲は未確定。
