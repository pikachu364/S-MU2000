# 技術索引 — アドレス・関数・データ構造

この文書は、調査対象を見つけるための索引である。命令列の説明や長い証拠本文は重複させず、該当するテーマ別資料へ案内する。

## 1. 状態RAM・モード

| アドレス | 現在確認できる用途 | 状態・注意 | 詳細 |
|---|---|---|---|
| `0x0042158D` | PLAY表示モード値 | 0=16、1=32、2=64を確認 | [01 §20.51](01-display-and-meter-core.md) |
| `0x0042158F` | PART＋ snapshotで`00/10/20/30/40/41`。`40/41`とLCD bufferの`A/D1/A/D2`表示が同時点で対応 | MIDI part番号との対応、0始まり／1始まりは未確定 | [01 §21.24.50、§21.24.57](01-display-and-meter-core.md) |
| `0x0042159F` | `0x0042158F` の保存値候補 | 保存・復元経路を確認。用途の全体像は未確定 | [01 §21.20](01-display-and-meter-core.md) |
| `0x00421C40–0x00421C47` | 状態領域候補 | スナップショット値と更新経路の一部を確認。各byteの意味は未確定 | [01 §20.53～§20.54](01-display-and-meter-core.md) |
| `0x00421F08` | 関連状態byte候補 | スナップショットと参照経路の一部を確認。意味は未確定 | [01 §20.53～§20.54](01-display-and-meter-core.md) |
| `0x00421F7C–0x0042347B` | 64×84-byte strideのrecord block。ROM reader/populate参照を5 chunkで確認 | record fieldの意味、offset`0x3F`のwriter／reader | [01 §21.24.56、§21.24.59](01-display-and-meter-core.md) |
| `0x004226BC`／`0x004226BE` | 状態・差分計算に使われる値 | 値の確認と参照を確認。製品上の意味は未確定 | [01 §20.56、§20.47.11](01-display-and-meter-core.md) |
| `0x004226BD` | A14/A20/A2A wrapperが0をstore。別routine `0x0012EE40`が条件成立時に1をstoreし、`0x0012ED52`／`0x0012EE64`がread | flagの製品上の意味、writer/reader全体、A20選択条件との関係は未確定 | [09 Round 22](09-132aa8-caller-record-pointer.md) |
| `0x00402DD8` | `src/xg/ram.h` の `METER_SRC=0x2DD8`（RAM base `0x00400000`からのoffset）。source comment上は16パート分のmeter source。6件PART+系列は同一値、4件legacy boot/play系列はsnapshot間で変化 | ROM listing全126 chunkで`0x00402DD8`の完全な直接literal xrefは未検出。`0x0D0000–0x0D3FFF`ではE240 writerとE282平均化の直接literal／命令列を確認。`0x00402DD8`との接続、base+offset／computed／indirect access、値の意味は未確定 | [44-round97](44-round97-64part-meter-runtime-capture-plan.md)、[45-round98](45-round98-00402dd8-full-rom-literal-xref-audit.md) |
| `0x0043DE50–0x0043DE52` | `0x0042158F`／モード値の生成入力 | writer候補・初期化候補を確認。各byteの意味は未確定 | [01 §21.21、§21.24.47](01-display-and-meter-core.md) |
| `0x0043E23A` | `0x000F9F4C` が `0x000D0C92` の戻りpointer `+1` byteをstore。mode5/index6ではentry `0x001D2744` のword `0x003A` により値 `0x3A` を生成可能 | DFF8/DFFAのwriterと上位caller、実機到達条件 | [01 §21.24.17–18](01-display-and-meter-core.md)、[22 §10.21.6–10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0043DC99–0x0043DD10` | LCD表示用40byte領域、backup、alternate。保存snapshotでは各40byteが相互一致 | 操作時の実画面との同期、buffer選択条件 | [01 §21.8、§21.24.57](01-display-and-meter-core.md) |

## 1.1 PART selector：入力・処理・出力の関係

アドレスを個別に読む前に、PART操作側から表示処理までの接続を確認する。実線はlistingで確認済み、破線はruntime caller／pointer生成元が未確認である。

```mermaid
flowchart TD
  OP["PART+ / PART-"] -. "動的caller未確認" .-> CB["callback / runtime dispatch"]
  CB -. "entry選択・R4設定元未確認" .-> ENTRY["0x0012CFB8"]
  CB -. "record base生成元未確認" .-> RP["record pointer"]
  RP --> READ["record + 0xF6 read"]
  ENTRY --> READ
  READ --> H["0x000D0C40"]
  H --> S["0x0042158F selector store"]
  S --> P16["16 mode: 0x000D136A<br/>bank 0/16/32/48"]
  S --> P32["32 mode: 0x000D16A0<br/>bank 0/32"]
  MODE["0x0042158D mode byte"] --> M{"16 / 32 / 64"}
  M --> P16
  M --> P32
  M --> P64["64 mode: 0x000D1F04<br/>64-entry scan"]
```

| アドレス | 入力 | 処理 | 出力 |
|---|---|---|---|
| `0x0012CFB8` | caller-provided record pointer | `record+0xF6` byteを読む | `0x000D0C40`へtail dispatch |
| `0x000D0C40` | R4のbyte | R4→R14、helper／range／state gate | 条件成立時 `0x0042158F` store |
| `0x0042158F` | selector writer | 16／32 modeのbank offsetを指定 | `0x000D136A`／`0x000D16A0`で参照 |
| `0x0042158D` | display mode state | 16／32／64の表示routineを選択 | `0x000D136A`／`0x000D16A0`／`0x000D1F04` |

64 modeの走査は`0x0042158F`のbank選択とは別経路。PART操作→callback→dispatchの接続、record pointer生成元、`+0xF6` writerは未確認。詳しいノードごとの説明は [01-display-and-meter-core.md](01-display-and-meter-core.md) §1.6、[08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) を参照する。

| `0x01070604` | 4 Store site: `0x00136892`（`0x01000000`初期値）、`0x001377EE`（`0x0106BE04+index*36+0x10`）、`0x00138C88`（R12計算値）、`0x001390B2`（record +0xF6..+0xFA packed value + `0x01000000`） | 複数形式で更新される。単一用途pointerと断定不可。phase共有・排他・lifetime未確認 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x01070608` | `0x00136896` が `0x01100000` をstore。`0x01070604` とrange/current-end風の演算に使用 | 全reader／writerと用途は未確定 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |

## 2. Firmwareの64件レコード・候補レコード

| アドレス／構造 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x00424364` | 128-slot／stride `0x94` linked-list node pool。node`+0x20`=list header/owner pointer、`+0x24`=next link。7 snapshot全128 ownerが`0x00428D64 + index*0x134`を指す | node list topologyの実行時状態、各nodeの製品上の用途 | [09 Round 21](09-132aa8-caller-record-pointer.md) |
| `0x00428D64` | 64件・stride `0x0134`。`+0xDB`=mapping-key candidate、`+0xEC`=mapping、`+0xED`=index、`+0x12E`=meter scale input。ROM table `0x001F528C`の先頭64 bytesはlogical index→physical record ordinalを変換し、C++ `part_base(p)`のchannel10-first配置と一致 | fieldの製品上の意味、別record familyにも同じordinalを適用できるか | [01 §20.57～§20.58、§21.24.54、§21.24.56](01-display-and-meter-core.md)、[19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[44-round97](44-round97-64part-meter-runtime-capture-plan.md) |
| `0x0042104E` | 3件候補レコード、stride `0x10` | 識別情報と値の製品上の意味 | [01 §20.47.9、§21.10～§21.12](01-display-and-meter-core.md) |
| `0x0041F788` | 候補レコードと照合される識別情報、stride `0x0841` | テーブルwriterと識別IDの意味 | [01 §20.47.9、§21.10～§21.13](01-display-and-meter-core.md) |

## 3. Firmware処理関数

| 関数 | 確認できた処理 | 未確定事項・注意 | 詳細 |
|---|---|---|---|
| `native_driver::rcv_part()` | `port*16+channel`を作り、64 logical partの `part_base(p)+0x04` assignment byteを照合。unique matchはp、no matchは-1、multiple matchは-2 | runtime assignmentとROM record ordinal／mapping indexの対応 | [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md) |
| `native_driver::fill_meter()`／`meter_of()` | Native slotのpart／velocity／on-release状態を走査し、同一part最大値を計算。値は `(velocity*(PART_GAIN-1))>>7` を127 clamp | waveform peakではなく、Native側のvelocity×part-gain level。16件呼出し制限 | [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md) |
| `0x000D16A0` | 32件走査。part offset0／32を選択し、表示buffer index17～33へ配置（LCD 2行目1～17列） | `0x0042158F`の操作上の意味、GUI A/B/C/Dラベルとの対応 | [01 §20.47.5、§21.24.67](01-display-and-meter-core.md) |
| `0x000C0BDA` | part index16以上は0を返す。16未満では3 slotのactive／PartAssign一致を検索 | 16未満の候補判定と64件record fallbackの使い分け | [01 §21.10.1、§21.24.72](01-display-and-meter-core.md) |
| `0x000D151C` | 0x000C0BDA不一致時、R9[R12+R14]のrecord source byteを0x0043E240[R14]へ供給 | 0x001F528C map値とrecord+0x131の意味 | [01 §21.24.72](01-display-and-meter-core.md) |
| `0x001291BE` | `0x001F528C`の64-byte permutationを64件走査し、全recordの`+0x131`をlogical index順にlocal bufferへ展開 | logical orderとpanel/MIDI/A-D表記の対応、record+0x131の意味 | [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) |
| `0x000D152C`／`0x000D156E` | `0x0043E00C` gateに基づく`0x0043E240[index]`のstep update。条件成立時+8、上限127 | gate byteのwriter／意味、非ゼロ時の実機挙動 | [01 §21.24.71](01-display-and-meter-core.md) |
| `0x000D1574`／`0x000D1588` | 16-mode loopで`0x0043E240+index`と`0x0043E282+index`を平均し、後者へ書き戻す。indexは0～15 | `0x0043E240`の全writer、入力byteの製品上の意味 | [01 §21.24.70](01-display-and-meter-core.md) |
| `0x000D136A` | 16-mode callerはR4=16。selector `0x0042158F`からbank offset 0/16/32/48を作り、`0x001291BE`の64-byte map bufferから16件を選択。2組の17×17 tableでupper/lower LCD buffer byteを選択・比較し、必要時に両source bufferを更新 | bank 0～3とA/B/C/Dの対応、CGRAM glyphの見た目・意味 | [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) §7、[20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md)、[01 §21.24.73–§21.24.74](01-display-and-meter-core.md) |
| `0x000CEE76` | RAM `0x0043E098 + (u8)R4` のbyteを返すhelper。16-mode pathではR4=R14+R12 | `0x0043E098` lookup gateの意味 | [01 §21.24.69～§21.24.70](01-display-and-meter-core.md) |
| `0x0014523C` | DIV0S／DIV1列によるsoftware division helper。16-mode pathのselector計算に使用 | 呼び出し元での除数・商の製品上の意味 | [01 §21.24.69](01-display-and-meter-core.md) |
| `0x000D1F04` | 64-mode routine。display index0～63に加え、E240/E282 index0～63をloop処理 | GUI A/B/C/D labelの意味、各meter store branch条件 | [01 §21.16～§21.18、§21.24.67](01-display-and-meter-core.md)、[47 Round 100](47-round100-64mode-e240-e282-64index-loop.md) |
| `0x000C0B96` | 3 slotのactive／part assignment一致時、`2*R5`をslot+`0x0C`へstore。唯一の直接tail-call siteは`0x00132B48` | R6=note velocityは強い推定だが未確定。record base／上位callerも未確定 | [01 §21.24.54、§21.24.60](01-display-and-meter-core.md) |
| `0x000C0C18` | 3 slotのactive／part assignment一致時の`word[slot+0x0C]`最大値を選択し、`0x001294E8`へ渡す | meter候補値の単位・イベント種別 | [01 §20.47.9、§21.24.54、§21.24.60](01-display-and-meter-core.md) |
| `0x001294E8` | index変換、64境界検査、レコード参照、clampと係数演算 | 戻り値の製品上の意味 | [01 §20.47.11](01-display-and-meter-core.md) |
| `0x000D3ED4` | `0x0043DE50`／`0x0043DE52` を使い `0x0042158F` を生成 | 入力byteのwriter・操作条件・番号体系 | [01 §21.21、§21.24.47](01-display-and-meter-core.md) |
| `0x000CA0D0` | R4→`0x0043DE50`、R5→`0x0043DE51`、条件付きでR5→`0x0043DE53+R4` | 上位caller・record fieldの意味・PART操作との対応 | [01 §21.21、§21.24.47](01-display-and-meter-core.md) |
| `0x000FA104` | R14を`0x0043DE52`へstore | R14の生成元・上位caller・値の意味 | [01 §21.21、§21.24.47](01-display-and-meter-core.md) |
| `0x000D0C40`／`0x000D0C8A` | `0x000D0C8A`はstore命令。明示dispatchは`0x0012CFB8`からで、`byte[record+0xF6]`→R4→R14の経路を確認 | 上位caller、record base生成元、+0xF6 writer、PART操作との動的接続 | [01 §21.24.75、§21.24.79](01-display-and-meter-core.md) |
| `0x000D0C40` 系 | 条件付きwriter経路。`0x12CFB8` delay slotからrecord+`0xF6` byteをR4へ渡す | handlerを選ぶ上位caller、record baseの生成元、操作との対応 | [01 §21.24.50、§21.24.58](01-display-and-meter-core.md) |
| `0x0012CF9A` | record+`0xDE/+0xDD/+0xF6`からR4/R5を生成し`0x000CA0D0`へtail-call。独立entry | 上位caller、record fieldの意味 | [01 §21.24.78](01-display-and-meter-core.md) |
| `0x0012CFB8` | record+`0xF6`をR4へ読み`0x000D0C40`へtail-call。現時点で唯一の明示dispatch site | 上位caller／runtime dispatch選択元、record base生成元、+0xF6 writer | [01 §21.24.79](01-display-and-meter-core.md) |
| `0x001396B4` | R4基点の`+0xF6..+0x115`へ32 byteを書き込むloop。`+0xDB`をindex材料に`0x0106AC00` tableから16 wordを取得し、7-bit単位に分割 | 全caller監査、R4が64件record配列を指すか、tableの生成元・実データ | [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) |
| `0x0013A3BC` | `R4+0xF6`を`R4+0xC0`へpointerとして保存し、`0x001396B4`をcall | 上位caller、R4の生成元、`0x0012CFB8`のrecord baseとの同一性 | [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) |
| `0x00132A20` | A20 wrapper。`0x004226BD=0`をstoreしてAA8へbranch。R4/R5/R6は変更しない | A20を選ぶdispatcher／登録元、入口引数の実行時値 | [09 Round 22](09-132aa8-caller-record-pointer.md) |
| `0x00132AA8` | R4=part record pointer。特定branchでC04→ECE0→F5A0へ渡され、0x94 node poolのowner+0x20にstore。7 snapshot全128 ownerは`0x00428D64 + index*0x134` | A20上位caller／callback選択、入口R4の具体的index生成、R5/R6の製品上の意味 | [01 §21.24.60](01-display-and-meter-core.md)、[09 Round 21](09-132aa8-caller-record-pointer.md) |
| `0x000D2A96`／`0x000D2B12` | index64／65補助値の計算 | 出力値・表示項目の意味 | [01 §21.19](01-display-and-meter-core.md) |

| `0x00136870`／`0x00136892` | 512-count loop後に `[0x01070604]=0x01000000`、`[0x01070608]=0x01100000` を初期化。`0x00135994` が `0x001359A8` でindirect call | `0x00135994` の上位caller・実行phase未確認 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001377D6`／`0x001377EE` | `0x0106BE04+index*36+0x10` のwordを `[0x01070604]` へstore | 上位caller・R4 indexの生成元未確認 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00138C34`／`0x00138C88` | `0x00138DA0` のloop最終返値R12を `[0x01070604]` へstore。既知caller routineは `0x001132DE`／`0x001382C6`／`0x001383BC`（JSR callsite: `0x001132E2`／`0x001383A0`／`0x001383D6`） | callerの上位経路、R12生成元、zero iteration時の値は未確定 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0013909E`／`0x001390B2` | record `+0xF6..+0xFA` をpackしtagを加えて `[0x01070604]` へstore | routine callerと `0x001390BC` readerとの実行順序未確認 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001390BC`／`0x00139C00` | globalをreadしてrecord `+0xF7..+0xFA` をunpack。既知callsite `0x0013A13A` | pack writerと同一record baseか、同じphaseか未確認 | [21](21-record-f6-writer-and-base-followup.md)、[22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001132DE` | R12を変更せず `0x00138C34` へindirect JSR。call後に `0x0043E23A==0x54` を判定 | 上位caller・R12 entry値の生成元。indirect dispatch未監査 | [22 Round 68-A](22-global-01070604-store-paths-and-dispatch-followup.md) |

## 4. Native Engine・LCD

| 項目 | 現状 | 詳細 |
|---|---|---|
| `fill_meter(m_meter_lv, 16)` | Native Engine集計が16件に制限 | [01 §21.2](01-display-and-meter-core.md) |
| `m_fw_notes[64]` | Firmware発音数配列は64要素 | [01 §21.3](01-display-and-meter-core.md) |
| `m_fw_meter[16]`／`m_fw_meter_at[16]` | Firmware音量・更新時刻配列は16要素 | [01 §21.3](01-display-and-meter-core.md) |
| `m_meter_lv[16]`／`m_meter_smooth[16]` | Native音量・平滑化配列は16要素 | [01 §21.2、§21.4](01-display-and-meter-core.md) |
| `m_meter_cell[16]` | LCDセル描画状態・所有権。音量配列ではない | [01 §21.4](01-display-and-meter-core.md) |
| 40byte表示バッファ | index0～39とLCD DDRAM相当アドレスの対応を確認。0～16はrow1 col1～17、17～33はrow2 col1～17 | [01 §21.8、§21.24.67](01-display-and-meter-core.md)、[02 LCD/CGRAM](02-lcd-cgram-pipeline.md) |

## 5. プラグインボードの音量情報

| 対象 | 確認できたこと | 注意 | 詳細 |
|---|---|---|---|
| SCI4 chan 3 / `0xF00000–0xF0003F` | 実機PLGボードとのSysEx送受信。パラメーター値の問い合わせ形式を確認 | 音声ピーク専用問い合わせは未確認 | [05 §1](05-plugin-board-volume-path.md) |
| `mu2000::vb16_mix()` / `vb_chan::peak` | 仮想マルチパートボードのdry左右ピークを保持 | 最終出力・エフェクト戻りのピークではない | [05 §2.2](05-plugin-board-volume-path.md) |
| `mu2000::board_parts()` / `board_part::level` | 16チャンネルのピークをGUIへ渡し、取得ごとに0.6倍 | マルチパート仮想ボード用 | [05 §2.3](05-plugin-board-volume-path.md) |
| `overview::board_row()` のVEL | `note_ons`／`velocity`由来の活動表示 | 音声ピークではない | [05 §2.4](05-plugin-board-volume-path.md) |
| `board_panes::board_parts_pane()` のLevel | `board_part.level`由来の音声ピーク表示 | dry左右ピーク | [05 §2.4](05-plugin-board-volume-path.md) |
| `mu2000::vb1_mix()` / `vb_slot` | 1パート型仮想ボードの音声を外部バスへ加算 | 同じピーク保持・取得経路は未確認 | [05 §2.4](05-plugin-board-volume-path.md) |\n| SWP30 slave MELO 18/19 | PLG1～3コネクターの音声入力0/1へ接続 | 実機波形・電気形式は未確認 | [06 §4.1](06-body-plugin-signal-path.md) |\n| PLG output 0 → MELI 10–15 | PLG1/2/3の音声出力をSWP30 slaveへ戻す | 最終MEGルーティングは別途追跡 | [06 §4.2–4.3](06-body-plugin-signal-path.md) |\n| `mu2000::set_external_audio()` | 仮想ボード音声をSWP30のMEG入力m20–m2fへ渡す | 実機PLGコネクター配線の再現ではない | [06 §5](06-body-plugin-signal-path.md) |

## 6. Voice・周辺Firmware

| 対象 | 確認できたこと | 注意 | 詳細 |
|---|---|---|---|
| `0x01054E00` | Voiceレコード基点、stride `0x15E`、初期化256件 | メーターとの直接接続は未確認 | [04 §20.63～§20.68](04-voice-records.md) |
| `0x0013585C` | 8byte読み出し／既定データコピー | メーター接続は未確認 | [01 §20.52、§20.55](01-display-and-meter-core.md) |
| `0x0010FFCC` | 状態更新・複数呼び出し元 | メーター接続は未確認 | [04 §20.68](04-voice-records.md)、[03 Firmware](03-firmware-state-and-tables.md) |

## 7. private-dataダンプの参照

ROM/RAMダンプの実体は、private-dataリポジトリの `ram-dumps/` に保管する。参照対象は、(A) 全体逆アセンブル原本、(B) 16KB固定アドレス分割チャンク、(D) 実機RAMのバイナリsnapshotである。(C) 個別アドレス範囲の抽出テキストは不要と判断し、削除予定。削除作業が完了するまでは保管先に残っている可能性があるが、今後の調査・参照先としては使用しない。まずディレクトリREADMEとmanifestで対象ファイルを特定する。

### 7.1 最初に確認する案内・一覧

- [private-data: ram-dumps ディレクトリ](https://github.com/pikachu364/S-MU2000-private-data/tree/data/split-rom-dump-0x4000/ram-dumps) — 現在のファイル配置。
- [ram-dumps/README.md](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/README.md) — 読み込み順、原本・固定幅チャンク・snapshotの区別、分割状況、未確定事項。個別抽出テキストは削除予定であり、参照対象にしない。
- [ram-dumps/manifest.json](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/manifest.json) — ルート直下のファイル一覧、サイズ、Git blob ID。個別ファイルの所在確認に使う。
- [chunks-0x4000-README.md](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-README.md) — 固定幅チャンクの読み方、アドレス窓、読み込み手順。
- [chunks-0x4000-manifest.json](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-manifest.json) — 元の `0x00000000-0x160000.txt` から生成したチャンク情報。
- [chunks-0x4000-0x160000-0x1F6000-manifest.json](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x160000-0x1F6000-manifest.json) — 続きの `0x160000-0x96000.txt` から生成したチャンク情報。

### 7.2 全体逆アセンブル原本

- [元の全体逆アセンブル: 0x00000000-0x160000.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/0x00000000-0x160000.txt) — 先行する大きなテキスト原本。分割生成元として保持し、通常は全体をチャットへ読み込まない。
- [続きの逆アセンブル: 0x160000-0x96000.txt](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/0x160000-0x96000.txt) — 先行原本の後ろに続く範囲。固定幅チャンクの後半の生成元。

### 7.3 16KB固定アドレス分割チャンク（通常のROMコード参照先）

チャンクは16KB（`0x4000` byte）単位の固定アドレス窓であり、関数単位・意味単位の分割ではない。現在は4ディレクトリ、合計126チャンクで構成される。各ディレクトリに `README.md` と `manifest.json` がある。

| アドレス区間（開始含む・終了含まない） | ディレクトリ |
|---|---|
| `[0x00000000, 0x00080000)` | [chunks-0x4000-0x00000000-0x00080000](https://github.com/pikachu364/S-MU2000-private-data/tree/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00000000-0x00080000) |
| `[0x00080000, 0x00100000)` | [chunks-0x4000-0x00080000-0x00100000](https://github.com/pikachu364/S-MU2000-private-data/tree/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00080000-0x00100000) |
| `[0x00100000, 0x00180000)` | [chunks-0x4000-0x00100000-0x00180000](https://github.com/pikachu364/S-MU2000-private-data/tree/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00100000-0x00180000) |
| `[0x00180000, 0x001F6000)` | [chunks-0x4000-0x00180000-0x00200000](https://github.com/pikachu364/S-MU2000-private-data/tree/data/split-rom-dump-0x4000/ram-dumps/chunks-0x4000-0x00180000-0x00200000) |

参照手順:

1. 調べるROMアドレスを含む区間のディレクトリを選ぶ。
2. そのディレクトリの `README.md` と `manifest.json` でファイル名・正確な範囲・行数・サイズ・hashを確認する。
3. 該当するチャンクだけを読む。
4. 関数やテーブルがチャンク境界をまたぐ場合に限り、隣接チャンクを追加する。
5. caller/callee、参照テーブル、関連RAM範囲が必要になった時点で、それらの範囲を追加する。

チャンクのファイル名は表示上の最終アドレスを含む。manifestの区間表記は開始アドレスを含み、終了アドレスを含まない。チャンク境界は関数境界ではないため、ファイル名だけで関数全体が収まると判断しない。

### 7.4 個別アドレス範囲の抽出テキスト（削除予定・参照対象外）

個別アドレス範囲の抽出テキストは、全体原本および16KB固定アドレス分割チャンクがあれば調査上不要であるため、削除する予定。削除が完了するまではprivate-dataリポジトリ内にファイルが残っている可能性があるが、今後の解析ではこれらを参照元・根拠として使用しない。

必要なアドレス範囲を確認するときは、16KB固定アドレス分割チャンクを使用する。チャンク境界をまたぐ場合は隣接チャンクを追加し、元アドレスと範囲をmanifestで確認する。個別抽出ファイルの一覧や具体的なファイル名は、削除予定のため本索引には掲載しない。

### 7.5 実機RAMのバイナリsnapshot

snapshotは逆アセンブルテキストとは別の証拠であり、バイナリのまま扱う。ファイル名だけから取得条件や内部状態の意味を断定しない。

- 基本snapshot: [boot-check.bin](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/boot-check.bin)、[play1-check.bin](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/play1-check.bin)、[play2-check.bin](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/play2-check.bin)、[play3-check.bin](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/play3-check.bin)。現在のREADMEでは、これらの正確な取得条件は記録されていない。
- PART+操作系列: `baseline-before-part-00.bin`、`after-part-plus-16.bin`、`after-part-plus-32.bin`、`after-part-plus-48.bin`、`after-part-plus-64.bin`、`after-part-plus-65.bin`。各ファイルの観測ラベル、RAM `0x0042158F` の観測値、hash差分、未確認事項は [ram-dumps/README.md のPART-operation RAM snapshots節](https://github.com/pikachu364/S-MU2000-private-data/blob/data/split-rom-dump-0x4000/ram-dumps/README.md) とmanifestを参照する。前面表示ラベルはユーザー報告の観測であり、ROM/RAMから独立にデコード済みの意味ではない。

### 7.6 取り扱い上のルール

- まず `ram-dumps/README.md` とmanifestを読み、ファイルの種類・由来・状態を確認する。
- 通常のコード調査では固定アドレスチャンクを優先し、24MB級の全体原本をチャットへ丸ごと読み込まない。
- 必要なチャンクだけを読み、関数境界・データ参照に応じて範囲を狭める。隣接チャンクは境界をまたぐ場合だけ追加する。
- バイナリsnapshot、全体逆アセンブル原本、固定幅チャンクを同一種類の資料として扱わない。個別範囲抽出物は削除予定であり、調査資料として使用しない。
- 調査ノートにはprivate-data内の正確なパス、アドレス範囲、必要に応じてmanifestのhashを記録する。ダンプ本文を公開側の調査文書へ転載しない。
- このリポジトリはprivate-data保管先である。ダンプ本文やバイナリをpublic側のS-MU2000リポジトリへコピーしない。
- 分割・抽出の整理は進行中である。READMEやmanifestに記録されていない生成条件、意味分類、取得条件を推測で補わない。

## 8. 参照時の注意

- アドレスの短縮表記（例: `0x42158F`）と完全表記（例: `0x0042158F`）を混在させても同一アドレスとして扱うが、文書では原則8桁表記に統一する。
- 関数の入口・呼び出し先・writer/readerの候補を、確認済みの全経路と混同しない。
- 各表の「確認できたこと」は命令列で観察した内容であり、製品上の意味を確定したとは限らない。


### writer dispatch関連（2026-12-07追加）

| ROM位置 | 確認できた動作 | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x0012CF9A`／`0x0012CFB8` | `0x0012CF9A`はrecord offset `0xDE`／`0xDD`由来のR4／R5を生成し`0x000CA0D0`へtail jump。`0x0012CFB8`は`record+0xF6`をR4へ読み`0x000D0C40`へtail jump | 両entryの上位caller、record base生成元、field writer | [01 §21.24.78～§21.24.79](01-display-and-meter-core.md) |
| `0x0012CFB2`／`0x0012CFB4` | `0x000CA0D0` へ間接tail jump。R4／R5を直前のレコードfieldから生成 | PART操作との対応 | [01 §21.23](01-display-and-meter-core.md) |
| `0x0012CFBA`／`0x0012CFBC` | `0x0012CFBA`はliteral`0x000D0C40`、`0x0012CFBC`はtail JMP。delay slot`0x0012CFBE`で`byte[record+0xF6]`をR4へ設定 | stubの上位caller、record base生成元、+0xF6 writer | [01 §21.24.79](01-display-and-meter-core.md) |

## BパートMIDI受信・音量経路（2026-12-07追加）
| 対象 | 参照先 | 確認内容 |
|---|---|---|
| `native_driver::rcv_part()` | `src/xg/native_driver.h` | `port*16+ch` とRAM `part_base(p)+0x04` による受信先解決 |
| `native_driver::fill_meter()` | `src/xg/native_driver.h` | 引数 `n` 以上のslot indexを除外。現行 `n=16` |
| MIDIイベント受信 | `src/mu2000.cpp` | `rcv_part()` 戻り値をNativeイベント／Firmware発音管理へ渡す |
| Firmware発音音量記録 | `src/mu2000.cpp`, `src/mu2000.h` | `m_fw_notes[64]` と `m_fw_meter[16]` の範囲差 |
| 合成・平滑化 | `src/mu2000.cpp`, `src/mu2000.h` | `m_meter_lv[16]`／`m_meter_smooth[16]` の16要素処理 |
| 詳細解析 | [01-display-and-meter-core.md](01-display-and-meter-core.md) §21.24 | B index割り当てと音量経路の照合 |
| 現在の結論 | [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.9 | 既定B index 16～31は正しいが後段音量経路が16要素制限 |


## 4.1 C++ Nativeメーター配列・参照監査（2026-12-08）

| 対象 | 確認できたこと | 注意 | 詳細 |
|---|---|---|---|
| `m_meter_lv[16]`／`m_meter_smooth[16]` | Native値・平滑化値。64件化には配列・更新loopが必要 | LCD描画は別設計 | [01 §21.24.45](01-display-and-meter-core.md) |
| `m_fw_meter[16]`／`m_fw_meter_at[16]` | Firmware委譲値と記録時刻。保持期限4秒 | 64件化時はnote-on添字条件も変更 | [01 §21.24.45](01-display-and-meter-core.md) |
| `m_fw_notes[64]` | Firmware発音数は既に64件 | note処理の負値guard後にアクセス | [01 §21.24.45](01-display-and-meter-core.md) |
| `native_driver::fill_meter(dst,n)` | n件初期化、slot index check、release tailを含む最大値集計 | nとdestination容量はcaller契約 | [01 §21.24.45](01-display-and-meter-core.md) |
| `m_meter_cell[16]`／`draw_meter()` | LCD上下8セルの文字cache・所有権 | 音量値配列ではなく16セル固定 | [01 §21.24.45](01-display-and-meter-core.md) |
| Firmware ROM `0x000D1F04` | index 0..63の64件処理 | `0x0043E240`／`0x0043E282`の製品上の意味は未確定 | [01 §21.24.38、§21.24.45](01-display-and-meter-core.md) |


| `0x000D3D1C` | R14=DE50 pointer、R4=DE52 pointerを設定。DE52を非0時に1減算し、2158F/2158Dを生成 | 上位caller・実機での到達条件・PART番号との対応 | [01 §21.24.48](01-display-and-meter-core.md) |
| `0x000F9EC4` | R14=0を設定する関数。内部の`0x000FA104`がDE52へ0をstore | 上位caller・clear実行条件・他writerの網羅 | [01 §21.24.48](01-display-and-meter-core.md) |
| `0x000CA0EA` | DE53..DE76の36byteを3byte単位で初期化 | 初期化関数の全caller・起動条件 | [01 §21.24.48](01-display-and-meter-core.md) |

| `0x0012CFB2` → `0x000CA0D0` | record byte計算後のR4/R5をDE50/DE51/DE53 writerへtail-callで渡す | record意味・上位caller・PART操作対応 | [01 §21.24.49](01-display-and-meter-core.md) |
| `0x000D3F46..0x000D3F74` | DE51/DE50を参照し、DE50 index tableからE2C9を更新する別処理 | blockの上位caller・DE5Cの意味 | [01 §21.24.49](01-display-and-meter-core.md) |

## 2026-12-08 RAM動的照合の索引追加

| 対象 | 今回確認した内容 | 詳細 |
|---|---|---|
| `0x0042158F` | PART＋snapshotで `00/10/20/30/40/41` の値列を確認。LCD番号の基準は未確定 | [01 §21.24.50](01-display-and-meter-core.md) |
| `0x0042158D`／`0x0042158E` | PART＋snapshotの7点でともに `00` | [01 §21.24.50](01-display-and-meter-core.md) |
| `0x000D0C40`／`0x000D0C8A` | E23A状態とR14の条件に従う2158F writer候補。状態0もstoreへ合流 | [01 §21.24.50](01-display-and-meter-core.md) |
| `0x0043E23A` | PART＋系列snapshotで全点 `00`。D0C40の状態分岐byte | [01 §21.24.50](01-display-and-meter-core.md) |
| `0x0043DE50..0x0043DE76` | snapshotでDE50..53=`FF 00 00 00`、DE53..76は全zero | [01 §21.24.50](01-display-and-meter-core.md) |
| `0x0043E00C` | 新7 snapshot内では64 byte不変。旧4 snapshotと先頭16 byteが異なり、用途未確定 | [01 §21.24.50](01-display-and-meter-core.md) |
| `0x0043E240`／`0x0043E282` | 各66 byteがPART＋snapshot全点でzero。演奏中の動的更新は未検証 | [01 §21.24.50](01-display-and-meter-core.md) |

| `0x0043DAC0` | `0x00143B82` がbyte readし、`0x000CF044` が戻り値1/2/3へ変換。保存済み7 snapshotは全点0 | [01 §21.24.51](01-display-and-meter-core.md) |
| `0x0043E240` | Firmware側64件処理のindex付きwork値領域。製品上の値の意味は未確定 | [01 §21.24.38–39、§21.24.52](01-display-and-meter-core.md) |
| `0x0043E282` | E240同一index値との平均化先。helper `0x0D1348`は66 bytesとE2C7 flagをzero clear | caller条件・clear頻度は未確認 | [01 §21.24.39、§21.24.52](01-display-and-meter-core.md)、[46 Round 99](46-round99-e240-index-bound-and-e282-clear.md) |
| `0x0043E00C` | 複数処理でindex付きbyte lookupされ、値比較・更新判定に使う。単位・writer未確定 | [01 §21.24.52](01-display-and-meter-core.md) |

| `0x0043DAC0` | shared Firmware state/status byte。setter `0x00143B7C`、getter `0x00143B82`; product label unknown | [01 §21.24.53](01-display-and-meter-core.md) |
| `0x0043E240` | part別scaled meter work value。`0x000C0C18`が3候補maxを選び、`0x001294E8`がpart構造値でscale | [01 §21.24.54](01-display-and-meter-core.md) |
| `0x0043E282` | E240値との平均化先 | [01 §21.24.52、§21.24.54](01-display-and-meter-core.md) |
| `0x0043E00C` | 64 index lookup＋2補助byte。`0x000CDD14 → 0x0012558C → 0x001258D0` population、`0x00125D96` clear | [01 §21.24.55](01-display-and-meter-core.md) |

| `0x0041C1B5` | `0x000BC3EC`のpart-like変換値を保存するRAM byte。DAC0そのものではない | [01 §21.24.56](01-display-and-meter-core.md) |
| `0x004226D5` | DAC0 clear/set系制御callersのgate byte。7 snapshotsでは`0x01` | [01 §21.24.56](01-display-and-meter-core.md) |
| `0x00422357` | `0x00421F7C + 11*0x54 + 0x3F`。PART＋snapshotで相関して変化した唯一のbyte。writer／reader未特定 | [01 §21.24.56、§21.24.59](01-display-and-meter-core.md) |
| `0x00428D64` | 64 records × 0x134-byte structure。offset EC=mapping、ED=index、12E=scaling input | [01 §21.24.56](01-display-and-meter-core.md) |


## Dispatch table entry follow-up（2026-12-09）

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x00162BBC-0x00162C10` | 21-entry longword dispatch table。R4=3のentry `0x00162BC8` は `0x0004B83C` を指すことを後続listingで確認 | `0x0004B83C` の製品上の役割と元stub groupとの正確な対応 | [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md)、[08-history](08-dispatch-stub-registration-followup-history.md) |


## Dispatch table bounds（2026-12-09 Round 21）

| Routine | Table base | Valid index | Entry size | Table interval | Status |
|---|---:|---:|---:|---|---|
| `0x0004B946` | `0x00162BBC` | 0–20 | 4 byte | `[0x00162BBC, 0x00162C10)` | table全21 entryの領域とindex範囲を命令列で確認。index 3の値は`0x0004B83C` |
| `0x0004B964` | `0x00162C10` | 0–6 | 4 byte | `[0x00162C10, 0x00162C2C)` | 次table baseとindex上限を命令列で確認 |

Type32 BC callback wrapperはR4=3を渡す。追加archiveのchunk `0x160000-0x163FFF.txt`（blob SHA-1 `694f272e4f97cf471ab794ba3aaf5c046a355e13`）から`0x00162BC8`のlongword `0x0004B83C`を確認した。target routineの命令列はchunk `0x048000-0x04BFFF.txt`（blob SHA-1 `9af99a4befa72900cda32a7a36ed938def31aa4e`）で確認できる。詳細：[08](08-dispatch-stub-registration-followup.md)、[08-history](08-dispatch-stub-registration-followup-history.md)。


## Dump coverage follow-up（2026-12-09 Round 22）

| Repository branch | Checked location | Result |
|---|---|---|
| `data/split-rom-dump-0x4000` | manifest／chunk directory | `[0x000000,0x160000)`まで。対象範囲外 |
| `main` | `ram-dumps/` legacy extracts | 206 entries。対象84 byteを覆うextractなし |
| `docs/ram-dump-index` | `ram-dumps/` legacy extracts | 208 entries。対象84 byteを覆うextractなし |
| `analysis/recomposer95-disasm` | root／`analysis-output/` | `ram-dumps/`なし。static-hit filesのみ |

Address表記注意：chunk `0x014000-0x017FFF`は`0x14000-0x17FFF`であり、target `0x162BBC`とは異なる。後続archive拡張により`0x00162BBC-0x00162C0F`の実データは取得済み。entry 3は`0x0004B83C`。詳細：[08](08-dispatch-stub-registration-followup.md)、[08-history](08-dispatch-stub-registration-followup-history.md)。


## Callback dispatcher / selector table（2026-12-09 Round 35）

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x0012CCBC` caller | `R5=7`設定後、`0x0012CCD4`で `(byte[object+0x0E] >> 4) & 7` に上書き。selector 0～7 | object+0x0Eのwriter、実行時selector分布 | [09 §35](09-132aa8-caller-record-pointer.md) |
| `0x00130ADC` | R9 selectorで `long[0x001F5584 + selector*4]`をindirect JSR。R4はpart record pointer。今回7個のROM code pointer候補をdecode、C4B0なし | slot7（`0x001F55A0`）の意味、table全長、R9生成元／範囲 | [09 §10、§35](09-132aa8-caller-record-pointer.md)、[23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x001F5584-0x001F55A3` | 8-entry callback table候補。slot 7 addressは`0x001F55A0` | raw dump、memory map、bank／overlay、各target | [09 §35](09-132aa8-caller-record-pointer.md) |
| `0x0012CCBC` part-list index | `(byte[object+0x12] << 4) + (byte[object+0x0E] & 0x0F)` | object field生成元、part-list indexの製品上の意味 | [09 §35](09-132aa8-caller-record-pointer.md) |

| `0x00422420`／`0x00422438` | `0x0012CB20` handlerが選択するobject base候補。selector byteはbase+`0x0E`、part-list index byteはbase+`0x12` | object初期化元・writer、RAM snapshot値 | [09 §36](09-132aa8-caller-record-pointer.md) |
| `0x0042242E`／`0x00422446` | selector source byte。既知dispatcher callsiteでは`<0xF0` gateを通過し、selector=`(byte>>4)&7` | 実行時値分布・writer | [09 §35–§36](09-132aa8-caller-record-pointer.md) |

| `0x00422420`／`0x00422438` | 11 RAM snapshotでcaller objectの+0E/+0F/+0x10/+0x12を照合。base 422438はbaseline-before-part-01のみ+0E=BF（selector3、part-list index15） | global gate`0x010730D4`、実dispatch、object writer | [09 §37](09-132aa8-caller-record-pointer.md) |
| `0x001F5590` | selector3のcallback slot address（`0x001F5584+3*4`） | slot実値・target | [09 §37](09-132aa8-caller-record-pointer.md) |

| `0x0012CA6A` | object+0x12をzero初期化し、RTS delay slotでobject+0x14へbuffer pointerをstore | object+0x0E／+0x12の後続writer | [09 §38](09-132aa8-caller-record-pointer.md) |
| `0x00422420`／`0x00422438` | object base。各+0x14に`0x00422450`／`0x00422578` buffer pointerを保持 | 上位caller／登録元、selector sourceの更新元 | [09 §38](09-132aa8-caller-record-pointer.md) |
| `0x00422450`／`0x00422578` | 2 objectの+0x14から参照されるbuffer address | buffer reader/writer、part-list indexとの関係 | [09 §38](09-132aa8-caller-record-pointer.md) |

| `0x010730D4` | shared byte。setter `0x0013AF72`、getter `0x0013AF98`、clear `0x0013ADA4`。`0x0012CCB2`はzeroでcallback dispatchをskip | D4の製品上の意味、各callerの条件・実行時値 | [09 §39](09-132aa8-caller-record-pointer.md) |
| `0x0013AF72` | D4へ1をstoreし`0x00132068`を呼ぶsetter | caller `0x0011330C`／`0x001391BC`の到達条件 | [09 §39](09-132aa8-caller-record-pointer.md) |
| `0x0013AF98` | D4 byteをR0へ返すgetter | caller側の製品上の判定意味 | [09 §39](09-132aa8-caller-record-pointer.md) |
| `0x0013ADA4` | D4を0へclearするshared-state reset path | caller `0x00131786`の起動条件 | [09 §39](09-132aa8-caller-record-pointer.md) |

## 4. S-MU2000 C++ Native meter

| ファイル／関数 | 確認できたこと | 制限・変更候補 | 詳細 |
|---|---|---|---|
| src/xg/native_driver.h rcv_part() | port*16+channelを64 partのRAM +0x04と照合。既定B入力は内部index16～31 | 実行時の再割当はRAM値を確認 | [10 §1](10-native-b-side-meter-path.md) |
| src/xg/native_driver.h fill_meter() | Native slotを走査し、partごとの最大meter値をdstへ出力 | n=16呼び出しではpart16～63を除外 | [10 §2.1](10-native-b-side-meter-path.md) |
| src/mu2000.cpp native_midi() | Native受理Note Onはm_nqへenqueueし、Firmware fallback meter記録を通らない | Native/Firmwareの分岐後を別々に確認 | [10 §2](10-native-b-side-meter-path.md) |
| src/mu2000.cpp Firmware fallback | part<16の場合だけm_fw_meter／m_fw_meter_atを更新 | 64要素化と保持・合成ループの拡張 | [10 §2.2](10-native-b-side-meter-path.md) |
| src/mu2000.cpp draw_meter() | smooth index0～15を8列×左右2値としてLCDへ描画 | mode/bank→LCD cell写像、Firmware所有権 | [10 §3～§4](10-native-b-side-meter-path.md) |
| src/mu2000.h meter state | Native値・smooth・LCD cell・Firmware meter値は16要素、Firmware note countは64要素 | 論理meter配列とLCD ownership配列を分離 | [10 §2.3～§4](10-native-b-side-meter-path.md) |



## 8. 64件record meter source（Round 48）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x00428D64 + index*0x134 + 0xD7` | `0x0012924A`が`+0x131` writerのgateとしてread。6 PART+ snapshotの64件すべてzero | gate byteのwriter・製品上の意味・nonzero条件 | [11 §2、§4](11-record-meter-writer-and-snapshot.md) |
| `0x00428D64 + index*0x134 + 0x12E` | `0x0012924A`の算出式でhelper戻り値へ加算されるbyte。6 snapshotで64件すべてnonzero | scale inputの意味・単位 | [11 §2、§4](11-record-meter-writer-and-snapshot.md) |
| `0x00428D64 + index*0x134 + 0x131` | `0x001291BE`がmapping経由で読む64件source byte。`0x0012924A`が条件付きwrite、`0x001292D4`が64件clear | 値の製品上の意味、演奏中の非zero値 | [11 §1～§4](11-record-meter-writer-and-snapshot.md) |
| `0x0012924A` | `+0xD7` gate、`0x0012C7FC`、`+0x12E`、`0x004226BE`、`+0xF0` pointer objectを使い`+0x131`を計算・store | 全caller／dispatch登録元、gateとpointerの生成元 | [11 §2、§6](11-record-meter-writer-and-snapshot.md) |
| `0x001292D4` | 64件recordの`+0x131`をstride`0x134`でzero clear | 全caller・実行条件 | [11 §3、§6](11-record-meter-writer-and-snapshot.md) |
| `0x001F528C` | `0x001291BE`等が64 entryを参照するmapping table base。先頭64 byteのpermutation実データは取得済み | map順とpanel/MIDI partの製品上の対応、`+0x131`の意味 | [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)、[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md) |



## 9. record +0xD7 counter lifecycle（Round 49）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0012F634` | node`+0x20`が指すrecordの`+0xD6/+0xD7`をincrementし、node`+0x07/+0x06`をset | 全caller、node生成条件、counterの製品上の意味 | [12 §2、§6](12-record-d7-counter-lifecycle.md) |
| `0x0012F61C` | node`+0x06`を条件にrecord`+0xD7`をdecrementしnode flagをclear | 全caller、decrementの実行条件 | [12 §3、§6](12-record-d7-counter-lifecycle.md) |
| `0x0012F5FC` | node`+0x07`を条件にrecord`+0xD6`をdecrementしnode flagをclear | 全caller、fieldの意味 | [12 §3](12-record-d7-counter-lifecycle.md) |
| `0x00424364` node pool | 128 entry／stride`0x94`。node`+0x20`はpart record pointer、`+0x06/+0x07`はincrement/decrement対のflag | node poolの生成・破棄・全caller | [12 §1、§5](12-record-d7-counter-lifecycle.md) |
| record`+0xD7` | `+0x131` writer`0x0012924A`のnonzero gate。node lifecycle routineがincrement/decrement | counterが何を数えるか、演奏中の時系列 | [11](11-record-meter-writer-and-snapshot.md)、[12](12-record-d7-counter-lifecycle.md) |



## 10. record counter registration callers（Round 50）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0012F634` | node pointerをR4で受け、record`+0xD6/+0xD7`をincrement、node`+0x07/+0x06`をset。D6 zero時のみ`0x000539E4`をcall | D6/D7の役割差、counterが数えるactivity、indirect callers | [13 §1、§5、§6](13-record-counter-registration-callers.md) |
| `0x00132584` | node setup`0x00132538`の末尾からcommon registrationへtail-jump | 上位callerとnode種別 | [13 §2](13-record-counter-registration-callers.md) |
| `0x00132E0C` | node setup`0x00132DBC`の末尾からcommon registrationへtail-jump | 上位callerとnode種別 | [13 §3](13-record-counter-registration-callers.md) |
| `0x00133BA8` | node setup`0x00133B68`の末尾からcommon registrationへtail-jump。複数node loopから呼ばれる | 上位callerとnode種別 | [13 §4](13-record-counter-registration-callers.md) |
| `0x0012F5FC`／`0x0012F61C` | node flags`+0x07/+0x06`に対応してrecord`+0xD6/+0xD7`をdecrement | 全cleanup pathと実行時counter値 | [12 §3](12-record-d7-counter-lifecycle.md)、[13 §5](13-record-counter-registration-callers.md) |



## 11. counter readerとreset path（Round 51）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0012F0EE` | record index63→0を逆走査し`+0xD7/+0xD6`をread、条件に応じ`0x0012EFB8`をcall | 比較条件の製品上の意味、fallbackの戻り値 | [15 §1](15-counter-readers-and-reset-paths.md) |
| `0x0012EECC`／`0x0012EEEA` | `0x0012F0EE`のnonnegative resultをnode list cleanupへ接続 | 上位callerとcleanup選択の意味 | [15 §2](15-counter-readers-and-reset-paths.md) |
| `0x0013207E–0x0013214C` | node flags/global counterをzero化し、`0x001292D4`で64 recordの`+0x131`をclear | reset pathの上位caller・起動条件 | [15 §3](15-counter-readers-and-reset-paths.md) |
| `0x00132950` | 64 record／128 node pool初期化、global`0x0042DBC4`をzero化。caller`0x00131792`／`0x0013180E` | record`+0xD6/+0xD7`の間接初期化writer | [14 §3](14-counter-reset-and-first-registration.md)、[15 §4](15-counter-readers-and-reset-paths.md) |
| `0x0042DBC4` | registration`0x0012F634`／de-registration`0x0012F5FC`で増減、initializer/resetでzero化 | ROM全域の全writer/reader、実行時aggregate整合 | [14 §1、§4](14-counter-reset-and-first-registration.md)、[15 §3、§4](15-counter-readers-and-reset-paths.md) |



## 12. per-record cleanupとcounter clear監査（Round 52）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x00132150` | record`+0xF0`のnode listを走査し、node`+0x06`がnonzeroなら`0x0012F5FC`→`0x0012F452`をcall | D7 decrementを別pathが担当する条件、caller state | [15 §6](15-counter-readers-and-reset-paths.md) |
| `0x0012F594` | record`+0xF0/+0xF4` list headをzero clear | D6/D7 counterとの関係はなし。全caller条件 | [15 §6](15-counter-readers-and-reset-paths.md) |
| record`+0xD6/+0xD7` explicit clear | 確認済みinitializer/cleanupの命令列でzero store未発見。6 snapshotでは全点zero | 初期RAM clear、indirect reset、他reset pathのどれがzero化するか | [15 §7](15-counter-readers-and-reset-paths.md) |



## 13. D7 decrement caller xrefs（Round 53）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0012ED88` | `0x0012F5FC`→`0x0012F61C`を呼び、D6/globalとD7をdecrement後node unlink | 全cleanup pathの網羅、特殊pathでのD7 balance | [15 §8](15-counter-readers-and-reset-paths.md) |
| `0x0012EEEA` | node list loopから`0x0012ED88`を呼ぶ | cleanup selectionの製品上の意味 | [15 §8](15-counter-readers-and-reset-paths.md) |
| `0x00132590` | node list loop内で条件一致時に`0x0012ED88`をcall | 条件とnode種別 | [15 §8](15-counter-readers-and-reset-paths.md) |
| `0x00133CDE`／`0x00133D7C` | 条件付きnode cleanupから`0x0012ED88`をcall | callerの状態条件とnode種別 | [15 §8](15-counter-readers-and-reset-paths.md) |
| `0x00132150` | `0x0012F5FC`→`0x0012F452`の別cleanup path | D7 decrementを省略する条件／後処理 | [15 §6](15-counter-readers-and-reset-paths.md) |



## 14. D6/D7 distinct lifecycle（Round 54）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| record`+0xD6`／node`+0x07` | partial cleanup`0x00132150`で先にdecrement／clearされ得る。global`0x0042DBC4`と対 | 製品上のactivity名、final-release helper | [16 §2、§5](16-d6-d7-distinct-lifetimes.md) |
| record`+0xD7`／node`+0x06` | full cleanup`0x0012ED88`でdecrement／clear。meter source`+0x131` writer gate | D7の製品上の意味、zero transition timing | [16 §3、§4](16-d6-d7-distinct-lifetimes.md) |
| `0x00132150` | D6-only partial cleanup path。node+6/D7はvisible sequenceで残る | indirect helperによるnode+6変更有無 | [16 §2](16-d6-d7-distinct-lifetimes.md) |
| `0x0012ED88` | D6→D7のfull cleanup後node unlink | 全callerとnode種別 | [16 §3](16-d6-d7-distinct-lifetimes.md) |



## 15. D7>D6 cleanup selection（Round 55）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0012F0EE` | 64 recordを逆走査し、D7>D6のrecordで`0x0012EFB8`を呼ぶ | 比較条件の製品上の意味、候補の優先順位 | [17 §1](17-d7-d6-cleanup-selection.md) |
| `0x0012EFB8` | record`+0xF0` node listを走査し、node`+0x8F/+0x06/+0x07`等を使い候補選択・mark | node fieldの意味、選択条件の完全な解釈 | [17 §2](17-d7-d6-cleanup-selection.md) |
| `0x0012EF4E` | node`+0x83/+0x84`を使う関連entry traversalと`+0x8F` mark、`+0x73`参照 | chain構造・rank fieldの意味 | [17 §2](17-d7-d6-cleanup-selection.md) |
| `0x0012EECC`／`0x0012EEEA` | sweep resultをnode pool traversalと`0x0012F452`→`0x0012ED88` cleanupへ接続 | 実演奏中の実行条件、node-chainの意味 | [17 §3](17-d7-d6-cleanup-selection.md) |
| D7>D6 | partial cleanup後にD7/node lifetimeだけが残る状態を後段cleanupで回収する構造と整合 | D7 zero transition、`+0x131` clear timing | [16](16-d6-d7-distinct-lifetimes.md)、[17](17-d7-d6-cleanup-selection.md) |


## 6. Mapping tableとarchive収録範囲

| アドレス／資料 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x001F528C` | 先頭64 byteは0x00～0x3Fのpermutation。続く64 byteは`40 41 7F...`。 `0x001291BE`が64件走査し、`0x00122900` familyもrecord+0xDB経由で参照 | panel part／MIDI channel番号との対応、bank 0～3とA/B/C/Dのラベル対応 | [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) |
| `ram-dumps/0x160000-0x96000.txt` | 後半listing source。coverageは`[0x160000, 0x1F6000)`、307,200行すべて分類済み | 元listingの完全性以外の意味付け | [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) |
| `0x1F4000-0x1F5FFF.txt` | `0x001F528C`を含む0x2000-byte chunk。4,096 lines、Git blob SHA-1 `88800c884aeded6da1f009313fcc4911a667ab8e` | A/B/C/D・16-mode selectorとの接続 | [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) |

| `0x001D2860` | 17×17／289-byte table 1。16-modeの`selector*17+slot`で上段buffer用byteを取得 | selector／slotの製品上の意味、CGRAM glyphの見た目 | [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) |
| `0x001D2981` | 17×17／289-byte table 2。table 1と同indexで下段buffer用byteを取得 | selector／slotの製品上の意味、CGRAM glyphの見た目 | [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) |
| `0x1D0000-0x1D3FFF.txt` | 新archive chunk。両17×17 tableの全578 byteを含む。Git blob SHA-1 `680a39170c2272bafed676c441f4829f70168f5d` | selector／slot／CGRAMの製品意味 | [20-16mode-lcd-lookup-tables.md](20-16mode-lcd-lookup-tables.md) |

| `0x000D3D1C` / `0x000D3ED4` | `0x0042158F`へ`u8(0xF0 + 16*byte[0x0043DE52] + byte[0x0043DE50])`をstoreし、`0x0042158D`へDE50をstoreする別writer。PART+ snapshot値とは一致しない | PART+時に使われるwriterか、別state専用pathか | [01 §21.24.74](01-display-and-meter-core.md) |

| `0x000D0C40` / `0x000D0C8A` | `0x000D0C8A`はstore命令。`0x0012CFB8`のdelay slotで`byte[record+0xF6]`をR4へ渡し、`0x000D0C40`へtail dispatch | `0x0012CFB8`上位caller、record base生成元、+0xF6 writer、PART+／PART-との動的接続 | [01 §21.24.75、§21.24.79](01-display-and-meter-core.md) |


## 16. record +0xF6 writer call gate（追加追跡）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0013A372` | `+0xD8`上位nibbleが`0x2`のbranchで`+0xDD`を更新し、`0x001396B4`をcall。delay slotで`[R4+0xC0]=R4+0xF6` | routine上位caller、R4の生成元、PART+／PART-との接続 | [21 §2.4](21-record-f6-writer-and-base-followup.md) |
| `0x0013A3BC`／`0x0013A3C0` | `0x0013A3BC`はwriter address literal load、`0x0013A3C0`が実際のJSR | 同一record baseか、他caller経路 | [21 §2.4](21-record-f6-writer-and-base-followup.md) |
| `0x0013A3D2`／`0x0013A454` | `+0xDA/+0xDB/+0xDD`からindexを作り、`+0xD8`上位nibbleが`0x2`のbranchで`0x0013A454`から`0x00139800`をJSR。直前の`0x0013A450`はliteral load。delay slotで`[R4+0xC0]=R4+0xF6` | routine上位caller、R4生成元、PART操作との接続 | [21 §2.9、§2.16](21-record-f6-writer-and-base-followup.md) |
| `0x0013A246`／`0x0013A294` | `+0xD8`上位nibbleが`0x2`のbranchで`0x00139570`をJSR。delay slotで`[R4+0xC0]=R4+0xF6` | routine上位caller、R4生成元、PART操作との接続 | [21 §2.11](21-record-f6-writer-and-base-followup.md) |
| `0x0013A6A2`／`0x0013A6CA` | `+0xDD`／`+0xC0`を更新後、`(byte[R4+0xD8] & R5)==0x20`の条件で`0x0013932A`をJSR | R5 mask生成元、routine上位caller、R4生成元 | [21 §2.12](21-record-f6-writer-and-base-followup.md) |
| `[0x000000, 0x1F6000)` | 全listing chunkでabsolute literal pairを走査。`0x001396B4`はcaller literal poolの1箇所のみ、`0x0013A372`へのliteral xrefなし | RAM callback table／relative branch等のcaller | [21 §2.5](21-record-f6-writer-and-base-followup.md) |

| `0x001359BA` | `0x0106AC00`から0x400 word（0x800 byte）を `0x0FFF` で初期化 | 初期化上位caller、tableの用途・所有者 | [21 §2.7](21-record-f6-writer-and-base-followup.md) |
| `0x0013AA0E`（`0x0013AA14`は内部命令） | `0x0106AC00`の0x400 wordを走査し、`0x0FFF` entryへR4を登録してindexを返す | 登録値R4の意味、解放処理、`+0xDB`との対応 | [21 §2.7](21-record-f6-writer-and-base-followup.md) |
| `0x00139800` | `0x001385B6`の戻り値を7-bit×2 byteにpackし、record `+0xF6/+0xF7`へstore | 全caller、`0x01070884` tableの意味、他writer／dispatchとの同一record性 | [21 §2.9](21-record-f6-writer-and-base-followup.md) |
| `0x001385B6` | `0x01070884` word tableをsentinel／high-bit条件でlookup・indirection | table entryの意味と生成元 | [21 §2.9](21-record-f6-writer-and-base-followup.md) |
| `0x00139570` | `0x0106BE04`の36-byte entryからrecord `+0xF6..+0xFA`を更新 | table entryの意味、全caller | [21 §2.11](21-record-f6-writer-and-base-followup.md) |
| `0x0013932A` | record `+0xF6..+0xFC`を初期化・更新。callerは`0x0013A6A2` | branch別store値、R5 mask生成元、全caller | [21 §2.12](21-record-f6-writer-and-base-followup.md) |


## 17. `0x0106AC00` slot table（Round follow-up）

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x001359BA` | `0x0106AC00`から1024 halfwordを`0x0FFF`で初期化 | tableの製品上の意味、他初期化path | [21 §2.6](21-record-f6-writer-and-base-followup.md) |
| `0x0013AA14` | 同じ1024-word tableからfree slotを探し、R4を書き込んでindex返却 | caller、slotのライフサイクル | [21 §2.6](21-record-f6-writer-and-base-followup.md) |
| `0x001396B4` | `byte[R4+0xDB]*32`をbaseに16-word groupを読み、record `+0xF6..+0x115`へ展開 | `+0xDB`の生成元・0～63の値域、record baseの種類 | [21 §2.6](21-record-f6-writer-and-base-followup.md) |
| `0x000B8520`／`0x00134C4E`／`0x00136EFC`／`0x0013ACA8` | shared tableの別reader／更新経路 | 各用途とindex範囲 | [21 §2.6](21-record-f6-writer-and-base-followup.md) |


## record +0xF6 writer caller follow-up（2026-12-11）

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `[0x100000,0x180000)` 32 listing chunks | 既知caller entry `0x0013A372`／`0x0013A3D2`／`0x0013A246`／`0x0013A6A2` とdispatch reader `0x0012CFB8` を直接targetとするBSRは検出なし | JSR／JMP indirect、BSRF／BRAF、trampoline、callback registration | [21 §2.17](21-record-f6-writer-and-base-followup.md) |
| `0x0013A450`／`0x0013A454` | `0x0013A450`はwriter `0x00139800` のliteral load、`0x0013A454`が実際のJSR | caller routineの上位callerとR4生成元 | [21 §2.9、§2.16](21-record-f6-writer-and-base-followup.md) |


## record +0xF6 adjacent payload updater（2026-12-11）

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x001390BC` → `0x00139C00` | caller `0x0013A0EC`内の`0x0013A13A`から呼ばれ、R5=`record+0xF6`基点で+0xF7..+0xFAへ4 byte store。sourceは`[0x01070604]+0xFF000000`。対象32 chunkのabsolute literal xrefは`0x0013A138` 1箇所。 | indirect／computed／callback経路、他writer／dispatch readerとのrecord base同一性、PART操作との接続 | [21 §2.18、§2.18.1](21-record-f6-writer-and-base-followup.md) |


| `0x01070604` | `0x00138C86`でglobal addressをloadし、`0x00138C88`でR12をstore。追加payload updater `0x001390BC`は同globalを読みsource wordを構成。 | R12生成元、`0x00138C34`上位caller、global更新タイミング | [21 §2.18.2](21-record-f6-writer-and-base-followup.md) |


| `0x00138C34` caller | `0x001132DE`内の`0x001132E0`でliteral load、`0x001132E2`で`JSR @R3`。R12はcall直前に変更されずcalleeへ引き継がれる。 | `0x001132DE`の上位caller、R12設定元 | [21 §2.18.3](21-record-f6-writer-and-base-followup.md) |


| `0x001132DE` | `0x00138C34`をindirect JSRし、R12を変更せずglobal `[0x01070604]` のstore元へ渡す。32 chunkのabsolute literal xrefはentry自身以外なし。 | entryへのindirect dispatch／callback、R12のentry値生成元 | [21 §2.18.3、§2.18.4](21-record-f6-writer-and-base-followup.md) |

| `0x001132DE` caller xref | 対象32 chunkでabsolute literal xref（entry自身以外）とrelative BSR direct targetはいずれも検出なし。 | register-indirect／BSRF・BRAF／trampoline／callback tableとR12設定元 | [21 §2.18.4、§2.18.5](21-record-f6-writer-and-base-followup.md) |

| `0x001132DE` pointer-table候補 | 32 chunkで隣接halfword `0x0011,0x32DE` の32-bit absolute pointer候補なし。 | relative-offset／encoded pointer／RAM callback registration | [21 §2.18.6](21-record-f6-writer-and-base-followup.md) |

| `[0x01070604]` additional xrefs | `0x00136892`で`0x01000000`初期化、`0x001377EE`でtable entry+0x10をstore、`0x001390B2`でrecord +0xF6..+0xFAのpack値+baseをstore。隣接`[0x01070608]`とのrange管理readも確認。 | globalの複数用途の共有条件、各store path caller、payload pathとallocator pathの関係 | [21 §2.18.7](21-record-f6-writer-and-base-followup.md) |

| `0x001132DE` full listing xref audit | `[0x000000,0x1F6000)` の126 chunkでabsolute literal xref（entry自身以外）とrelative BSR direct targetはいずれも検出なし。 | register-indirect／BSRF・BRAF／computed／callback経路 | [21 §2.18.8](21-record-f6-writer-and-base-followup.md) |


## Round 68-A caller追加分

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x001377D6` | caller `0x10D378` の直前で `R5==16` を判定し、case 16でindirect JSR | caller routine entry、R5生成元、上位条件 | [22 §9.2](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00135994` | 追加callsite `0x00131782`／`0x001317FE`／`0x001383E8`。また `0x001391DA` はrecord `+0xF6 != 0` gate後のtail dispatch | 各callerのentry／上位dispatcher、sequence実行条件 | [22 §9.3](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00138C34` | caller `0x00137A96` を追加確認。`0x001368F2` return値とR12の比較後にcall | R12生成元とcaller上位 | [22 §9.4](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0013909E`／`0x001132DE` | `0x100000-0x13FFFF` の16 chunkでabsolute literal xrefなし | 間接dispatch、computed address、callback、範囲外caller | [22 §9.5](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x001377D6` | routine `0x10D10A` 内の `0x10D378` からcall。entry R4 low byte == 16、かつ `byte[0x0043E23B]` が0/1/2以外の条件 | routine `0x10D10A` の上位caller、R4生成元、global byteの意味 | [22 §9.2、§9.8](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x00135994` | caller routine暫定entry `0x00131712`／`0x001317B2`／`0x001383E4` からJSR。別に `0x001391DA` の条件付きtail-dispatch（暫定routine entry `0x001391B8`） | 各callerの上位callerと実行条件 | [22 §9.3、§9.9](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001377D6` caller `0x10D10A` | `0x10D10A` はentry R4から処理を開始。近傍にindexed BRAF dispatch | 上位caller／table entryと到達経路 | [22 §9.8、§9.10](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x001383E4` | caller routine `0x10FDF2` の `0x10FEFC` から条件付きJSR。entry R4 low byteのcase分岐およびglobal state gateを経由 | `0x10FDF2` の上位caller／dispatch table、R4生成元、完全なpredicate | [22 §9.9、§9.11](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x00131712`／`0x001317B2` | 上位edge `0x12E98E`／`0x12E994`（R4引継ぎ／R4=0）および `0x12E988`（helper後tail dispatch） | dispatch stubの上位選択元、引数条件 | [22 §9.12](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001383E4` | `0x10FDF2` 内 `0x10FEFC` callへの静的経路条件を精査 | `0x00132064` の状態副作用、`0x10FDF2` 上位dispatch | [22 §9.11、§9.12](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x001317B2` | 上位chain `0x12C96C` → `0x12C992` JMP `0x12E980` → `0x12E988` tail-jump → `0x001317B2` → `0x001317FE` JSR `0x00135994` | `0x12C96C` の上位caller、stub `0x12E98C`／`0x12E992` の到達元 | [22 §9.12、§9.13](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x0012C96C` | caller routine `0x001169D6` の `0x1169F0` からcall。call時R4=1 | `0x12C96C` 内のR4保持／下流への意味付け | [22 §9.13、§9.14](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x0013909E` | `record+0xF6` を `0x139C40` でpackしtagを加えてglobal store。直後の `0x1390BC` はunpack reader | caller、indirect dispatch、readerとのrecord同一性・実行順序 | [22 §9.16](22-global-01070604-store-paths-and-dispatch-followup.md) |

| `0x10D10A` | `0x10D1A8` MOVA table base `0x10D1C0` → `0x10D1AA` indexed word → `0x10D1AC` BRAF。R5=entry R4 low byte | routineの上位caller。BRAF table branchと `0x001377D6` caller branchは別state path | [22 §9.17](22-global-01070604-store-paths-and-dispatch-followup.md) |

## Round 68-A caller input follow-up（2026-12-11）

| 対象 | 追加確認 | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x00138C34` | direct callerは `0x001132DE`／`0x001382C6`／`0x001383BC`／`0x00137A96` の4箇所。`0x001382C6` はR12=0、`0x00137A96` はR12=`long[R13+0x14]`、残り2 callerはentry R12を引継ぎ | caller上位経路、entry R12の実値、R13=0となる実行条件 | [22 §10.2](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00138C88` | R13件数>0なら最後の `0x00138DA0` return値、R13=0ならcaller入力R12をstore | runtime件数とcaller別の値の意味 | [22 §10.2](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001377D6` | `0x10D378` callは `byte[0x0043E23B]` が0/1/2以外、R5=16のbranch。BRAF tableはstate==0の別branch | `0x10D10A` 上位callerとentry R4生成元 | [22 §10.3](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00135994` | 4 edgeを確認。うち `0x001169D6`→`0x0012C96C`→`0x0012E980`→`0x001317B2`→`0x00135994` を接続 | 他edgeの上位callerと実行phase | [22 §10.4](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001132DE` | 全126 listing chunkでabsolute literal xref／relative BSR direct targetなし。既知generic descriptor機構との接続証拠なし | indirect dispatch／registration、R12 entry値の生成元 | [22 §10.5](22-global-01070604-store-paths-and-dispatch-followup.md) |


| `0x10D10A`／`0x10FDF2` upper caller | 対象entryへのrelative BSR direct targetは到達可能範囲のlistingで未検出 | literal／register-indirect／BSRF・BRAF／table／callback dispatch | [22 §10.7](22-global-01070604-store-paths-and-dispatch-followup.md) |

undefined

### 1.16 0x001E1E84 descriptor table decodeとRound 68 dispatchの分離

- 既知generic descriptor機構のcursor候補0x001E1E84について、ROM listing [0x001E1800,0x001E4E00)から16-byte strideの先頭32 record相当範囲をdecodeした。
- 先頭範囲の+0x00/+0x04 pointersは0x001208FC、0x00120144、0x0012090E～0x0012099C、0x00120C38／0x00120C72。Round 68対象entryはこの範囲に存在しない。
- したがって既知descriptor cursor候補の先頭32 recordを0x001132DE等のdispatch sourceとする仮説は支持されない。ただし後続descriptor、別base、別dispatcher、RAM-computed pointerは未調査。
- 注意: 0x001E1800-0x3600.txtはROM listing extractであり、runtime RAM snapshotではない。snapshotで観測された0x00422028+0xBC=0x001E1E84との動的な対応は未確定。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.8。


| generic descriptor callback | confirmed behavior | Round 68 relation | reference |
|---|---|---|---|
| 0x0012090E/0x00120916/0x0012091E/0x00120926 | R5=0/1/2/3を設定して0x000ACC8Cへtail JMP | Round 68対象entryとは不一致 | [22 §10.9](22-global-01070604-store-paths-and-dispatch-followup.md) |
| 0x00120C72 | R4=0x0042DB71を設定して0x000C502Eへtail JMP | Round 68対象entryとは不一致 | [22 §10.9](22-global-01070604-store-paths-and-dispatch-followup.md) |


| descriptor chain detail | confirmed behavior | boundary / caveat | reference |
|---|---|---|---|
| 0x001E1E84..0x001E1FC4 | 21 records; terminator at 0x001E1FC4 because byte[descriptor+0x0C] bit7 is set | 0x001E1FD4 begins another pattern and is not part of this chain absent a separate pointer | [22 §10.10](22-global-01070604-store-paths-and-dispatch-followup.md) |
| pre-callback 0x001208FC | base+0xA8 is clamped to 0..4 | semantic name of field remains unknown | [22 §10.10](22-global-01070604-store-paths-and-dispatch-followup.md) |
| callback stubs 0x0012090E onward | slot index in R5, R4=3, tail JMP 0x000ACC8C | common helper function meaning unresolved | [22 §10.10](22-global-01070604-store-paths-and-dispatch-followup.md) |


| dispatcher stage | confirmed operation | unresolved point | reference |
|---|---|---|---|
| 0x00121A6C pre-callback | copies bytes from base+0xA8 to address held at base+0xBC via 0x0012F57C | exact copy count/boundary and runtime destination mapping | [22 §10.11](22-global-01070604-store-paths-and-dispatch-followup.md) |
| callback invocation | reloads descriptor pointer and calls descriptor+0x04 with R4=base | exact runtime descriptor contents and base identity | [22 §10.11](22-global-01070604-store-paths-and-dispatch-followup.md) |


### 1.20 0x0012F57C copy length確定

- 0x00121A6Cはbyte[base+0xD2]をR6に読み、0x0012F57Cへ渡す。
- 0x0012F57CはR6の初期値Nに対してN byteをcopy（N=0なら0 byte）。従って長さは0..255 byte。
- 未解決なのはdestination pointerのruntime identityとaddress-space属性。
- 詳細: [22-global-01070604-store-paths-and-dispatch-followup.md](22-global-01070604-store-paths-and-dispatch-followup.md) §10.12。


### 1.21 generic dispatcher wrapper caller

| stage | confirmed operation | unresolved point | reference |
|---|---|---|---|
| wrapper 0x00121ED0 | calls 0x00121D74, restores R4=base, then BRA 0x00121A6C | wrapper registration source, base generation, runtime gate | [22 §10.13](22-global-01070604-store-paths-and-dispatch-followup.md) |
| pre-dispatch helper 0x00121D74 | checks byte[base+0xD2], descriptor flags at long[base+0xBC]+9, and adjusts metadata around base+0xA8 / +0xE4..+0xE7 | exact product semantics of the fields and all callers | [22 §10.13](22-global-01070604-store-paths-and-dispatch-followup.md) |


### 1.22 wrapper callback selection flag

| field/condition | behavior | unresolved point | reference |
|---|---|---|---|
| descriptor+9 bit0 set | setup routine calls R5 callback; stub 0x00121E9C sets R5=0x00121ED0 | runtime selection of the stub and descriptor/base identity | [22 §10.14](22-global-01070604-store-paths-and-dispatch-followup.md) |
| descriptor+9 bit0 clear | same stub calls R6=0x00122258 instead | runtime descriptor contents | [22 §10.14](22-global-01070604-store-paths-and-dispatch-followup.md) |
| descriptor+0x0C bit7 | separate descriptor-chain termination test | chain ownership/runtime pointer | [22 §10.14](22-global-01070604-store-paths-and-dispatch-followup.md) |


### 1.23 descriptor callback registration versus callback execution

| stage | confirmed operation | unresolved point | reference |
|---|---|---|---|
| 0x00121E48 registration | descriptor+4 callback is stored at base + 4*(descriptor+8 byte); 0x00120144 is skipped as sentinel | runtime descriptor contents and upper-level registration caller | [22 §10.15](22-global-01070604-store-paths-and-dispatch-followup.md) |
| 0x00121F68 execution selection | descriptor+9 bit0 selects R5 or R6 callback | runtime stub selection and base identity | [22 §10.14–10.15](22-global-01070604-store-paths-and-dispatch-followup.md) |


### 1.24 descriptor iterator and callback 0x00121EBC

| routine / site | confirmed behavior | unresolved point | reference |
|---|---|---|---|
| 0x001220E8 / 0x00122114 | pre-callback descriptor+0 runs first; descriptor+4 is then registered by 0x00121E48; descriptor+0x0C bit7 terminates the chain | upper-level selection of this iterator and runtime descriptor identity | [22 §10.16](22-global-01070604-store-paths-and-dispatch-followup.md) |
| callback 0x00121EBC | registers callback slot, calls 0x00121C2E for metadata adjustment, then tail-calls 0x00121A54 to copy base+0xA8 to long[base+0xC0] destination for byte[base+0xEC] count | runtime descriptor/base and top-level stub selection | [22 §10.16](22-global-01070604-store-paths-and-dispatch-followup.md) |
| 0x0012217C | called indirectly at 0x00121618 after base+0xC4 sentinel gate, and at 0x00124E32; predicate on base+0xDA/+0xDC/+0xDE selects 0x001221C8 or 0x00122200 | higher caller conditions and relationship to Round 68 targets | [22 §10.16](22-global-01070604-store-paths-and-dispatch-followup.md) |
| 0x001221C8 loop | copies from long[base+0xC0] to base+0xA8; descriptor+9 bit0 controls loop continuation | whether same runtime descriptor chain as 0x001220E8 | [22 §10.16](22-global-01070604-store-paths-and-dispatch-followup.md) |


### 1.25 global 0x01070604 pack/unpack paths

| routine / site | confirmed behavior | unresolved point | reference |
|---|---|---|---|
| writer 0x0013909E | packs record+0xF6..+0xFA and adds 0x01000000 before Store to global 0x01070604 | upper caller and runtime gate | [22 §10.17](22-global-01070604-store-paths-and-dispatch-followup.md) |
| reader 0x001390BC | subtracts 0x01000000 from global and unpacks five fields to record+0xF6..+0xFA | post-read path and temporal relation to writer | [22 §10.17](22-global-01070604-store-paths-and-dispatch-followup.md) |
| reader call site 0x0013A138 | only literal xref found in [0x000000,0x160000); called when byte[base+0xD8] & 0xF0 equals 0x20 | upper caller of 0x0013A0EC and record identity | [22 §10.17](22-global-01070604-store-paths-and-dispatch-followup.md) |


## Round 68-A追加caller索引（2026-12-11）

| アドレス | 確認できた処理・接続 | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x00113244` | `R4=long[0x0043E1D0]`、`R5=long[0x0043E1BC]` を設定し `0x00137A38` をcall。両値は36-byte stride tableのindex | index writerの上位caller、runtime ordering | [22 §10.20](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00137A38`／`0x00137A96` | `R13=0x0106BE04+signext16(36*R4)`、R12=`long[R13+0x14]` を設定後、条件付きで `0x00138C34` をcall | table field意味、wrapper上位caller | [22 §10.20](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x00113286`／`0x001383BA`／`0x001383D6` | wrapperから512-count loop routineへ入り、最後に `0x00138C34` をcall。chain内でR12を設定しない | R12を供給する上位caller | [22 §10.19](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x001132B2`／`0x001382C6`／`0x001383A0` | wrapperからroutineへ入り、R12=0を設定後512-count loopを実行し `0x00138C34` をcall | wrapper上位caller、loop中のR12最終値の条件 | [22 §10.19](22-global-01070604-store-paths-and-dispatch-followup.md) |


| `0x0010C4B0`／`0x0010C4F0` | R4 byteを7-bit化し、複数gate後に `[0x0043E1D0]` へindex Store | 上位caller／dispatch source | [22 §10.20](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0010AF1A`／`0x0010FF20` | `[0x0043E1BC]` へのliteral-based Store site。後者は `0x0010FDF2` 内でR11=0をstore | `0x0010AF1A` のR4生成元、両pathの上位caller | [22 §10.20](22-global-01070604-store-paths-and-dispatch-followup.md) |


## Round 69 — 0x0010C4B0 caller追跡

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x0010C4B0` | R4 byteを7-bit化し、3条件gateと`0x00137524` return !=16を満たす場合に`0x0043E1D0`へStore | 上位caller、R4生成元、dispatch source | [22 §10.20–10.21](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0010C4B0` xref audit | `[0x000000,0x1F6000)`でabsolute／split-halfword pointer、direct BSR/BRA targetを未検出。低位側BRAF tableと既知generic descriptor chainも照合済み | register-indirect JSR/JMP、BSRFのRn dataflow、runtime RAM callback slot、R4生成元 | [22 §10.21–10.21.4](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0010C730` BRAF | table base `0x0010C738` の別dispatchを確認 | 他のdispatch table／runtime callbackとの関係 | [22 §10.21](22-global-01070604-store-paths-and-dispatch-followup.md) |
| `0x0043E23B` | `0x00109D50` は条件付き0→1 increment、`0x00111F84`／`0x00111782` は条件付きで2をstore。zero/decrement pathも複数 | E23A=0x3Aとの同時成立、upper caller、runtime ordering | [22 §10.21.9](22-global-01070604-store-paths-and-dispatch-followup.md) |
| E23B nonzero writer caller xref | `0x00109C82`／`0x00111EF8` のdirect address/BSR/BRA textual xrefは `[0x000000,0x174000)` の93 chunkでentry行以外未検出 | upper ROM range、indirect/BSRF/callback caller、runtime ordering | [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md) |
| Round 69 snapshot gate照合 | 11 snapshot全点で3 gate不成立 | snapshot間の一時的gate成立、caller／R4生成元 | [22 §10.21.5–10.21.6](22-global-01070604-store-paths-and-dispatch-followup.md) |
| E23A value source | mode5/index6で `0x001D2744` を選択し、entry `+1` byte `0x3A` をstateへ供給する静的経路 | DFF8=5/DFFA=6の実機到達条件 | [22 §10.21.7](22-global-01070604-store-paths-and-dispatch-followup.md) |
| DFFA writer | `0x00107168` は `0x00421574`、`0x0010891C` は `0x00421C51` から `0x0043DFFA` へstore（引数コード16） | 上位caller、引数コード16の生成元、両source globalのwriter | [22 §10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md) |
| DFF8 writer | `0x001084DE` はDFF8=09、`0x0010C790` はDFF8=01。ほかに `0x00109642`／`0x00109996`／`0x00109B40` 等の部分writer候補あり | DFF8=5のwriterと上位caller | [22 §10.21.9–10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md) |
| DFFA writer candidates | `0x00107196`←`0x00421574`、`0x0010893E`←`0x00421C51`、`0x000F5E7A`←`0x0042156D`、`0x000D4830` reset=0 | source fieldsの全writerと各routineの上位caller | [22 §10.21.8](22-global-01070604-store-paths-and-dispatch-followup.md) |





| 0x000FA1C4 DFF8–DFFB record copier | R4 base／R5 indexで4-byte stride recordをDFF8–DFFBへ適用。FF fieldをskip、DFF8はFE以上をskip | callerのR5生成元、mode5を含むrecord source | [22 §10.21.9](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 0x000FA1C4固定source table scan | 35 literal callsite／29 fixed base／609 recordを走査。record[0]=05は0件 | 別DFF8 writer、未確認callsite、computed source base | [22 §10.21.9–10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 0F帯DFF8 setters | 0x000F3B14/0x000F3B6Aと0x000F975AはDFF8=1、0x000F5F2EはDFF8=1かつDFFA=5から2へ遷移 | DFF8=5 writer、DFFA=5の供給元 | [22 §10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 10C–10F帯DFF8 register def-use | 0x0010C78C、0x0010Dxxx、0x0010Exxx等でsource registerをprologueまで追跡。確定した各siteはDFF8=1 | 未判定R13/R12 store、DFF8=5 writer | [22 §10.21.12](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 0x0010C4B0 R4 input | R4はbyte値（pointerではない）。下位byteを0x7F maskし、unsigned値0..127をhelper／E1D0へ渡す | callsite、R4 byte生成元、値の意味 | [22 §10.21.13](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 0x0010C4B0 relative-offset snapshot scan | 11 snapshotでC4B0／04B0／B0C4のraw byte一致なし | runtime-generated offset、別base／encoding、caller | [22 §10.21.14](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 0x00137524 gate | R4 indexで36-byte tableをlookup。entry+2 bit6 clearならreturn 16、setならcopy後status path | table entry意味、caller／index生成元 | [22 §10.21.15](22-global-01070604-store-paths-and-dispatch-followup.md) |


| 0x0010C4FA tail-call | R4=0x001DCA74、R5=R8を0x000FA1C4へ渡す。table index0..5はmode0、6..20はFF sentinel | 0x0010C4FA caller、0x0010C4B0との関係は未確認 | [22 §10.21.16](22-global-01070604-store-paths-and-dispatch-followup.md) |


| DFF8 writer 0x001084DE | R13 literal 0x420B0009の下位byteをstoreしDFF8=09。mode5 sourceではない | R0==1の上位条件 | [22 §10.21.10](22-global-01070604-store-paths-and-dispatch-followup.md) |

| DFF8 writer 0x0010C790 | 0x0010C4FA routine内。R11=1を初期化後再定義せず、R4==0 branchでDFF8=01をstore | mode5 writerは未発見 | [22 §10.21.11](22-global-01070604-store-paths-and-dispatch-followup.md) |


| Round 69 caller recheck memo | `0x0010C4B0` entry境界・近傍BRAFの再照合、既存xref監査範囲、未解決のRn def-use作業 | register-indirect caller／R4 byte生成元 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| `0x001124FC` | `R14=0x0043E194`、selector `byte[0x0043E195]` で `0x001DCE4C` の35-entry／12-byte-stride tableをdispatch。index 28→`0x00113244`、31→`0x001132DE` | selector writer、dispatcher上位起動条件 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x001169AC`／`0x001169BC` | `0x001169AC` routineが `0x0012C9CC`、`0x000BDE76` の後に `0x001124FC` をcall | `0x001169AC` の上位起動元、loop条件 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x001DCE4C` | 35 records、12-byte stride。`+0x00` callback table index 28=`0x00113244`、31=`0x001132DE` | `+0x04` pointer fieldの用途、`+0x08` flagの意味 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| 0x0043E195 | direct store候補: 0x0010895C=34、0x001091B2=15、0x0010A478=15、0x0010A4CC=15、0x0010AF32=31、0x0010BD6A=33、0x00111142=9 | writer routine entry／上位caller、dispatcher消費時点 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| 0x0043E195追加store | 0x00110596=4、0x0011081A=12、0x001108AC=10、0x0011098E=14、0x00110B70=0。確認済み全12 siteの固定値に28は未出現 | index 28の生成元、computed store／別経路、各writerの上位caller | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| 0x0043E195 selector store追加 | 0x10C000-0x10FFFFで14 site追加、既確認と合計26 site。今回値: 29,4,23,23,23,23,23,22,25,22,25,23,4,32。固定値28は未検出（調査範囲限定） | 残りROM chunkのstore網羅、writer上位caller、index 28の生成経路 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| ROM listing literal横断scan | 0x100000–0x17FFFFの32 chunkで0043E194の明示literalなし。0x0010C4B0を指す明示pointer literal／direct xrefも未検出 | JSR @Rn／JMP @Rnのregister def-use、RAM callback slot、computed target | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| Indirect call scan pilot | 0x10C000–0x10FFFFでJSR @Rn／JMP @Rnを256箇所抽出。C4B0 target確定siteはまだ0 | target register def-use、table／RAM callback slot、R4 input生成元 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| C4B0 literal再確認 | 0x108000–0x10BFFF、0x10C000–0x10FFFF、0x110000–0x113FFFで明示target literalなし | indirect target registerのtable／RAM slot def-use | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |

| Indirect-call target部分追跡 | 代表的R1/R2/R3/R11 callsiteはPC-relative literal由来の固定target | 残りregister、RAM/table由来target | 23-round69-10c4b0-caller-recheck.md |

| R8/R10/R13 target追跡 | R8=0x001361D6、R10=0x0013B08A、R13=0x0013AF14の固定target群 | 残りindirect callのtarget解決 | 23-round69-10c4b0-caller-recheck.md |

| R9/R12/R14 target監査 | R9 call 1件は0x000C91F8、R12/R14 callなし（対象chunk） | 他chunkおよび別形式のindirect target | 23-round69-10c4b0-caller-recheck.md |

| 隣接chunk間接callパイロット | R12: 0x000CF3EC/0x000CED52、R13: 0x000CF044（個別確認） | 未解決call群と全件def-use | 23-round69-10c4b0-caller-recheck.md |

| 0x100C80 R13 call群 | R13=0x000CED52 (0x100C0Eで設定) | BRAF相対分岐テーブルのtarget解析 | 23-round69-10c4b0-caller-recheck.md |

| 0x100C3A BRAF table | index 0–9の分岐先を解決 | 各ブロックの機能意味・C4B0接続 | 23-round69-10c4b0-caller-recheck.md |
| 0x100EA0 BRAF table | index 0–9の分岐先を解決 | 各ブロックの機能意味・C4B0接続 | 23-round69-10c4b0-caller-recheck.md |

| 0x104000–0x107FFF indirect-call pilot | C4B0 literal 0件、間接呼出し333箇所抽出。冒頭の一部ターゲットのみ個別解決 | 全333箇所のtarget def-use、RAM/table経由 | 23-round69-10c4b0-caller-recheck.md |

| `0x00142xxx` RAM callback dispatch | `0x00142950`等は`0x0043FDD8+R12`、`0x00142CF8/0x00142D18`は`0x0043FDEC+R0`からtargetをload。call時R4=stack buffer pointer。6 snapshotの該当10 longwordは全て0 | runtime registration時点、別snapshot／別実行状態 | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x00145524` | `0x00145574`の16-entry jump tableは同一copy routine内のentryへ分岐。C4B0 targetなし | なし（当該tableの範囲） | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x00148724 JSR @R0` | R0=`long[R14+12]`、R5=`long[R14+4]`、R4=`MOV.B @R11+,R4`。C4B0とargument shape一致の最優先候補 | R6 object producer、+12 target writer、R0==`0x0010C4B0`の実証 | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x00148724` static target check | 全126 ROM chunksで `0010 C4B0`／`0014 86EC` word pairなし。10 RAM snapshotsでも両pointer値なし | dynamic registration、R6 object、object+12 target producer | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x00154108` / `0x01079CF0` | R3=`long[0x01079CF0]`、R4=input byte、R5=output buffer。setter `0x0015251C→0x00153AEA→0x001540BA` がcaller R4をslotへ保存 | external/API callerのR4値。slotにC4B0が登録されるか | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x0015405A` → `0x00154108` | Append caller R5 byte is stored at `0x01079CCD+count`; later loaded into callback R4. Count at `0x01079CEF`, max 34 | external append caller and its R5 source | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x0011214E/0x001121E2 → 0x000C91F8` | Conditional R4=28 event-code producer; writes payload at `0x00421104` and event bitmaps | Distinguish event code 28 from selector `0x0043E195`; E195 writer remains unknown | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x001124FC` index 28 | E194 bit0 clear, E196=0, E195<35; index28 record +8=1 invokes pre/post handlers around `0x00113244` | Full preflight truth table and E195=28 writer | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x0010C4B0 → 0x0043E1D0` | R4 masked to 7 bits; gates E23A=58, E23B=0, E1A8 bit0=0; helper 137524 return !=16; then Store R14 to E1D0 | Which indirect caller registers C4B0; E195=28 writer/order | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x00113244 → 0x00137A38` | Loads E1D0 into R4 and E1BC into R5, then calls 137A38 | Dispatcher selector E195=28 and preflight gates | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| C4B0 E1A8 gate polarity | `TST #1,R0; BF` means bit0 clear is required | Recheck any further SH-2 flag branches | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x0015405A → 0x00154108` | Appends incoming R5 byte to `0x01079CCD`; dispatcher loads each byte into R4 and calls `long[0x01079CF0]` | Runtime callback value and external setter caller | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x001540E4` callback invoker | 直接callerは`0x00153314`／`0x00153A06`／`0x00154738`。`0x01079CF0`のcallbackをinput byte R4／output cursor R5で呼び、countを処理後clear | runtime slot value、callerの上位dispatch | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x0015251C→0x00153AEA→0x001540BA` | setter entry R4を`0x01079CF0`へstore。trampolineはR4を変更しない | setter caller、R4 value source、C4B0登録の有無 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x0015405A` append/reset | entry `0x0015405A`（prologue first instruction `0x0015405C`）。static callsite 8箇所（6 literal-load＋2 BSR）、7 caller routine。caller R5 byteを`0x01079CCD+count`へ追加、count上限34 | caller上位chain、R5 producer、helper後のR4によるappend/reset判定 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x0015351A` R4 source | `0x00152030/0x00152092` caller R4=`0x0107A010` via `153ADA→155ED4`; 155ED4 returns address literal. Store resolves to `[0x0107A014]=0x0107A010` after init | state-pointer path; not evidence of C4B0 callback target | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x00153274` caller | `0x0015195A` passes R4=`0x010781CC` from local stack and R5 from incoming caller | upper caller and R5 source; callback slot remains independent | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |
| `0x00154688` callers | `0x001524F6`, `0x00152504`, plus tail-JMP stub `0x0015342A`; then `0x00154738→0x001540E4` | callback slot runtime value | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |

| `0x001514B8→0x001526D0→0x00152836` | setup sequenceが`0x00152848`で`long[0x01079CF0]=0`をstore。callback slot clear path | `0x001514B4`上位caller、clear後のsetter実行順序 | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x00151940→0x0015195A→0x00153274` | R4=`0x010781CC`、R5=entry caller由来。153274後にcallback invoker pathへ進む | `0x00151940` upper caller、R5 source。setter `0x0015251C`のtarget R4とは別dataflow | [23-round69-10c4b0-caller-recheck.md](23-round69-10c4b0-caller-recheck.md) |
| `0x001486EC` object+12 audit | `0x0043E604..0x0043E85C` descriptor familyは+12にflag-clear handlersを設定するが、+4はscalar `0x98`、+8はbyte state。`0x001486EC` buffer-object型との一致なし | R6 object provenance、同型+12 writer | [23 Round 69](23-round69-10c4b0-caller-recheck.md) |


## Round 70 — Callback registration and alternate object path

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x01079CF0` | `0x00152848` clear、`0x001540BE` setter Store、`0x001540F0` reader、`0x00154108` callback call | setter caller／登録R4／runtime slot値。既存snapshotのcapture window外 | [25-round70-callback-registration-and-object-path.md](25-round70-callback-registration-and-object-path.md) |
| `0x0015251C→0x00153AEA→0x001540BA` | R4を変更せずslot `0x01079CF0`へStoreするtail-call chain | setter callerはROM全126 chunk監査で未検出。外部/APIまたはcomputed dispatchは未証明 | [25 Round 70](25-round70-callback-registration-and-object-path.md) |
| `0x0015405A→0x00154108` | append caller R5 byteを`0x01079CCD+count`へ保存し、callback R4へ渡す。count上限34 | 8 callsiteの上位callerとR5 byte生成元 | [25 Round 70](25-round70-callback-registration-and-object-path.md) |
| `0x001486EC / 0x00148724` | R6 object、+4 context/output pointer、+8 progress、+0x0C callback pointer。+4/+8の局所writerと+0x0C readerを確認 | R6 object creator、+0x0C writer、runtime target | [25 Round 70](25-round70-callback-registration-and-object-path.md) |


## Round 70追補 — VBR+0xFC indirect callback

| 対象 | 確認できたこと | 未解決事項 | 詳細 |
|---|---|---|---|
| `0x000423E8` | `STC VBR,R1`→`ADD R0,R1`（R0は`EXTU.B #-4`後で`0xFC`）→`MOV.L @R1,R1`→`JMP @R1`。従ってtargetは`long[VBR+0xFC]` | VBR runtime値、vector slot値 | [25 Round 70 §8](25-round70-callback-registration-and-object-path.md) |
| `0x001247E8` R8 target | literal `0x000423E8`をR8へload。5 callsite `0x001248AC/0x0012490E/0x00124998/0x001249E4/0x00124A30`はdelay slot `MOV #20,R4` | VBR+0xFCがC4B0か、20のC4B0側意味／gate | [25 Round 70 §8](25-round70-callback-registration-and-object-path.md) |
| lower ROM VBR write audit | `0x000000–0x07FFFF` decoded listingで実行VBR write未検出。raw `0x48FA` at `0x0004F412`はdata-like sequence内で実行性未確認 | upper ROM／RAM code／external bootからのVBR設定、runtime VBR値 | [25 Round 70 §8](25-round70-callback-registration-and-object-path.md) |


## Round 70 VBR opcode audit — corrected result

| 対象 | 現在確認できること | 状態・注意 | 詳細 |
|---|---|---|---|
| SH-2 `LDC Rm,VBR` / `LDC.L @Rm+,VBR` | 正しいopcodeは `4n2E` / `4n27`。ROM listing全126 chunk `0x000000–0x1F5FFF`を再検索 | 前回の `4nEA/4nFA`検索結果は無効。opcode-shaped word候補は存在するが実行VBR writeは未確定 | [25 Round 70 §9](25-round70-callback-registration-and-object-path.md) |
| `0x001550AA` | `412E`候補。周辺はdata/code境界未確定 | entry point・branch target・literal xref・到達性を追加確認する | [25 Round 70 §9.3](25-round70-callback-registration-and-object-path.md) |
| `0x0015E8C4` / `0x001D4B1A` | VBR opcode-shaped wordがASCII text内に出現 | data false positive | [25 Round 70 §9.3](25-round70-callback-registration-and-object-path.md) |
| `[VBR+0xFC]` | `0x000423E8` がvector slotを読む | VBR runtime値・slot target・C4B0との一致は未確認 | [25 Round 70 §8–9](25-round70-callback-registration-and-object-path.md) |


## Round 70 callback input buffer producer

| 対象 | 確認できたこと | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0015405A` | 8 static callsiteのR4/R5を再構成。R4=0でcount reset、R4!=0かつcount<34でR5 byte append。append候補byteは1–6とconditional 0/2/1/3の組み合わせ | R12/R13上位生成元、`word[R13+0x2C]` fieldの意味、`0x00153274` direct caller（adjacent chunk未検出）、実行時call順序 | [25 Round 70 §11](25-round70-callback-registration-and-object-path.md) |


| Round 70 — `0x0015405A` record-field byte producer | `0x001541CC→0x00154204→0x00154260` selects byte 0/2; `0x001542CA→0x00154304→0x00154380` selects byte 1/3. Both use `word[record+0x2C]` and record pointers in table `0x010787FE` (46-byte stride, up to 50 entries) | `+0x2C==3` の意味、record tableの初期化・全writer、`0x00154F00` upper caller | [25 §13](25-round70-callback-registration-and-object-path.md) |
| Round 70 — `0x0015412E` indirect caller | `0x00154F00` loads literal `0x0015412E` at `0x00154FC4` and calls it via `JSR @R3`; args R4=R11, R5=R12, R6=R10, R7=R13 plus one stack word | `0x00154F00` upper caller／argument origins; no connection to setter `0x0015251C` established | [25 §13](25-round70-callback-registration-and-object-path.md) |


## Round 71 addendum — callback registration / dispatch

| アドレス | 現在確認できる用途 | 状態・注意 | 詳細 |
|---|---|---|---|
| `0x0015251C` | setter trampoline entry。R4を変更せず `0x00153AEA → 0x001540BA` へ進む | callerとentry R4の生成元／実値は未確認 | [27-round71-callback-setter-r4-vbr-separation.md](27-round71-callback-setter-r4-vbr-separation.md) |
| `0x01079CF0` | RAM callback target slot。setter entry R4を保存し、invokerがtargetとして読む | runtime slot値はsnapshot範囲外で未取得 | [25 Round 70](25-round70-callback-registration-and-object-path.md)、[27 Round 71](27-round71-callback-setter-r4-vbr-separation.md) |
| `0x000423E8` | `long[VBR+0xFC]` を読みindirect jumpするVBR dispatcher | VBR runtime値／vector target未確認。RAM slotとは別機構 | [25 Round 70 §8–9](25-round70-callback-registration-and-object-path.md)、[27 Round 71](27-round71-callback-setter-r4-vbr-separation.md) |
| `0x0010C4B0` | R4 byteを7-bit化し、条件成立時に `0x0043E1D0` へStore | RAM slot／VBR targetとの接続は未立証 | [23 Round 69](23-round69-10c4b0-caller-recheck.md)、[27 Round 71](27-round71-callback-setter-r4-vbr-separation.md) |


## Round 72 — VBR vector #63 default handler path

| 対象 | 現在確認できること | 状態・注意 | 詳細 |
|---|---|---|---|
| `0x000000FC` | ROM vector table longwordは `0x00040B18` | VBR=0の場合のdefault entry。runtime VBR値は未確認 | [28-round72-vbr-default-vector-path.md](28-round72-vbr-default-vector-path.md) |
| `0x000423E8` | R0=`0xFFFFFEF1` markerを渡し、`long[VBR+0xFC]`へindirect jump | VBR runtime値／slot targetは未確認 | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x00040B18` | markerからhandler table index 14を選び、`0x000418A0`をcall | VBR=0のdefault pathに限定。runtime VBRは未確認 | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x0004069C` | handler table entry 14 = `0x000418A0`。entry 13 (`0x00040698`) = `0x000414F0` | entry14からのhelper callは固定ROM literal。C4B0はcall targetにならない | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x000418A0` | VBR=0 default target。R4=20をconditionalに `0x000420B8` へR3として渡す。descriptor pointers: context=`0xFFFFF170`、record table=`0xFFFFF1B4`、list/state=`0xFFFFF27C` | helper chain内にC4B0 call targetなし。return gateは別途 `0x41D24` を参照 | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x00041D24` | handler return dispatcher。`byte[R12+10]==1`なら `long[R13+100]` をindirect call | default descriptor target `long[0x000407D4]=FFFFFFFF`。startup flag init=0、runtime flag未取得 | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x00042204` | flag0 branchのcontext reset／`byte[context+8]` wait loop | 固定ROM routine。RAM callback slotではない | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x00041538` | handler table entry 1。VBR default entry 14ではない | `0x00041984`／`0x000412FC` pathはentry1側 | [28 Round 72](28-round72-vbr-default-vector-path.md) |
| `0x000414F0` | handler table entry 13。VBR default entry 14ではない | 別routineとして扱い、default pathと混同しない | [25-round69-vbr-fc-vector-followup.md](25-round69-vbr-fc-vector-followup.md) |
| `0x0015251C` / `0x01079CF0` | setter entry R4をRAM callback slotへ保存。clear `0x00152848`、setter store `0x001540BE`、invoker `0x001540EE–0x00154122` | setter caller／R4 source／runtime slot値は未確認。既存listing・snapshot coverage外 | [29 Round 73](29-round73-setter-caller-capture-boundary.md) |



## VBR default handler context state

| Address / routine | Current confirmed use | Status / caution | Detail |
|---|---|---|---|
| `0xFFFFF178` / context+8 | byte gate initialized 0; helper `0x41BD0` conditionally stores 1; return dispatcher `0x41D24` tests and clears it before record/context restore | Product-level name and runtime transitions unconfirmed; do not confuse with low nibble of word[context+8] | [30 Round 75](30-round75-vbr-context-plus8-gate.md) |
| `0xFFFFF179` / context+9 | initialized to 1; included as low byte of word[context+8], whose low nibble is tested at `0x418CC` | Individual bit meanings unconfirmed | [30 Round 75](30-round75-vbr-context-plus8-gate.md) |
| `0xFFFFF17A` / context+10 | callback enable; exact value 1 selects callback paths at `0x41D5E` and `0x41E30` | Runtime value and non-default descriptor setup unconfirmed | [28 Round 72 / Round 74](28-round72-vbr-default-vector-path.md) |
| `0xFFFFF17B` / context+11 | byte initialized to 0; not the index read by `0x41BD0` | `0x41BD0` reads byte+11 from the node object pointed to by long[context+0] | [30 Round 75](30-round75-vbr-context-plus8-gate.md) |
| `0xFFFFF1B4` | default descriptor `R13+64` record base; record helpers use 20-byte stride | Entry field meanings require runtime/data correlation | [30 Round 75](30-round75-vbr-context-plus8-gate.md) |
| `0xFFFFF27C` | system-table+88 target; state structure (at least 20 bytes accessed; total size unknown) with fields +0/+2/+4/+8/+10, used by helper 0x41C64 | Not an 8-byte-entry array; field semantics partly unknown | [36 Round 81](36-round81-vbr-record-counter-and-state-object.md) |
| system-table+92 / `0x000407CC` | Separate optional pointer to count(+18) 8-byte-entry array; static value is `0xFFFFFFFF` | Runtime target and writer unknown | [36 Round 81](36-round81-vbr-record-counter-and-state-object.md) |
| `0xFFFFF1B4` record+16 | Runtime decrement at 0x041652; counter aggregation by 0x041C64 | Counter unit and producer unknown | [36 Round 81](36-round81-vbr-record-counter-and-state-object.md) |
| `0x00041BD0` | conditional record/list update; may set context+8 gate | Caller register provenance and product semantics unresolved | [30 Round 75](30-round75-vbr-context-plus8-gate.md) |
| `0x00041D24` | return dispatcher; tests context+8 before context restore and context+10 callback gate | Full runtime branch frequency unknown | [28 Round 72](28-round72-vbr-default-vector-path.md), [30 Round 75](30-round75-vbr-context-plus8-gate.md) |


## VBR node status and shared record helpers

| Address / routine | Confirmed use | Caution | Detail |
|---|---|---|---|
| word[long[0xFFFFF170]+8] | VBR handler status word; low nibble and bit 0x10 gate record helper | Not the same as word[0xFFFFF178]; context+8 is a byte gate | [31 Round 76](31-round76-node-status-and-shared-record-helpers.md) |
| 0x00041BD0 | Shared record helper, 6 ROM callsites | R2 object family and product semantics unresolved | [31 Round 76](31-round76-node-status-and-shared-record-helpers.md) |
| 0x00042010 | Shared record helper; can set context byte 0xFFFFF178 | 6 ROM callsites; not called directly by 0x418A0 | [31 Round 76](31-round76-node-status-and-shared-record-helpers.md) |
| 0xFFFFF178 | Context byte gate; written by at least 0x41BD0 and 0x42010 paths | Runtime writer ordering and clear paths unresolved | [31 Round 76](31-round76-node-status-and-shared-record-helpers.md) |


| Address / routine | Confirmed use | Caution | Detail |
|---|---|---|---|
| node status word bit 0x0010 | 5 set sites in 0x040000–0x043FFF chunk; each calls 0x42010 | Not yet a ROM-wide exhaustive writer list; object lifecycle unresolved | [32 Round 77](32-round77-node-status-bit10-writers.md) |


| Address / routine | Confirmed use | Caution | Detail |
|---|---|---|---|
| 0xFFFFF17A (context+10) | Return dispatcher selector: 0 chooses register restore + RTE; 1 diverts to callback/continuation path | Exact higher-level meaning and runtime set event not yet established | [33 Round 78](33-round78-context-plus10-return-mode.md) |


| Address / routine | Confirmed use | Caution | Detail |
|---|---|---|---|
| system-table +100 (0x407D4 when base=0x40770) | Shared callback/service pointer for alternate return and service paths; R1 supplies operation selector | Static value is 0xFFFFFFFF; runtime installation not found in current 16 KiB chunk | [34 Round 79](34-round79-alternate-return-callback-slot.md) |
| 0x041E50 | Links/initializes object via system-table +104/+108, allocates 36-byte structure, sets context+10 | Object semantic role and runtime caller conditions unresolved | [34 Round 79](34-round79-alternate-return-callback-slot.md) |


| Address / routine | Confirmed use | Caution | Detail |
|---|---|---|---|
| 0xFFFFF1B4 | VBR return record table, 20-byte stride; record+12 is saved stack/frame pointer | Other fields and runtime population unresolved | [35 Round 80](35-round80-system-table-record-list-layout.md) |
| 0x041E94 | Central RAM initializer driven by system-table pointer/count descriptors | Does not itself establish semantic names of all initialized structures | [35 Round 80](35-round80-system-table-record-list-layout.md) |

| 0xFFFFF1B4 record+12 | R15 saved at 0x040AE8/0x040B66/0x0414C4; loaded into R15 by return dispatcher 0x041D5C | Runtime event selecting each writer path remains to be mapped | [37 Round 82](37-round82-record-stack-pointer-writers.md) |

| Context +8/+9/+10 | 0xFFFFF178 pending-work gate; 0xFFFFF179 entry/reentry byte; 0xFFFFF17A return-mode selector | Do not conflate; Round 83 compares entry tests and writer gates | [38 Round 83](38-round83-record-save-path-comparison.md) |

| Context +8/+9/+10 access inventory | +8 pending-work gate; +9 entry/dispatch state; +10 callback/continuation mode | Full producer call graph and semantic labels still open | [39 Round 84](39-round84-context-byte-access-inventory.md) |

| Context+8 / context+6 | Set by 0x041BD0 and 0x042010 under node-index bounds/selector conditions; +6 may hold index or -1 sentinel | Exact +6 semantics and full producer graph unresolved | [40 Round 85](40-round85-pending-work-gate-producers.md) |

| Context+6 / 0xFFFFF176 | Dispatch selector/index: dispatcher indexes system-table+60, maps to a record index, then selects 20-byte record from +64; -1 sentinel | Exact index domain and cross-caller consistency unresolved | [41 Round 86](41-round86-context-plus6-dispatch-selector.md) |

| 0xFFFFF19C / system-table+60 | 4-byte selector-map entries; count from system-table+6; word+0 maps to record index used by dispatcher; word+2 is helper-managed secondary field | Exact semantic roles of both halfwords and map population sequence remain open | [42 Round 87](42-round87-selector-map-entry-layout.md) |

| 0xFFFFF17C bitmap / selector domain | Helpers set/clear bits using node byte+11; scanner 0x041DCE–0x041E2A produces context+6 | Static map count=6 conflicts with apparent scan index range; runtime/domain conversion unresolved | [43 Round 88](43-round88-bitmap-and-selector-domain.md) |


## 2.5 Round 99 — E240/E282 indexとclear helper

| ROM address | 現在確認できる用途 | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x000D1348` | E282の66 bytesをzero clearし、E2C7 flagもzeroにするhelper。同subrangeで7 direct BSR sites | caller条件・clear頻度 | [46 Round 99](46-round99-e240-index-bound-and-e282-clear.md) |
| `0x000D136A` | E240 writer loop。R14=0から1ずつ増加。subrange内direct callers 3箇所はR4=16／32 | 残るindirect callers、caller条件、実行時更新範囲 | [46 Round 99](46-round99-e240-index-bound-and-e282-clear.md) |
| `0x000D167A–0x000D1682` | E240 writer loopのincrement／bound compare | 呼出側boundの設定元 | [46 Round 99](46-round99-e240-index-bound-and-e282-clear.md) |
| `0x000D152C–0x000D156E` | E00C gateに応じたE240[index] step update、127 clamp | E00C gateの製品上の意味・runtime条件 | [46 Round 99](46-round99-e240-index-bound-and-e282-clear.md) |


## 2.6 Round 100 — 64-mode E240/E282 loop

| ROM address | 現在確認できる用途 | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x000D1F04` | mode value 2から呼ばれる64-mode routine。R12=0から64まで進み、E240[index] writer pathsとE282 smoothingを実行 | 各indexの分岐条件、E00C gateの意味、実行時の値 | [47 Round 100](47-round100-64mode-e240-e282-64index-loop.md) |
| `0x000D2766–0x000D2770` | 64-mode meter loopのincrement／64終端比較／back edge | branch別storeの実行条件 | [47 Round 100](47-round100-64mode-e240-e282-64index-loop.md) |


## 2.7 Round 101 — E00C clear／fill candidate

| ROM address | 現在確認できる用途 | 未確定事項 | 詳細 |
|---|---|---|---|
| `0x0043E00C` | 64-mode meter loopのindex gate。0CDD14 callerは66-byte zero clear branchへ渡す | nonzero writer、clear/fill順、gateの製品上の意味 | [48 Round 101](48-round101-e00c-clear-and-mapped-buffer-path.md) |
| `0x0012558C` | R5 parameterでdispatch。既知E00C callerは`0x125D96` clear branch。別branch`0x1258D0`はmapping table＋record+0x0Bから66-byte output | 各callerのR4 destination、E00C fill branch caller | [48 Round 101](48-round101-e00c-clear-and-mapped-buffer-path.md) |
| `0x00125D96` | R4 destinationの64 bytes＋2 bytesをzero clear | ほかのdestination caller、呼出条件 | [48 Round 101](48-round101-e00c-clear-and-mapped-buffer-path.md) |
| `0x001258D0` | 64-entry mapping tableでrecord field +0x0BをR4 destinationへ出力し、追加2 bytesを付加 | R4がE00Cを指すcallerの有無 | [48 Round 101](48-round101-e00c-clear-and-mapped-buffer-path.md) |
