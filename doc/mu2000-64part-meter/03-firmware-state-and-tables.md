# Firmware状態管理・テーブル解析

この文書は、周辺Firmwareの状態管理・共通処理・テーブル・callback等について、詳細調査記録から現在参照しやすい構造を整理したテーマ別要約である。逆アセンブル命令列、取得dump、blob SHA、各調査時点の訂正履歴は [03-firmware-state-and-tables-history.md](03-firmware-state-and-tables-history.md) に保持する。

## 位置づけと読み方

- 本資料の対象は、統合調査記録の§20.43～§20.46、§20.51～§20.62に記録された周辺Firmware解析。
- ここでいう「確認済み」は、履歴資料に収録された命令列・RAM snapshot・table dataの照合で確認された処理構造を指す。各節の調査時点以降に結論が更新されている可能性がある。
- 過去の節にある「未解決」「未確定」「次の調査」は当時の記録であり、現在の未解決事項や作業指示として転記しない。
- 現在有効な全体結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](ACTIVE-TASK.md) を優先する。
- 本資料で扱う処理の多くは周辺Firmwareの汎用的な状態管理・データ処理である。64という定数、64件の走査、表示更新付近からの参照だけでは、64パートメーター専用処理と判断しない。

## 1. 確認された処理構造

### 1.1 共通helper・イベント登録・境界検査

詳細記録§20.43では、テンプレートを使ったデータ組み立て、共通helperを介した後続処理、共通API wrapperを確認している。

- 0x000BD1AA と 0x000BD28A は異なるテンプレートとフィールド構成を使い、0x000BD47A および 0x000B9E82を利用する。
- 0x000CEE3E は入力R4をunsigned値として64と比較し、64以上なら共通処理へ進まず、0～63では引数を組み立てて 0x00124EA8 へ移る。
- 0x000CF044 は 0x00143B82 の戻り値0／1／2を1／2／3へ変換し、それ以外を1へ正規化する。
- 0x4Cxxxxxx形式の引数prefixを使うwrapper群があるが、prefixのAPI種別・データ項目名は確定していない。

**適用上の注意:** 64境界検査が存在することと、その入力がパート番号であること、または64パートメーター専用であることは別の命題である。0x000CF044 とPLAY表示mode値 0x0042158D の数値範囲が一致するだけでは、同RAM値を読んでいるとはいえない。

### 1.2 レコードqueueとbyte列ring buffer

詳細記録§20.44では、別々の循環領域を持つ2種類のbufferを確認している。

- 20 byteレコードqueueの基点は 0x411028、1024 entry、index maskは 0x03FF。
- 0x416028 は読み出し側index、0x41602C は書き込み側index。
- 登録側 0x000B9E82 と読み出し側 0x000BA014／0x000BA0DE がレコードの登録・状態遷移を行う。
- 別のbyte列ring bufferは 0x416036 を本体とし、0x416032／0x416034を読み書きindexとして使う。こちらのmaskは 0x3FFF。
- 0x000BA280 はbyte列の空き容量を検査してコピーし、0x000BA22A はbyte列を終端値 0xF7 まで読み出して共通処理へ渡す。
- 0x0004249E はRAM 0x43DAC9 とI/O領域 0x83D8 のbitを設定する。

**適用上の注意:** 20 byteレコードqueueとbyte列ring bufferのindex・役割を混同しない。レコード状態3／4／5、callback、終端付きbyte列の製品上の意味や、このbuffer群とメーターとの直接関係は、別途根拠が必要。

### 1.3 timer・task dispatch

詳細記録§20.45では、timer制御とtask切替に関する処理を区別している。

- 0x000C2400 はtimer状態を初期化し、初期値500を設定する。
- 0x000C2422 は動作中の残り値を減算し、満了時に 0x000BA198 へ制御を移す。
- 0x000C2444 は入力R4を10で割った商を初期値へ保存する。0x001452F0 はunsigned 32-bit除算を行う。
- 0x000C2456 はtimer開始、0x000C2466 はtimer停止に関係する。
- ROM上の 0x00041D24 はtask dispatch／context切替処理。RAM上の 0x0041D24C は別の状態byteであり、同一アドレスとして扱わない。

**適用上の注意:** timer値の実時間単位、入力R4の生成元、0x0041D24Cのwriter、task dispatchと64パートメーターの直接関係は、記録された範囲では確定していない。

### 1.4 RAM表示データcopyと状態bit

詳細記録§20.46では、0x000C91F8 の引数分岐とcopy処理を確認している。

- R4=1の経路では 0x000C342C を2回呼び、34 byteのcopy後に17 byteをcopyする。後段copyは先行copyの後半17 byteを上書きする。
- R5=0／4／23によりcopy元テーブル位置が変わる。
- R4が1以外の経路では、選択状態bitの更新処理へ進む。
- 0x0043DE40／0x0043DE44 はbit単位の候補状態管理に使われる。

**適用上の注意:** copy先・状態byteの製品上の意味、0x0043DC99がLCD表示bufferであるか、これらが64パートメーター専用かは確定していない。

### 1.5 0x0043E8AE のbit fieldと共通転送

詳細記録§20.51では、0x0043E8AE のbit fieldを更新する関数群と、共通転送処理を確認している。

- bit 0～2、bit 3～4、bit 5～7をそれぞれ操作する関数群がある。
- 0x00116020 は 0x0043E8AE のbyte値を 0x00D80000 へ書き込む。
- 0x000D3EFA／0x000D3F0A から 0x00115F62 へ進む経路がある。
- 0x00D80000 のハードウェア上の名称・機能や、書き込みの副作用は確定していない。0x00124D00付近のoffset 0x00D8をこのI/O addressと混同しない。

### 1.6 RAM table・work record・callback

詳細記録§20.52～§20.58では、ROM tableとRAM上の管理recordを分けて追跡している。

- 0x001F4BB8 のtable entryから 0x001F41A8 が参照される。参照先は命令列と即断せず、32-bit値を含むrecordとして読む必要がある。
- 0x00410F61 はROMではなくwork RAM上のaddress。RAM snapshotから256件、stride 34 byteのrecord領域を確認している。
- 0x001F41C0 の選択record群には +0x04 callbackと +0x08 callbackがあり、呼び出し経路を区別する。
- 12件の +0x04 callbackは work +0xDD や work +0xC0 を更新する。+0x08 は別経路で work +0xC4 に設定され、後段で呼ばれる。
- work +0xC0 は後続処理が参照するpointerとして使われる。
- 0x00121D74 はwork fieldやobject fieldを使って境界値を更新し、複数のwrapper／callback経路へ接続する。

**適用上の注意:** table entry・record field・callbackの命令上の役割と、製品上の機能名・UIイベント・パート対応は分ける。addressやoffsetの一致だけで同じstructや同じ用途と決めない。

### 1.7 64件recordの走査と管理table

詳細記録§20.59～§20.60では、管理状態・table検索・64件record処理・24-bit値の条件判定を確認している。

- 0x0012CF26 は 0x00428D64 を基点とするstride 0x134 の64件recordを走査する。
- 関連処理には 0x001F4BB8／0x001E524C のtable参照、登録済み項目検索、変換table参照がある。
- 0x00134B88／0x00134CAC は24-bit値を使う条件判定を行い、その結果をrecord +0x132へ保存する。0x000BE180 は判定結果を0／1へ正規化する。
- 0x000C2850 と関連helperは管理table・subtableを走査し、条件判定や状態更新を行う。

**適用上の注意:** 64件recordの存在・走査は命令列上の事実だが、record群の全体的な製品上の意味や、各条件判定が64パートのレベルメーター表示へ直接関係するかは、別の接続根拠が必要。メーターsourceの現行結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.5 と [01-display-and-meter-core.md](01-display-and-meter-core.md) を参照する。

### 1.8 bit判定・変換・memory copy

詳細記録§20.61～§20.62では、管理tableの条件判定と汎用データ処理を確認している。

- 0x000C2D7E はsubtable内の2-byte組み合わせを検索し、bit位置を使った判定へ進む。
- 0x001456E4 は指定bit数に応じたshift処理を行う。0x000C2D7E側ではbyte offsetとbit番号を分離し、bit列をMSB-firstで判定する。
- 0x00145AEC は重なりを考慮したbyte列copy、0x00145B2E は同系統のcopy、0x00145B72 は指定byteによる領域fillを行う。
- 0x00135560以降の処理は、入力値や状態に応じて参照先を選び、固定長データを整形する。

**適用上の注意:** bit列・table値・固定長データの製品上の属性名や、64パートメーターとの直接関係は確定していない。

## 2. 解決済み・訂正済みとして扱う区別

履歴資料には、調査途中の仮説や後続調査で訂正された説明が残る。現在このテーマを読む際は、少なくとも次の区別を維持する。

1. 0x000CEE3E の64境界検査は確認済みだが、64パートメーター専用性は確認されていない。
2. 20 byteレコードqueueと 0x416036 byte列ring bufferは別領域であり、index maskも異なる。
3. 0x000BA0DE はレコード状態遷移側、0x000BA22A は 0xF7 終端のbyte列読み出し側。
4. ROM code 0x00041D24 とRAM state byte 0x0041D24C は別物。
5. 0x00410F61 はwork RAM addressであり、ROM逆アセンブルdumpが空でもtableが空とはいえない。
6. 0x001F41A8 の参照先は、命令列と断定せず32-bit値を含むrecordとして読む。
7. callback +0x04 と +0x08、B8 objectとBC descriptorなど、別階層のdispatch経路を混同しない。
8. 64件recordの走査や定数64の一致だけで、meter専用処理と結論しない。

詳細な訂正経緯と根拠は [03-firmware-state-and-tables-history.md](03-firmware-state-and-tables-history.md) を参照する。

## 3. 現在の未解決事項・未確認事項

以下は、このテーマの履歴資料から現行要約へ持ち越す必要がある「製品上の意味・接続関係が確定していない論点」の分類である。各項目の調査時点・取得範囲は履歴資料を参照する。ここに列挙したものを、すべて現在のACTIVE-TASKとみなさない。

1. **共通API・イベントの意味:** 0x4Cxxxxxx prefix、template 0x001BB8F6／0x001BB90B、0x00124D50／0x00124EA8のAPI種別と、登録データの製品上の意味。
2. **queue／ring bufferのデータ意味:** レコード状態3／4／5、callbackの具体的機能、byte列形式、0x43DAC9／0x83D8通知の意味。
3. **timer／taskの実行条件:** timer入力の生成元・単位、0x0041D24Cのwriter、task dispatchと対象UI／meter処理との接続。
4. **状態bitとI/Oの意味:** 0x0043E8AEのbit fieldの製品上の名称、0x00D80000のhardware機能、0x0043DE40／0x0043DE44等の状態の意味。
5. **table／record／callbackの製品上の対応:** 256件RAM table、0x001F41C0のcallback record、work fieldの意味、最上位callerや実UIイベントとの対応。
6. **管理recordとmeterの接続:** 0x00428D64基点の64件recordを扱う周辺処理と、CURRENT-FINDINGSに整理されたmeter source／表示経路との直接的な接続のうち、根拠がまだ示されていない部分。

現在の全体的な未解決事項は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) 末尾を参照し、次に実施する調査は [ACTIVE-TASK.md](ACTIVE-TASK.md) を参照する。

## 4. 詳細調査履歴

- [03-firmware-state-and-tables-history.md](03-firmware-state-and-tables-history.md): §20.43～§20.46、§20.51～§20.62の原文、逆アセンブル根拠、table／snapshot照合、訂正履歴。
- [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md): address・function・data structureの所在。
- [SECTION-MAP.md](SECTION-MAP.md): 原本節とテーマ別資料の対応。
- [統合調査記録](../mu2000-64part-meter-investigation.md): 原文と調査全体の経緯。
