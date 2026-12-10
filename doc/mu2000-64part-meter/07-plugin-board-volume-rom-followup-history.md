# 07-plugin-board-volume-rom-followup.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [07-plugin-board-volume-rom-followup.md](./07-plugin-board-volume-rom-followup.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# プラグインボード音量経路 — ROMダンプ再開メモ

更新日: 2026-12-07  
対象テーマ: 実機PLGのイベント値から本体LCDパート表示値への経路  
基準資料: [05-plugin-board-volume-path.md](05-plugin-board-volume-path.md)  
調査ブランチ: `docs/ai-readable-meter-docs`

## 今回確認した入力データの所在

ユーザー指定のprivate-data URLは、ブランチ `data/split-rom-dump-0x4000` を明示した場合に取得できる。今回の取得先は次のとおり。

- Repository: `pikachu364/S-MU2000-private-data`
- Branch: `data/split-rom-dump-0x4000`
- Directory: `ram-dumps/`
- 固定長チャンク: `ram-dumps/chunks-0x4000/`

したがって、過去のACTIVE-TASKにある「現行mainでは指定パスが404」という記録と矛盾しない。今回の指定URLはmainではなく、専用ブランチ上の別ディレクトリ構成を参照している。以後、mainと `data/split-rom-dump-0x4000` を混同しない。

## データの性質・取り扱い

private-data側READMEで確認した事項:

- `ram-dumps/0x00000000-0x160000.txt` は24,087,035 bytesの全体逆アセンブル一覧。
- `chunks-0x4000/` は全体一覧を0x4000-byte（16KiB）単位の半開区間に分割した派生ファイル群。チャンクは関数境界ではない。
- `boot-check.bin`、`play1-check.bin`、`play2-check.bin`、`play3-check.bin` は各262,144 bytesのbinary snapshot。ただしREADME上、採取条件は記録されていない。
- 原本ダンプは変更しない。解析メモにはパス・アドレス範囲・blob SHA等を記録し、ダンプ本文を複製しない。
- private-data READMEは、ダンプ内容をpublic source/documentation repositoryへコピーしないよう指定している。本資料にはダンプの命令列本文を転載せず、必要な根拠識別子と解析結果のみ記録する。

## 今回の対象範囲を再確認

以下は既存の05資料と今回取得できたdumpを照合するための入口。今回、新たに製品上の意味を確定したものではない。

| 対象 | 参照ファイル | blob SHA | 既存資料上の位置づけ |
|---|---|---|---|
| 画面処理・表示配列の処理 | `ram-dumps/0x0D1280-0x200.txt` | `b9410a468e53e457b9638d5f70c62834f4016ebf` | 0x000D136A等の表示値処理を確認する入口 |
| 32枠処理・平滑化 | `ram-dumps/0x0D16F0-0x300.txt` | `7fbb099e84773a0dfe7356a46b4d8fcf9c271d59` | 0x000D16A0周辺。PartAssign判定・表示配列更新の既存解析根拠 |
| slot +12 writerのイベント値処理 | `ram-dumps/chunks-0x4000/0x0C0000-0x0C3FFF.txt` | `3eb51e508fc67e8b5fcfc74e72cc184704086f38` | 既存05資料§3.4～§3.7で扱う0x000C0B96等の照合元 |
| note/event handler | `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt` | `436c6e5362f8f020417e1376afea522169ad33d3` | 既存05資料§3.8～§3.9のdescriptor条件の照合元 |
| voice record参照helper | `ram-dumps/0x129000-0x400.txt` | `aebc5bd4e9de82afca2c0f217f6e933f19f04c8f` | 0x001294E8から呼ばれるvoice依存変換の周辺処理 |

## 現時点で維持する結論

1. 実機PLGのSCI4/SysExパラメーター問い合わせと、PLG演奏イベントから本体LCD表示配列へ入る処理は別の経路として扱う。
2. PLGスロットのPartAssignと本体表示配列 `0x0043E240` の接続は、既存05資料§3.4で命令列に基づき確認済み。
3. slot record `0x0042104E + slot*16 + 12` のwriter `0x000C0B96` は、PartAssign一致・slot status有効時に入力byteを2倍して保存する。周期処理で減衰し、3 slotの最大値が後段へ渡る構造は確認済み。
4. writer入力R6がnote velocityであることは強い推定だが、上位callerの引数契約が未確定のため断定しない。
5. この値をPLGのMELI戻り音声サンプルの実測ピークと呼ぶ根拠はない。現段階では「PLG割り当てパートのイベント強度候補を時間減衰・voice依存scaleして表示する経路」と表現する。
6. 仮想マルチパートボードの `vb16_mix()` → `vb_chan::peak` → `board_parts()` の音声ピーク取得は、上記Firmware経路と独立したS-MU2000実装である。

## 次の調査

1. `0x00132A14` の上位caller／登録元を特定し、R5/R6を設定する命令列を追う。R6=velocity仮説の確定・棄却を目的とする。
2. descriptor byte `+0x132` の全writerを追い、slot writerへ到達する有効条件を確定する。
3. descriptor `+0xEC` の生成元を追い、PartAssign値との変換有無を確認する。
4. 必要な場合のみ隣接チャンクを追加取得する。チャンクは半開区間であり、関数境界ではないため、関数終端が境界を越えるか確認してから追加する。
5. 実機RAMTRACEが得られる場合、slot status、PartAssign、slot +12、`0x0043E240`、`0x0043E282` を同時観測する。採取条件がないsnapshotから実行時の因果関係を推定しない。

## 変更範囲

- ROM／RAM dump原本は変更していない。
- Firmware／Native Engineのソースコードは変更していない。
- `0x0042158F` の0始まり／1始まりを判定する既存最優先タスクは変更していない。


## 追加照合ログ（2026-12-07・継続）

対象chunk `ram-dumps/chunks-0x4000/0x130000-0x133FFF.txt`（blob SHA `436c6e5362f8f020417e1376afea522169ad33d3`）を再走査し、既存05資料§3.8～§3.10の記述と照合した。

- `0x00132A14` はnote/event handlerの入口として扱うのが妥当。先頭でR4をdescriptor pointerとして使い、R0をdescriptor +36へ保存し、global `0x004226BD` をclearした後、`0x00132A34` へ進む。
- `0x00132A34` 以降ではdescriptor +0x2E、+7、+5による分岐があり、R5/R6を使うnote/event処理は無条件には実行されない。既存05資料に記録した条件分岐と今回取得した命令列は整合した。
- 今回のchunk内を確認した範囲では、`0x00132A14` を直接指す上位callerや、R5/R6の初期設定元は確定できなかった。関数入口の存在だけからcallerやレジスタ契約を補完しない。
- したがってR5=note number、R6=velocityという説明は引き続き強い推定に留める。descriptor +0x132の全writer、およびdescriptor +0xECの初期化元も未解決のまま維持する。
- 追加で必要な調査は、間接dispatchの登録元／関数pointer tableと、descriptor +0x132／+0xECへのstore箇所の横断追跡。今回の範囲だけでは、これらの全writerを網羅したとは言えない。

この追記は解析上の再確認ログであり、新たな製品上の意味付けや音声ピーク測定の証拠を追加するものではない。private dump本文は転載していない。


## 継続調査・3回分の照合結果（2026-12-07）

### A. 0x00132A2Aへ入る実callerを確認

private-data chunk `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`（blob SHA `12a0f92143a025d22c5ceae5f0bbbebe332a106e`）の `0x0012F8B6`～`0x0012F8D2` を確認した。

- `0x0012F8D0` は `0x00132A2A` へtail-jumpする。
- 直前にR5へ定数84を設定し、R6へ元入力から取り出したbyte値を設定している。R4には保存していた元引数を戻している。
- `0x00132A2A` は `0x00132B68` へ分岐し、そこでR5をイベント番号として64／66／84／120／123／124／125と比較して個別handlerへ振り分ける。
- よって、このcallerはCC 84系イベント経路の具体例であり、`0x00132A14`／`0x00132A34` のnote/event入口と同一経路として扱わない。R5/R6の値は入口アドレスごとに区別して追跡する必要がある。

### B. 0x00132A34からslot writerへ進む条件を再確認

同じ `0x130000-0x133FFF` chunk（blob SHA `436c6e5362f8f020417e1376afea522169ad33d3`）の `0x00132B00`～`0x00132B5A` を再確認した。

- descriptor +7の状態で前処理handlerを選択し、descriptor +5の値でも `0x001339E4`／`0x00132C04` の呼び分けがある。
- その後、descriptor +0xECを読み出してR4へ、保存していたR13をR6へ、R12をR5へ設定し、`0x000C4316` を呼ぶ。
- descriptor +0x132が0なら `0x00132B5E` 側で終了する。非zeroの場合はdescriptor +0xECを再度R4へ、R13をR5へ設定し、`0x000C0B96` へtail-jumpする。
- この分岐はdescriptor +0x132がslot writer到達を制御することを直接裏付ける。一方、このbyteを誰がどの条件で設定するかは未解決。

### C. slot writer本体と呼出条件の照合

private-data chunk `ram-dumps/chunks-0x4000/0x0C0000-0x0C3FFF.txt`（blob SHA `3eb51e508fc67e8b5fcfc74e72cc184704086f38`）。範囲 `0x000C0B96`～`0x000C0BD6` を再確認した。

- R5をunsigned byteとしてR12へ取り込み、左シフト1回で2倍値にする。
- 3 slotをstride 16 byteで走査し、slot status、PartAssignとの一致、および有効状態を確認したslotの `+12` wordへ2倍値を書き込む。
- したがってwriterへ渡るR5は保存値の直接入力である。ただし、note handler上位からR5/R6へ渡す意味は別途callerで確定する必要がある。

### 今回の判断・未解決点

- **確認済み:** `0x0012F8D0` はCC 84イベント値をR5へ設定して `0x00132A2A`（CC dispatch側）へ入る具体caller。
- **確認済み:** note/event側のslot writer到達にはdescriptor +0x132のnonzero判定がある。descriptor +0xECがPartAssign比較用のR4へ渡される。
- **確認済み:** `0x000C0B96` はR5のbyte値を2倍にして、条件に合うslot record +12へ書く。
- **未確定:** `0x00132A14`／`0x00132A34` を呼ぶnote-event側上位caller、R5/R6の厳密な引数契約、descriptor +0x132の全writer、descriptor +0xECの生成・初期化元。
- **留保:** CC 84 callerでR6が入力byteである事実は確認したが、これを根拠にnote側R6をvelocityと同定しない。PLG音声サンプルの実測ピークとする根拠もない。

