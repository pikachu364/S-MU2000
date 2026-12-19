# 調査結果・未解決事項

最終確認日: 2026-12-19

## 確認済みの事実

1. 対象ブランチのルートLICENSEはBSD 3-Clause Licenseと表示されている。
2. ValleyBell/MidiConvertersのLICENSEはGNU GPL Version 2, June 1991であり、確認した本文に「or later」の選択文言は見当たらない。
3. rcm2smfのGitHubメタデータ、`package.json`、LICENSEファイルはいずれもMITを示している。
4. S-MU2000の`src/rcp.cpp`および`src/rcp.h`には、ValleyBellの仕様資料または参照コンバーターの処理に基づくことを明示するコメントが複数ある。
5. S-MU2000のF5処理とテンポ整数式には、ValleyBell側の対応する処理・式が確認できる。
6. rcm2smfのRCP parser（`rcm_converter.js` 410行以降）にも、RCP2仕様上共通するヘッダーオフセットやレコード構造が実装されている。

## 重要な区別

「ValleyBellを参考にした」「処理結果を一致させた」という事実は確認できる。一方、これだけでは、具体的なソースコードのコピー・翻訳・構造的移植があったか、著作権法上の派生物に該当するかは確定しない。

また、開発時にGPLコードを取り込まない意図があったことは開発経緯として重要だが、実際のコードの出自・類似性を置き換える証明にはならない。

## 暫定評価

- 仕様書`RCPFormat.txt`に記載されたレイアウト・コマンド定義を使ったことだけで、直ちにGPLコードのライセンス条件が適用されるとはいえない。
- `rcp.cpp`/`rcp.h`の複数コメントは、単なる形式資料の参照より踏み込んで、ValleyBellコンバーターの具体的な処理・結果を参照したことを示している。
- 現段階で「GPL由来コードが混入した」と断定する証拠はまだない。同時に「BSD-3-Clauseのままで問題ない」と確定する根拠も不足している。
- rcm2smfはMITライセンスの比較対象として有用。ただし、現在の実装をrcm2smfに置き換えるだけで、既存実装の出自問題が遡って解消するわけではない。

## 未解決事項

1. ValleyBellの具体的な関数構造・制御フロー・例外処理とS-MU2000実装の類似度。
2. S-MU2000の各処理が、RCP仕様から独立に導ける範囲か、ValleyBell固有の実装判断に依存する範囲か。
3. rcm2smfのイベント意味論・ループ処理・SysEx処理とS-MU2000の差異。
4. rcm2smfのコードの出典・履歴・第三者コードの有無。
5. 必要に応じたValleyBell権利者への許諾確認、独立再実装、またはライセンス構成の見直し。

## 次の判断

コード比較を機能単位で続ける。比較結果が揃うまでは、BSDライセンスの変更、RCP実装の全面削除、rcm2smfへの全面移行のいずれも決めない。

これは技術的な予備調査であり、法的な最終判断ではない。公開・配布前に結論が必要な場合は、ソース比較資料を揃えてオープンソースライセンスに詳しい専門家へ確認する。


## 2026-12-19 追加比較

### 追加で確認した事実

- F5のbit解釈は`RCPFormat.txt`に記載された定義と一致し、ValleyBellの`RcpKeySig2Mid`も同じbitを解釈する。S-MU2000はp0をdelayとして加算しない挙動も参照コンバーターに合わせている。
- E7の整数式はValleyBellの`Tempo2Mid`と同じ式である。両者の関数構造は異なる。
- F6/F7は、S-MU2000がvector、ValleyBellがバッファ読込helper、rcm2smfがJavaScript配列を使う。継続データをまとめる機能は共通するが、確認したコード構造は異なる。
- FC/FDでは、S-MU2000がvector index・visited set・上限チェック、ValleyBellがbyte offset・measurePos・parentPos、rcm2smfがevent index・lastIndexを使う。S-MU2000のコメントはValleyBellのFC/FD動作を参照したことを明記している。
- F8/F9では、S-MU2000が有限回数だけを受け付けるstack方式、ValleyBellが無限ループも扱う配列方式、rcm2smfが設定可能なループ回数を使うstack方式である。
- Note gateでは、S-MU2000が絶対tickのvectorを使い、ValleyBellは残りdurationを管理するrunning-note配列とdelay handlerを使う。ValleyBellの共通helperはNote Off velocity値0x80をNote On velocity 0として出力する。
- rcm2smfのRCP parserはMITライセンス表記を確認した。確認したparser範囲ではValleyBellへの明示的出典コメントを見つけていないが、これは独立実装の証明ではない。

### 更新した暫定評価

確認した範囲では、S-MU2000がValleyBellのコード全体を逐語的にコピーしたという証拠は得られていない。主要処理の実装構造には差異がある。

一方、S-MU2000はValleyBellの具体的な動作・処理判断を参照したことをコメントで明記しており、単なる仕様書だけを見て独立に実装した、と説明するのは正確ではない。特にFC/FDの特殊な戻り動作など、仕様書だけでは自明でない挙動について、参照の範囲・経緯を確認する必要がある。

この比較だけでGPLの派生物該当性を判断することはできない。BSD維持の可否も未確定のままとする。


### rcm2smfに関する追加確認

rcm2smfの主要JavaScript 6ファイルを検索した範囲では、ValleyBell/MidiConverters/rcp2midまたはGPL-2を明示する出典表記は見つからなかった。これはMITライセンスの確認を補強するものではなく、出典表示の有無についての限定的な観察にすぎない。rcm2smfを「ValleyBellと無関係な独立実装」と確定するには、履歴・作者の説明・コード比較が必要。


### rcm2smfの開発履歴に関する追加事実

GitHubのファイル履歴では、rcm2smfの`rcm_converter.js`は2019-04-02の初期commit時点ですでにRCP parser、FC Same Measure、F8/F9 loop処理を含んでいる。現在の主要ソースと初期版の両方で、ValleyBell/MidiConverters/rcp2midへの明示的な参照表記は確認できなかった。

この履歴は、rcm2smfが長期にわたり独立したコードベースとして開発されてきた可能性を検討する材料になる。ただし、明示的な出典表記がないことや履歴が長いことだけで、法的な独立性を確定することはできない。


## 2026-12-19 重要な追加事実 — ValleyBellはrcm2smfを参考にしたと明記

現行ValleyBell rcp2mid.c の冒頭に、rcm2smfを「より特殊なコマンド」の優れた参考として謝意を示すコメントがある。これは作者自身による明示的な参照表記である。

公開Git履歴で確認できた初期commitは、rcm2smfが2019-04-02、ValleyBellのRCP converterが2019-05-28であり、rcm2smfが先行している。ValleyBellの初期版にはこの謝意コメントがまだ存在しないため、現行コメントが追加された時期は別途調べる必要がある。

### 評価の修正

従来の「rcm2smfはValleyBellと独立した代替実装」という単純な位置づけを撤回する。現行ValleyBellソースは、少なくとも特殊コマンドについてrcm2smfを参考にしたと明記している。

ただし、これだけでValleyBellがrcm2smfのソースコードをコピー・翻訳したこと、どの特殊コマンドがどの程度参照されたか、rcm2smfの全コードが独立に書かれたこと、MITライセンス表示に第三者コード上の問題がないことは確定しない。

rcm2smfのMIT表記は確認済みの事実として保持するが、ライセンス上の出自が完全に検証済みとは扱わない。S-MU2000については、ValleyBellを参照した既存箇所の調査を続ける。rcm2smfへ切り替えれば既存の参照経緯が自動的に解消する、とは判断しない。


### ValleyBell側の出典説明の追加時期を特定

commit diffから、ValleyBell側がrcm2smfを参考にした旨を記載した時期を特定した。

- 2020-09-21のcommit 6886ec17で、RCPFormat.txtにMDPlayerとrcm2smfのソースコードを参考にした旨、特にコマンド一覧を参考にした旨が追加された。
- 2020-09-24のcommit 87187f61で、rcp2mid.c冒頭にrcm2smfを特殊コマンドの参考として謝意を示すコメントが追加された。

これは作者による具体的な出典説明として扱う。以前の「コメント追加commitは未特定」という記述は解決済み。ただし、どのコード・コマンドがどの程度参照されたか、実際のコピーや翻訳があったかは未確認であり、法的評価は未確定のままとする。


## 2026-12-19 追加調査 — SysExとメーカー固有コマンド

### 確認済みの事実

- RCPFormat.txtはUser SysEx 90..97、Channel Exclusive 98、80..84のテンプレート置換、F7 continuation、Yamaha C0..D3、Roland DC..DFのコマンド意味論を明記している。
- ValleyBellはProcessRcpSysEx helperでUser SysExと98の置換を処理し、98のF7 continuationを専用のmulti-command helperで収集する。
- rcm2smfはconvertSysEx helperをUser SysEx/Track Exclusiveから利用し、イベント抽出時にF7 continuationを連結する。
- S-MU2000は98と90..97を別々の処理ブロックで実装している。98はF7 continuationを収集し、90..97はヘッダーのUser SysExテンプレートを使用する。
- 3実装は80..84の意味論を共有する。checksum式の表記は異なるが、7-bit checksumとしての出力値は算術的に等価。
- 未知の高bitテンプレート値はValleyBell/S-MU2000の98ではskip、rcm2smfでは無効値として拒否、S-MU2000の90..97ではエラー。挙動差がある。
- S-MU2000の今回確認範囲ではDD/DE/DFのGS parameter生成を確認。ValleyBell/rcm2smfのようなC0..CF、D0..D3、DC等の対応は該当範囲では確認できず、実装範囲の棚卸しが必要。

### 暫定評価

今回確認したテンプレート仕様やメーカー固有コマンドの多くはRCPFormat.txtに明記されているため、動作一致や定数一致だけではGPLコード由来の証拠にならない。helperの構造も3実装で異なる。今回の範囲ではS-MU2000がValleyBellの具体的な関数本体を逐語的・構造的に移植したと断定できる一致は見つかっていない。

一方、S-MU2000のソースコメントにはreference converterを参照した旨が記載されている。参考にした事実を隠さず、仕様由来の部分と具体的実装を参照した部分を分けて追跡する必要がある。これは法的な安全性の確定ではない。

### 未解決

1. 90..97と98の未知テンプレート値・不正値処理の仕様上の正解。
2. C0..CF、D0..D3、DC..DFのS-MU2000実装範囲とRCP2/RCP3差。
3. S-MU2000のSysEx処理が参照した具体的なValleyBell/rcm2smfコード範囲の履歴。
4. ValleyBellがrcm2smfから参考にした特殊コマンドの具体的範囲。
5. SysEx出力の実データ一致テストと、境界値・checksumテスト。

## 2026-12-19 追加調査 — 実装範囲の確認

### 確認済み
1. `src/rcp.cpp`ではDD/DE/DFをGS SysEx状態・生成処理として実装している。
2. 同ファイルのD0/D2/D3は、RCPFormat.txtに記載されたYamahaメーカー固有コマンドの意味論ではなく、Pitch Bend/Control Change/Program Changeとしてデコードされる。
3. C0..CF、D1、DCは今回確認したRCP2 timeline expanderでは実装を確認できなかった。
4. `src/rcp3.cpp/.h`はRCP3の構造解析を行うが、コマンド意味論の展開処理は含まれていない。RCP3の6-byteイベント型はRCP2の4-byteイベント型と別である。
5. RCPFormat.txtはRCP3のヘッダー・イベント構造・Yamaha/Rolandコマンド定義を記載しており、ValleyBell rcp2mid.cもRCP2/RCP3の分岐を持つ。

### 重要な訂正・区別
D0/D2/D3を「対応済み」と単純に数えると誤解を招く。仕様上のYamaha状態コマンドとしての意味論と、現在のS-MU2000で汎用MIDIチャンネルメッセージとして処理していることは別である。

また、RCP3ヘッダーにUser SysEx領域を読み込むコードがあることは、RCP3イベント内のSysExやメーカー固有コマンドの変換実装を意味しない。

### 未解決
- RCP3のコマンド意味論・イベント値幅の完全な対応表。
- RCP3のF7 continuationとSysEx展開。
- C0..CF、D1、DCのRCP2/RCP3両方での未実装確認。
- RCP3 parserから再生/変換までの呼び出し経路。
- 現状のコマンド対応範囲が実サンプルに与える影響。


## 2026-12-19 追加調査 — RCP3意味論・境界検査

### 確認済み事実
- RCP3イベントは6-byteで、code / p2 / little-endian u16 p0 / little-endian u16 p1として保持される。
- ValleyBellはRCP2/RCP3でレコード長を読み分けた後、共通のコマンド処理switchを使用する。RCP3専用の別switchではない。
- RCP3 FCはp0のmeasure IDとp1のcommand IDを用い、offsetは `0x2e + (p1 - 0x30) * 6`。RCP2のbyte offset形式とは異なる。
- S-MU2000 RCP3 parserにはこのFC解決やその他のコマンド意味論展開がない。
- S-MU2000の`parse_sequence`はFE以降の余剰payload byteを検証せず、`parse_tracks`も最終track後のファイル余剰byteを検証しない。
- RCPFormat.txtのRCP3 track count記述は0x12または0x24。一方S-MU2000は0を18に補正し、36以下を許容する。

### 注意・未解決
- FE後の余剰byteが実ファイルでpaddingとして許容されるか、異常データとして拒否すべきかは未確認。現時点では「無視される」というコード挙動のみを事実として記録。
- 最終track後の余剰byteも仕様上の扱いを確認する必要がある。
- RCP3のtrack count 18/36以外に実在するファイルがあるか、旧版/派生ツールで異なるかは未確認。
- RCP3 parserから再生・MIDI出力へつなぐ統合経路は未確認。

### 以前の資料の修正
ValleyBell `rcp2mid.c`のRCP3処理は、独立した「RCP3 command switch」ではなく、共通イベントループ内の6-byte読み込み分岐とコマンドswitchの組み合わせである。SOURCES.mdに記載した約1470–1665行はPreparseRcpTrack側の処理であり、RCP3専用コマンドswitchという意味ではない。行範囲の説明を今回修正する。

## 2026-12-19 — RCP3 F7継続データ幅の確定

### 確認済み
1. RCP3/G36のF7 continuationは、1レコードあたり5 byteのparameter dataを運ぶ。RCP2の2 byteとは異なる。
2. RCP3/G36のF6 commentも全5 parameter byteを文字データとして扱う。
3. ValleyBell実装はRCP2/RCP3でF7レコード走査間隔（4/6 byte）と収集幅（2/5 byte）を分岐する。
4. S-MU2000のRCP3 raw event構造は5 byteのparameter領域を保持できる。
5. ただし、S-MU2000の現在のRCP3 parserにはF7連結、98 SysEx展開、G36 F6 comment extractionは確認できない。

### 実装への影響
- RCP3 SysEx/F6を実装する際は、RCP2の2-byte継続処理と分離した5-byte collectorが必要。
- RCP3の各F7レコードはcode byteを除く5 byteすべてを連結対象にする。
- 98の初期イベントの引数処理と、F7継続レコードの5-byte処理を混同しない。
- User SysEx 90..97も98と同じtemplate preprocessing規則を使うため、RCP3イベント引数の取り出し方を含めて検証する。
- F6 G36も5-byte continuationを使うため、SysExだけを先行実装してコメント継続を見落とさないこと。

### 未解決
- 実RCP3/G36ファイルにおけるF6/F7/98連鎖の実例と期待出力。
- F7連鎖がtrack末尾・FE直前に達した場合の妥当性。
- 不正な途中切れF7連鎖のエラー方針。
- 既存のRCP2抽出helperを共通化するか、RCP3専用APIを設けるか。
- RCP3のイベント意味論をどの段階で再生/変換系へ接続するか。



## 2026-12-19 — G36 F8/F9ループ解析モデルの追加確認

### 資料上の事実
- private branch `analysis/recomposer95-disasm` にRC30GSのstatic-hit一覧、unpacked disassembly、G36 loop modelおよびunit testsが存在する。
- modelコメントはF9 handlerを `20B4:8076`（load offset `0x28BB6`）、F8 handlerを `20B4:804E`（load offset `0x28B8E`）としている。
- modelは14-byte loop slot、16-bit counter、最大5 frameを定義。
- F9はframe作成、F8はtop frame counterをincrementし、F8 P0との一致でframeをclose、それ以外でloop startへのstate restoreを要求するモデル。
- testsにはP0=0で16-bit wrap後にcloseするケース、nested frame、5段上限、active frameなしのF8が含まれる。

### 解釈上の注意
- model自身が「8086 emulatorでも実行トレースでもない」と明記。unit testはmodel内部の整合性確認であり、RC30GS.EXEの実動作を独立に実証するものではない。
- P0=0で65,536回相当のcounter wrapを待つ挙動はmodelの定義・テスト結果。実ファイルでの意味、無限loop扱いか、アプリ側の別制御があるかは未確定。
- 5段目を超えるF9をmodelがdepth-limitとして扱うことは確認できるが、実バイナリの6段目の挙動は未確定。
- handlerアドレスとslot layoutはmodelコメントから取得した段階。unpacked disassemblyの該当命令列、呼出元、state restore先を独立に追跡する作業が残る。

### RCP対応への影響
RCP3/G36 loop処理を実装する際、RCP2 loop処理をそのまま流用せず、F9 frame保存・F8 P0比較・16-bit counter・入れ子状態復元を別々の設計要件として扱う。ただしmodel由来の仮説は実バイナリとサンプルで再検証してから仕様化する。
