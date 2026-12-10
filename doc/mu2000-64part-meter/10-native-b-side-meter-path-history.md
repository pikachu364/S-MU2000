# 10-native-b-side-meter-path.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [10-native-b-side-meter-path.md](./10-native-b-side-meter-path.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# B側Native音量経路の再確認（固定ソース: 4032712f56184d795e8d739036dd6b4915d524ab）

調査日: 2026-12-10  
対象: B側（通常割当で内部part index 16～31）のNative meter値が動かない原因  
ソース変更: **なし**。この文書はdocsブランチの調査記録であり、製品ソースには手を加えていない。

## 結論

**B側のメーター不動は、Native発音経路とFirmware fallback経路の両方で、meter値の保持・集計が16要素に制限されていることによって説明できる。**

- Nativeで受理されたNote OnはNative event queueへ進み、m_fw_meterには記録されない。後段のfill_meter(dst, 16)はpart >= 16を除外するため、B側の内部index 16～31は集計されない。
- Nativeで受理されずFirmwareへ委譲されたNote Onはm_fw_meter[part]へ記録しようとするが、その更新条件がpart < 16であるため、同じく内部index 16～31は記録されない。
- さらにm_meter_lv[16]／m_meter_smooth[16]とdraw_meter()の参照範囲も0～15に固定されている。仮に集計値だけを64要素へ広げても、現行描画関数はindex 16～63を描画しない。

したがって、B側の問題は単一のfill_meter()条件だけではない。**Native集計、Firmware fallback値の保持、平滑化配列、表示bank→LCD cell写像**が一連の変更対象になる。

## 1. B入力から内部part indexへの変換

src/xg/native_driver.h の rcv_part(port, ch)（2906行付近）は、want = port * 16 + ch を作り、64パートを走査して各partのRAM part_base(p) + 0x04 がwantと一致するものを探す。従って既定割当ではport B（port=1）のchannel 0～15は内部index 16～31に対応する。

ただし、これは既定割当の説明であり、実行時の最終対応はRAMの受信チャンネル設定で決まる。別partへ再割当されている場合、port Bという入力名だけからindex 16～31と断定してはならない。複数partが同じwantを持つ場合は-2を返し、Native単独処理ではなくFirmware側へ回す。

src/mu2000.cpp の native_midi()（2923行付近）はNote Onを完成させるとm_ndrv.rcv_part(port, channel)でpartを解決する。partが-1等ならreplay/fallbackへ進む。よってB側原因の判定は、実際に解決されたpartが16～31であることを前提とする。

## 2. Native Note Onからmeter集計まで

### 2.1 Nativeで受理される場合

src/mu2000.cpp のNote On処理（3008行付近）で、鍵範囲・ドラム受信条件を通過し、m_ndrv.can_play(part, note)がtrueなら、Note Onイベントをm_nqへenqueueしてreturnする。この時点でFirmware replayおよびm_fw_meter更新には進まない。

native_pump()はevent kind 1を処理するとm_ndrv.note_on(e.part, e.d0, e.d1)を呼ぶ（2695～2702行）。Native slotにはpartとvelocityが保持される。

25ms周期のmeter更新（4168行付近）はm_ndrv.fill_meter(m_meter_lv, 16)を呼ぶ。src/xg/native_driver.h のfill_meter()（2501～2516行）はdstの先頭n要素を0にしたあと全Native slotを走査するが、次の条件で対象外にする。

```cpp
if (s.part < 0 || s.part >= n || s.vel <= 0)
    continue;
```

呼び出し側のn=16なので、内部index 16～63のslotは音が鳴っていてもdstへ加算されない。native_driver自体はPARTS=64、slot数128であり、Native発音管理が16パートに制限されているわけではない。**meter集計呼び出し側が16を渡していることが直接の境界**である。

### 2.2 Firmware fallbackへ委譲される場合

can_play()がfalseの場合、Note On処理はFirmware側へreplayし、m_fw_notes[part]を更新する。その後、Firmware音をmeterへ合成する値として次を記録する（3062～3065行付近）。

```cpp
if (part < 16) {
    m_fw_meter[part] = u8(m_ndrv.part_meter(part, vel));
    m_fw_meter_at[part] = m_ne_clock;
}
```

この条件もpart 0～15に限られる。従って内部index 16～63のFirmware fallback音はm_fw_notes[64]で発音数を保持できても、meter値・更新時刻には記録されない。

### 2.3 25ms合成と平滑化

src/mu2000.cpp（4168～4185行付近）では、fill_meter(...,16)の後、p=0..15だけFirmware値を比較合成し、m_meter_smooth[p]を平滑化する。対象indexはNative値・Firmware値・smooth値のすべてで0～15に閉じている。

src/mu2000.h（1027～1031、1075～1080行付近）では次のサイズになっている。

- m_meter_lv[16]
- m_meter_smooth[16]
- m_meter_cell[16]
- m_fw_notes[64]
- m_fw_meter[16]
- m_fw_meter_at[16]

m_fw_notes[64]だけが64要素なのは発音数管理のためであり、meter値配列の拡張を意味しない。

## 3. draw_meter()がindex 16～63を扱えるか

**扱えない。** src/mu2000.cpp のdraw_meter()（2292～2370行付近）は、LCDの下段・上段それぞれ8列を処理する。各列について参照するのは次の2値だけである。

- 左側: m_meter_smooth[(c - 1) * 2]
- 右側: m_meter_smooth[(c - 1) * 2 + 1]

cは1～8なので参照indexは0～15に限定される。描画先もLCD row0/row1のcolumn1～8であり、16～63を選ぶbank offsetやmode別index変換はこの関数内に存在しない。

また、m_meter_cell[16]はLCDに置いた棒文字の前回値・所有権管理用であり、64パート分の論理meter dataとして再利用できない。LCD上のセルを誰が所有するか（Firmwareとの競合を避ける条件）も現行draw_meter()に組み込まれているため、単純にループを64回へ拡大する変更は不適切。

## 4. 原因判定と必要な変更箇所

### 原因（ソース上の確認済み事実）

1. 既定のB入力は内部index 16～31へ対応する（実際の割当はRAM +0x04で決まる）。
2. Native受理Note Onはm_fw_meter経路を通らない。
3. Native集計はfill_meter(...,16)とs.part >= n条件により16以上を除外する。
4. Firmware fallbackもpart < 16条件により16以上をmeterへ記録しない。
5. 平滑化・表示値配列とdraw_meter()もindex 0～15しか扱わない。

以上から、通常割当のB側（16～31）が不動になる直接原因は、**C++側meter pipeline全体の16要素境界**である。C/Dの内部index 32～63にも同じ制限が及ぶ。

### 変更候補（まだ実装しない）

| 箇所 | 必要な検討 |
|---|---|
| src/mu2000.cpp Native集計呼び出し | fill_meterの出力範囲を64へ拡張 |
| src/xg/native_driver.h fill_meter() | n上限設計を維持するか、64-part専用APIにするかを決める。slot走査自体は既に64 partを扱える |
| src/mu2000.h meter state | m_meter_lv／m_meter_smoothを64要素化 |
| src/mu2000.cpp Firmware fallback | m_fw_meter／m_fw_meter_atと更新・合成ループを64要素化 |
| draw_meter() | 16／32／64 mode、bank offset、Firmware表示buffer/LCD位置に従うpart→cell写像を設計 |
| LCD ownership state | m_meter_cell[16]を音量配列と混同せず、表示セルの所有権を別途設計 |

m_meter_cellを単純に64へ拡張するのではなく、論理part indexとLCD cell indexを分離する。64-modeの上下2行、32-modeの選択bank、16-modeの既存8列×左右構成を同じ写像規則に押し込まず、Firmware側の表示mode／bank情報を入力にして描画対象を決める必要がある。

## 5. 未解決・未検証

- 実機RAM上のB入力receive-channel assignmentが、対象テスト時にpart 16～31へ設定されているか（rcv_part()の実行時戻り値）。
- 32／64 modeのC++ Native meter値をLCDへ描くときの正確なpart→cell mappingとFirmware描画所有権。
- ROM側64-part表示経路（40byte buffer、0x0043E240等）へNative meter値を接続する設計を採るか、C++側で独自描画するか。
- B/C/Dの実機入力・Native受理・Firmware fallback各ケースの実測照合。

## 6. 根拠ファイルと固定blob

- src/mu2000.cpp: blob SHA bfaa708c5ecd21b531e6987304d04bba4257cdc3
- src/xg/native_driver.h: blob SHA 89fa88d31ab26408393c4a633d2a406792982d90
- src/mu2000.h: blob SHA ba9011ac86137bcd6c43b9490c9ca6a872784812
- Source commit: 4032712f56184d795e8d739036dd6b4915d524ab

ROM/RAM dump本体は公開文書へ複製しない。今回の結論は固定commitのC++ソース経路についてのものであり、ROM側表示処理の既存調査結果とは別レイヤーとして扱う。
