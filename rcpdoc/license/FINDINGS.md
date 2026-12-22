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


## 2026-12-19 — ライセンス互換性と現時点のリスク評価

### 確認済み事実
1. S-MU2000のルートLICENSEはBSD 3-Clause。対象RCPソースsrc/rcp.cppにもBSD-3-Clauseのファイル表示がある。
2. ValleyBell/MidiConvertersのルートLICENSEはGNU GPL Version 2, June 1991。確認したLICENSE本文には「or later」の明示がないため、調査ではGPL-2.0-onlyとして扱う。
3. rcm2smfはLICENSEとpackage.jsonの双方でMITを表示している。
4. FSFはModified BSD（3-clause BSD）をGPL互換と説明している。
5. S-MU2000のRCPソースはValleyBellのRCPFormat.txtをレイアウト参照元として明記し、一部コメントでreference converterとの動作一致を示す。
6. 既に比較したTempo、F5、FC/FD、F6/F7、loop、SysEx等では、機能・仕様上の共通点とデータ構造・処理構成の相違が確認されている。現時点で具体的なGPLコードの逐語コピーを立証できる箇所は特定していない。

### ライセンス上の意味
- BSD 3-ClauseとGPLv2の「互換性」は、BSDコードをGPLv2の作品に組み込める方向の互換性を意味する。GPLv2コードをBSD単独ライセンスの作品へ取り込んでも、全体をBSDだけで配布できるという意味ではない。
- GPLv2コードがS-MU2000の一体的な派生作品に含まれると判断される場合、GPLv2 §2(b)等により、配布する作品全体へのGPL条件適用が問題となる。既存のBSD 3-Clause表示だけで処理できるとは扱わない。
- 独立した別プログラムとしての集合・分離可能な部分・単なる仕様参照などは別途評価が必要。ソースファイルの分割だけで自動的に独立作品になるとは判断しない。

### 現時点の暫定評価
- 確認済み：ライセンス表記が異なること、ValleyBell仕様書・reference converterを参照したこと、rcm2smfがMIT表示であること。
- 未立証：S-MU2000がValleyBellのGPL実装コードをコピーまたは翻案したという具体的証拠。
- 注意：コメントの「match/reference」は参照の証拠であり、コードの複製の証拠とは別。逆に、コード構造が違うことだけで法的に独立と確定するわけでもない。
- 結論保留：S-MU2000のBSD 3-Clause表示を変更する必要があるか、ValleyBell由来コードが混入しているか、法的クリアランスが成立するか。

### 次の調査
- S-MU2000のRCP関連ファイルのcommit履歴を確認し、各処理の初出・作者・コメント追加時期を確定する。
- 「reference converter」コメントごとに対応するValleyBellコードの具体的な表現を再比較し、仕様由来の共通性と独自表現の一致を切り分ける。
- ValleyBellのGPL実装から実際にコードを移した可能性がある箇所が見つかった場合は、その範囲・由来・著作権者・許諾状況を特定する。作者の確認や専門家レビューなしにライセンス変更を行わない。


## 2026-12-19 — third_party確認から得られるRCPライセンス調査上の整理

### 確認済み
- feature/rcp2-g36-integrationのthird_partyには、CLAP（MIT）、earcut.hpp（ISC）、Dear ImGui（MIT）、PortAudio（PortAudio独自のMIT型許諾文）、VST3 pluginterfaces（MIT）が置かれている。
- ルートNOTICE.txtは各依存物の出典・ライセンス・利用範囲を列挙し、各third_partyディレクトリにもLICENSE.txtやREADMEが置かれている。
- PortAudioのS-MU2000.mdは、PortAudioをWindows DirectSound/ASIO adapter向けに一部取り込み、commitとローカル変更を記録している。
- Steinberg ASIO SDKはソースツリーに同梱されず、ASIO有効ビルド時に取得される条件付き依存。別途プロプライエタリ許諾がないASIO対応standalone binaryはGPLv3 buildになるとの説明がNOTICE/S-MU2000.mdにある。

### RCP調査との区別
- third_partyは、外部コードを実際に同梱・利用する依存物であり、ライセンス表示・著作権表示・出典情報を明確に残している。
- RCPFormat.txtの仕様情報を参照して独自にコードを書くことは、GPLのrcp2mid.cを同梱・コピーすることとは異なる。
- reference converterを見て期待動作を確認したことだけでは、GPLコードの複製とは断定できない。しかし、実際にコード表現をコピー・翻案していれば、コメントを消しても由来・ライセンス上の問題は消えない。
- third_partyの適切な表示は、RCPコードの由来が自動的にクリアであることを保証しない。逆に、RCPソースに参照コメントがあるだけでGPLコードの取り込みが確定するわけでもない。

### 判断
- RCP関連コメントは削除しない。参照した対象（仕様書か変換プログラムか）、参照目的（レイアウト・挙動確認等）を正確に書き分ける。
- 今後もValleyBellのGPL実装とS-MU2000のコードを具体的に比較し、仕様に由来する共通性、一般的なMIDI表現、短い算術式と、著作権上問題になり得る具体的なコード表現の一致を区別する。

## 2026-12-19 追加調査 — S-MU2000 RCPコードの初出履歴

### Git履歴で確認できた事実
- GitHubの `src/rcp.cpp` path historyで確認できた最初の導入commitは、2026-10-27の `8ac4292698338f29a6629f4d4c9a8e1480eaf56f`（message: "Add initial RCP2 parser and player integration"）。
- このcommitで `src/rcp.cpp` は新規ファイルとして追加されている（diffは `@@ -0,0 +1,1660 @@`）。commit metadata上のauthor/committerはpikachu364。
- 親commit `d474b279dd750dbf5ca4377dadbfa4400ea15205` には `src/rcp.cpp` が存在せず、GitHub Contents APIで404を確認した。
- 初回追加時点のコードに、ValleyBellのRCPFormat.txtをレイアウト参照元とするコメントがある。
- 初回追加時点で、F5、E7テンポ式、Note Off表現、FC/FD、E5、トラックチャンネルの扱い等についてreference converterの動作を参照・一致させる旨のコメントが既に存在する。
- したがって、これらの参照コメントは後から追加されただけではなく、公開Git履歴上のRCP実装初出時点から存在する。

### 重要な限界
- 初回commitのauthor metadataと「新規ファイルとして追加された」事実は、S-MU2000リポジトリ内での公開履歴上の初出を示す。外部での作業経緯、実際に参照した資料・ソースの範囲、コードの独立性を証明するものではない。
- reference converterへの参照コメントは、動作や処理判断を参考にした事実を示すが、GPLコードのコピー・翻案を直接証明するものではない。
- 逆に、Git履歴上で一括して新規追加されていること、現時点の比較で逐語コピーが特定できていないことだけでも、独立実装・法的クリアランスは確定しない。

### 暫定評価の更新
- 公開履歴上、RCP実装は2026-10-27に新規ファイルとして導入された。
- 初回追加時からreference converterの具体的な動作を参照した旨が複数箇所に明記されているため、「RCPFormat.txtだけを見て実装した」と説明するのは不正確。
- 現時点では、ValleyBellのGPL実装からの具体的な逐語コピーを立証するコード片は特定できていない。次は参照コメントごとに、対応するValleyBell処理との表現・制御構造・例外処理の一致度を個別に判定する。
- ライセンスの最終判断は保留。必要なら、疑義のある処理だけを仕様・独立したテストベクトルから再設計・再実装するか、権利者の別ライセンス許諾を得る選択肢を検討する。


## 2026-12-19 追加調査 — RCP2 0x99 External Command の参照元を訂正

### 確認したコード

- S-MU2000 `src/rcp.cpp` の0x99処理（調査時点の概ね918行付近）は、直後に続くF7レコードをまとめて読み飛ばし、0x99のp0だけをtickへ加算し、MIDIイベントは出力しない。
- ValleyBell `rcp2mid.c` の現行イベントswitchでは、`case 0x99: // execute external command` はコメントアウトされている。したがって、この0x99の継続データ収集・出力抑止の具体的な挙動を、現行ValleyBellコードの実装例として説明するのは正確ではない。
- rcm2smf `rcm_converter.js` はEVENT.ExtCmd（0x99）をEVENT.TrExcl（0x98）およびEVENT.Comment（F6）と同じイベント抽出ブロックで扱い、後続EVENT.SecondEvt（F7）レコードを連結する。
- rcm2smfはその後のSMF生成段階でEVENT.ExtCmdを外部コマンドのCue Point（Meta Cue）として出力する。したがって、rcm2smfは0x99を単純に捨てるのではなく、MIDIチャンネルメッセージにはせず、SMFのCueとして情報を保持する。

### 参照関係の訂正

S-MU2000のコメント「Reference converters gather its following F7 records as command text, then ignore the instruction for MIDI output」は、ValleyBellだけを指す説明としては不正確である。確認できた役割は次のとおり。

- F7継続レコードの連結：rcm2smfで確認できる。
- 0x99を通常のMIDIチャンネルメッセージとして出力しない：rcm2smfの実装と整合する。
- 外部コマンド情報を完全に捨てずCue Pointとして残す：rcm2smfの実装。S-MU2000の現行処理とは出力方針が異なる。
- ValleyBell現行コード：0x99 caseはコメントアウトされており、同等の処理を確認できない。

### ライセンス観点の暫定評価

- rcm2smfのLICENSEはMITである。MITはBSD 3-Clauseと一般に互換性のある許容的ライセンスであり、仮に具体的なコードの一部を利用・翻案していた場合でも、GPLv2を取り込む場合とは異なるライセンス整理になる。ただし、MITの著作権表示・許諾文保持条件を含め、実際のコピー範囲に応じた確認は必要。
- 今回確認した範囲では、S-MU2000の0x99処理がrcm2smfの具体的なコード表現をコピーしたと立証できる一致は確認していない。共通点は、RCPイベント仕様上のF7継続レコードを連結し、0x99を通常のMIDIチャンネルイベントとして扱わない点である。処理結果はCue Pointを生成するrcm2smfと、イベントを出力しないS-MU2000で異なる。
- よって、この箇所をValleyBell GPLコード由来と評価する根拠は現時点で見つかっていない。一方、rcm2smfの実装を参照したかどうかという開発時の経緯は、GitHubの公開コード比較だけでは確定しない。
- S-MU2000の0x99処理について、BSD表記を直ちに変更すべき根拠は今回の比較からは得られていない。これは0x99箇所に限定した暫定評価であり、RCP全体のライセンスクリアランスを意味しない。

### 共同実装に関するスコープの明記

本調査の対象は、S-MU2000にユーザーとChatGPTが共同で追加したRCP対応機能である。既存のS-MU2000作者が作成した既存コードの出自調査ではない。Git commitのauthor/committer metadataはGitHub上のアカウント表記を示すものであり、AI支援を含む実際の共同作業過程を完全に表すものではない。


## 2026-12-19 追加調査 — FC/FD・E5・ダミーチャンネル比較

### 1. FC/FD（小節参照・復帰）

#### 確認した実装
- S-MU2000は、RCP2のFC引数をトラック先頭からのbyte offsetとして解釈し、ヘッダー長0x2Cを差し引いて4-byteイベントindexへ変換する。範囲外・ヘッダー内・4-byte境界外・FE参照を拒否する。参照チェーンはvisited indexで循環検出し、展開レコード数と処理step数にも上限を設ける。
- S-MU2000はFC参照中にFDへ到達するとFDを出力し、参照を開始したFCの次の位置へ戻る。
- ValleyBellのRCP2処理は、FCのbyte offsetから実データ位置へ移動し、parentPosで呼び出し位置を保持する。FC連鎖はdo/whileで追跡し、FDでparentPosへ戻り、小節位置を記録する。再帰防止や小節数上限も別途持つ。
- rcm2smfはFCをSame Measureとして処理し、offsetからイベントindexへ移動する。lastIndexで参照開始位置を保持し、次のSame MeasureまたはFD/FEで元の位置へ復帰する。無限参照に対して100回の上限を設ける。

#### 比較評価
- 3実装はFCのoffsetを参照先として扱い、参照先の小節データを再利用するという意味論を共有する。
- S-MU2000とValleyBellはbyte offsetを基準にするが、S-MU2000はvector index・visited set・明示的な境界検査・展開予算を使い、ValleyBellはファイル位置・measurePos・parentPosを使う。具体的なデータ構造と制御構造は異なる。
- rcm2smfはevent index・lastIndexを使う点でS-MU2000に近い抽象化だが、参照の入れ子や復帰の扱いは独自のループ構造である。
- S-MU2000のコメントはValleyBellの参照動作を明示しているため、ValleyBellを挙動確認に用いた事実は隠さない。一方、今回比較したコードから逐語的なコードコピーは確認できなかった。
- FC/FDは単純な算術式よりも制御フローの意味論が重要な箇所である。構造が異なることは独立性の判断材料になるが、それだけで法的な独立性を確定しない。

### 2. E5 Key Scan

- S-MU2000はE5を警告対象の非MIDIイベントとして扱い、p0をtickへ加算して次へ進む。
- ValleyBellはE5で警告を表示し、MIDIイベントを書き出さず、共通イベントループ末尾でcmdP0DelayをcurDlyへ加算する。
- 両者の観測可能な処理は「警告・MIDIイベントなし・p0 delayを保持」という点で一致する。
- これはRCPコマンドの意味論・互換動作の一致を示すが、該当処理は短い分岐と共通delay処理であり、今回の比較では著作権上問題となる具体的なコード表現の複製は確認できない。
- S-MU2000のコメントはValleyBellの挙動を参照したと明記している。参照事実はそのまま記録する。

### 3. ダミーチャンネル（トラックヘッダー）

- ValleyBellはトラックヘッダーのMIDI channel byteのhigh bitが立っている場合、KeepDummyCh設定に応じてdummy扱いにし、通常設定ではmidiDev=0xFFとしてイベント出力を抑止する。
- S-MU2000もhigh-bit track MIDI channelをdummy channelとして扱い、そのトラックのMIDIイベントを出力対象から除外する。
- これは同じRCP形式上のchannel flagを処理するための共通動作である。今回確認した範囲では、S-MU2000がValleyBellの具体的なコード片を移植したと判断できる表現上の一致は見つからなかった。
- ValleyBellにはKeepDummyChというユーザー設定があるため、設定によりdummy channelを保持する経路がある。S-MU2000の現行仕様・UIに同等設定があるかは別の機能差として扱い、ライセンス由来の問題とは混同しない。

### 今回のライセンス上の暫定評価

- FC/FD：ValleyBellの挙動を参照したことは明白。具体的なデータ構造・制御フローは異なり、逐語コピーは確認できていない。法的独立性は未確定。
- E5：挙動は一致するが、仕様上の意味論を短い分岐で表したもの。GPLコードの具体的表現のコピーを示す証拠は見つかっていない。
- ダミーチャンネル：RCPのchannel flagの共通意味論に基づく動作一致。具体的なコード移植の証拠は見つかっていない。
- これら3項目について、今回の比較からBSD 3-Clause表記を変更すべきだと判断する根拠は得られていない。ただし、RCP全体のライセンスクリアランスを確定するものではない。

### 次の比較対象
- F5 key signatureのbit変換とp0/delay処理。
- E7 tempoの計算式と端数・境界処理。
- Note gate / Note Offのタイミング管理と同tick順序。
- RCP2/RCP3で共通化された処理と、ValleyBell側のコード構造の対応関係。


## 2026-12-19 追加調査 — F5・E7・Note Gate / Note Off の比較

### 1. F5 Key Signature

#### 確認した実装
- S-MU2000 `src/rcp.cpp` の `decode_key_signature_event` は、p0 bit 3でフラット／シャープを選び、下位3 bitを個数として符号付き値に変換し、bit 4を短調フラグとして扱う。F5イベントのdelay advanceは0。
- S-MU2000のtimeline展開では、F5を現在tickに置き、p0をdelayへ加算せず次のレコードへ進む。
- ValleyBell `RcpKeySig2Mid` はbit 3と下位3 bitから符号付きの調号値を作り、bit 4をmajor/minorに変換する。RCPイベント処理ではp0をキー情報として使用した後、cmdP0Delayを0にしている。
- rcm2smf `convertKeySignature` は下位nibbleを0..7なら正、8..15なら0..-7へ変換し、bit 4をminorとしてSMF Key Signature Meta Eventにする。これはValleyBell/S-MU2000と同じ値を生成する。

#### 比較評価
- 3実装の変換結果・bit意味論は一致する。
- S-MU2000の式・処理構造はValleyBellの短いbit変換と意味論上同じだが、RCP仕様で定義されたbit fieldの直接的なデコードであり、この短い算術・bit操作の一致だけでは具体的なコード複製を示さない。
- S-MU2000のコメントはValleyBellの参照実装のmappingおよびp0処理を参照したことを明示している。参照事実は維持する。
- 今回の比較では、F5についてGPLコードの逐語コピーを立証する表現上の一致は確認できなかった。

### 2. E7 Tempo

#### 確認した実装
- S-MU2000 `rcp2_tempo_us_per_quarter` は、BPMまたはscaleが0ならエラーにし、64-bit unsigned numeratorを使って `(60000000 * 64) / (BPM * scale)` を整数除算する。
- ValleyBell `Tempo2Mid` は同じ整数式を使い、丸めを行わず切り捨てるとコメントしている。BPM・scaleが0の場合の明示的な検査はこの関数内にはない。
- rcm2smfはRCPのtempoイベントをtimestampに対応付けてSMF tempo eventへ変換するが、今回確認した該当コード範囲では、S-MU/ValleyBellと同じRCP2初期BPM×scale式を実行する関数は確認していない。

#### 比較評価
- S-MU2000とValleyBellの整数式・切り捨て結果は一致する。S-MU2000は入力0値を事前拒否し、64-bit型で積を計算する。
- 乗算定数と除算式はRCPのテンポ意味論を実装するための短い算術式であり、式の一致だけでコードのコピー・翻案を示すものではない。
- 今回の比較では、E7計算式についてGPLコードの具体的な表現の複製を立証できる一致は確認できなかった。
- S-MU2000のコメントはValleyBellの整数式に合わせたことを明記しているため、動作参照の事実は記録する。

### 3. Note Gate / Note Off

#### 確認した実装
- S-MU2000はノートイベントを絶対tickへ展開した後、`expand_note_gates` でrunning noteを管理する。管理情報はpitch、MIDI route、Note Off event index、end tick。durationから絶対Note Off tickを計算し、同じpitch・channel・port・enabled状態のノートが継続する場合は既存Note Offを移動する。
- S-MU2000はNote Offをtimeline eventとして明示的に追加し、tickでstable sortする。現行コードのコメントでは、同tickイベントのsource orderを保持し、controllerとgate Note Offの順序について参照実装比較を行った旨を記載している。
- ValleyBellは `RUN_NOTE` 配列にMIDI channel、pitch、Note Off velocity、残りtickを保持する。`CheckRunningNotes` は次のイベントまでのdelay内に期限が来るノートを検出し、delayを減らしながらNote Offを書き出す。`AddRunningNote` と `CheckRunningNotes` はRCP2固有ではなく、共通の `midi_utils.h` helperとして実装されている。
- ValleyBellのRCP2処理では、ノート開始前に `CheckRunningNotes` を呼び、同じpitchのrunning noteがある場合は残り時間を更新してノート長を延長する。新規ノートはNote Onを書き、`AddRunningNote` でNote Offを予約する。Note Off velocity 0x80は、helper内でNote On velocity 0として出力される。
- rcm2smfは各pitchについて残りgate timeを保持する配列を使う。Note Onまたはtieを処理し、既に同じpitchが継続中なら重複Note Onを出さずgate timeを更新する。各イベントの経過時間に応じてNote Offを生成し、track end時にも残存ノートを終了させる。

#### 比較評価
- 3実装はノート長を管理し、必要なtickでNote Offを出すという意味論を共有する。ノート継続・tieや同一pitchの扱いにも共通点がある。
- S-MU2000は絶対tick・event index・routeを持つvector方式、ValleyBellは相対残りtickを持つ固定配列とdelay handler方式、rcm2smfはpitch別gate time配列とtimestamp方式であり、データ構造・処理の流れは異なる。
- ValleyBellのrunning-note helperは汎用MIDI変換用の共通部品であり、RCP固有コードだけを比較するときはhelperの汎用性を考慮する必要がある。
- Note OffをMIDI Note Off statusで出すかNote On velocity 0で出すかは一般的なSMF/MIDI表現の選択であり、その一致だけではコードコピーを示さない。
- 同tickの順序は演奏結果に影響するため、機能的な一致だけでなくイベント順序を比較する必要がある。S-MU2000のstable sort・source order保持とValleyBellのdelay消費方式は同一の実装ではない。rcm2smfもtimestampに基づくイベント生成である。
- 今回確認した範囲では、S-MU2000のNote Gate実装がValleyBellの `RUN_NOTE` / `CheckRunningNotes` の具体的なコード表現・データ構造をコピーしたと判断できる一致は見つかっていない。ただし、参照コメントと動作比較の事実は明白であり、法的独立性を確定するものではない。

### 今回のライセンス上の暫定評価
- F5：仕様上のbit意味論と短い変換処理が一致。具体的コードコピーの証拠は見つかっていない。
- E7：整数式と切り捨て結果が一致。S-MUには0値検査と型の違いがある。式の一致だけではコピーの証拠にならない。
- Note Gate / Note Off：機能上の意味論は共通するが、中心となるデータ構造・時間管理方式は異なる。今回の比較では具体的なコード移植を立証できていない。
- 3項目について、今回の比較だけからBSD 3-Clause表記を変更すべき根拠は得られていない。ただし、RCP全体のライセンスクリアランスを確定するものではない。

### 次の比較対象
- F5/E7/Note Gateの参照コメントが初回commit時点から存在することを踏まえ、コメントが示す「reference converter」の範囲を他のイベント処理についても再点検する。
- RCP2/RCP3共通化部分の具体的なコード構造・データ表現を比較する。
- Note Gateの同tick順序について、テストケースと各実装の出力イベント列を突き合わせ、挙動一致とコード表現の一致をさらに分離して記録する。


## 2026-12-19 追加調査 — RCP3構造パーサーとValleyBellの共通点・相違点

### 比較対象
- S-MU2000: `src/rcp3.cpp` / `src/rcp3.h`（RCP3.0/G36の構造解析）
- ValleyBell: `rcp2mid.c`（RCP2/RCP3共通の変換処理）
- 既存のRCP2パーサー `src/rcp.cpp` は別形式として比較対象に含めた。

### 1. RCP3固定ヘッダーとUser SysEx領域

#### 確認済み事実
- S-MU2000のRCP3 parserは固定ヘッダーサイズを `0x0c98` と定義する。
- S-MU2000は8個のUser SysEx slotを `0x0b18 + i * 0x30` から読み込む。各slotは0x18 byteの名前と0x18 byteのtemplate data。
- ValleyBellはRCP3 header読み込み後、`inPos += 0x318`、rhythm definitionの `0x80 * 0x10 = 0x800` byteをskipし、さらに8個のUser SysEx slot `0x30 * 8 = 0x180` byteをskipしてtrack開始位置へ進む。
- したがってtrack開始位置は両実装とも `0x318 + 0x800 + 0x180 = 0xC98` となる。S-MU2000のUser SysEx開始位置 `0xB18` も同じ領域計算と一致する。
- ValleyBellのRCP3 header field offsetsは、title 0x20、comment 0xA0、track count 0x208、ticks-per-quarter 0x20A、tempo 0x20C、time signature 0x20E/0x20F、key signature 0x210、global transpose 0x211。S-MU2000も同じoffsetを読む。
- S-MU2000はUser SysEx slot内容を構造体へ保持する。今回確認したValleyBellの初期header traversalはslot領域をskipしてtrack開始位置を求めており、この箇所のコード構造は異なる。

#### 評価
ヘッダーoffset、rhythm table長、User SysEx slot数・長さはRCP3ファイル形式のレイアウトに由来する共通性である。S-MU2000はoffsetを定数として分離し、ValleyBellは `inPos` を順次加算する。今回の範囲ではValleyBellのheader parserをそのまま移植したと示す具体的なコード表現の一致は確認できない。

### 2. Track Headerと6-byte Event Record

#### 確認済み事実
- S-MU2000はRCP3 track header sizeを0x2E、event sizeを6と定義する。
- S-MU2000のtrack headerは先頭4 byteをlittle-endian encoded lengthとして読み、その後にtrack ID、rhythm mode、MIDI channel、key、tick offset、mute、0x24 byte nameを保持する。
- ValleyBellはRCP3 track lengthを先頭4 byteのlittle-endian値として読み、その後の0x2A byteをtrack headerとして読む。合計は0x2E byte。
- S-MU2000の6-byte eventは `code, p2, p0(u16 LE), p1(u16 LE)` として保持される。
- ValleyBellのRCP3 event loopも `cmdType=data[0]`、`cmdP2=data[1]`、`cmdP0Delay=ReadLE16(data+2)`、`cmdDurat=ReadLE16(data+4)` として読み、6 byte進む。
- いずれもRCP3のrecord幅・field配置を反映している。S-MU2000は構造体と専用parse関数、ValleyBellは変換ループ内のraw pointer読み出しを使う。
- S-MU2000のtrack parserはtrack lengthを境界として各trackを解析し、FE Track Endまでの6-byte recordを保存する。ValleyBellはPreparseRcpTrackでtrack header/record列を走査し、変換処理側でもfileVerに応じて4-byte/6-byte recordの読み分けを行う。

#### 評価
6-byte recordのfield orderと0x2E header lengthの一致は、RCP3形式そのものから要求される構造的共通性である。S-MU2000の型定義・境界検査・parse関数分割と、ValleyBellのpointer-based parser/変換ループは実装構造が異なる。今回の比較では、具体的なソースコードの逐語コピーを立証できる一致は確認できない。

### 3. RCP3 Track Countと境界処理

#### 確認済み事実
- 両実装ともtrack countが0の場合に18 trackとして扱う。ValleyBellのコメントは初期RCPファイルの互換動作として説明している。S-MU2000のコメントもreference converterのlegacy defaultに言及する。
- S-MU2000はtrack countが36を超える場合に拒否する。
- 今回確認したValleyBellの該当箇所では0を18へ補正する処理はあるが、同じ場所に36超の明示的上限検査は見つからなかった。
- S-MU2000はtrack header size、encoded track length、record幅をparse関数で検査する。ValleyBellはtrack end positionをファイル長にclampし、各fieldをraw bufferから読み取る。

#### 評価
0 track countを18とする互換動作は共通するが、S-MU2000側の36上限検査と境界検査は追加の入力検証である。ValleyBellの既存処理と同じ実装をコピーしたことを示すものではない。ただし、0 countの互換動作をreference converterに合わせた事実はコメントと一致するため、参照事実として記録する。

### 4. RCP3 FC（Same Measure）意味論

#### 確認済み事実
- ValleyBellの共通command switchはRCP2/RCP3のrecord幅を分岐し、RCP3 FCではp0をmeasure ID、p1をcommand IDとして読み取る。
- ValleyBellのRCP3 FC参照位置は `0x002E + (command_id - 0x0030) * 0x06` で計算する。これはRCP3のtrack header 0x2E byteと6-byte event record幅を使う。
- S-MU2000の `src/rcp3.cpp` はFC commandの意味論展開・measure jump・loop expansionを実装していない。raw 6-byte eventを保持する構造解析までである。
- S-MU2000 RCP2側 `src/rcp.cpp` にあるRCP2 FC/FD展開は4-byte event用であり、RCP3 FCのp0/p1解釈やoffset計算を共有していない。

#### 評価
RCP3 FCの特殊なoffset式はValleyBell実装に存在するが、今回確認したS-MU2000 RCP3 parserにはその式も意味論処理も存在しない。したがって、このFC処理についてS-MU2000がValleyBellの実装コードを移植したという証拠はない。将来RCP3 command semanticsを追加する場合は、RCP2のFC処理をそのまま流用せず、RCP3の6-byte recordとcommand ID基準を別途設計・検証する必要がある。

### 5. RCP2/RCP3共通化の実装構造

- ValleyBellは1つの `rcp2mid.c` にRCP2/RCP3両形式を持ち、header field、track header、record width、FC offsetなどを `fileVer` 分岐で切り替えたうえで、共通のcommand switchと変換処理を使用する。
- S-MU2000は `rcp.cpp` と `rcp3.cpp` を分離し、RCP2は4-byte eventのtimeline展開を持つ一方、RCP3は6-byte eventの構造解析に限定している。
- S-MU2000のRCP3 header/track/event structはRCP3のraw fieldを保持する。RCP2のtimeline eventやcommand expanderとの共通化は現状行われていない。
- この設計差は、少なくとも今回確認したRCP3 parserの範囲では、ValleyBellの一体型parser/command switchをそのまま移植した構造ではないことを示す。
- ただし、ファイル分割や関数分割だけで法的独立性が確定するわけではない。意味論・field layout・特殊コマンドの由来は引き続き個別に評価する。

### 今回のライセンス上の暫定評価
1. RCP3 header offsets、0xC98 track start、0x2E track header、6-byte record、field orderは形式上の構造に由来する一致であり、これらだけではGPLコードのコピーを示さない。
2. S-MU2000は専用struct・関数・境界検査で構造を解析し、ValleyBellはraw pointerとfileVer分岐で解析・変換する。確認した範囲で具体的な関数本体の逐語コピーは見つかっていない。
3. RCP3のFC意味論・ループ展開はS-MU2000 parserに存在せず、ValleyBellの特殊なFC offset式の移植も確認されない。
4. track count 0を18とする互換動作はValleyBellをreferenceとして明記している。これは動作参照の記録であり、コードコピーの立証とは区別する。
5. 今回のRCP3構造parser比較だけではBSD 3-Clause表記を変更すべき根拠は得られていない。ただし、RCP対応全体のライセンスクリアランスを確定するものではない。

### 次の調査対象
- RCP3 parserの初回追加commitと、User SysEx slot読込・track count互換処理の追加履歴を確認し、各実装判断がいつ導入されたかを記録する。
- RCP3のF6/F7/98、FC/FD、F8/F9を、S-MU2000に未実装の部分も含めてValleyBell/rcm2smf/RCPFormatと比較する。
- RCP2/RCP3の共通化が必要になった場合、仕様上共通なfield decodeと、形式固有のrecord semanticsを分離する設計方針を記録する。


## 2026-12-19 追加調査 — RCP3初回追加履歴とF6/F7/98・User SysExの実装比較

### 1. RCP3 parserの初回追加履歴

GitHubのsrc/rcp3.cppファイル履歴とcommit diffを確認した。

- 初回追加commit: 9f90290347b96f7b5c02b96127b2fd6b12ffc436
- commit日時: 2026-11-06 05:09:21 UTC
- message: Add G36 structural parser without player integration
- 同じcommitでsrc/rcp3.cpp（109行）とsrc/rcp3.h（62行）が新規追加され、CMakeLists.txt、Makefile、verify.cpp、tests/verify.txtにも登録された。
- src/rcp3.cppの初回追加時点で、固定ヘッダー解析、8個のUser SysEx slot読込、track count 0を18に補正する互換処理、36超の拒否、6-byte eventの構造解析が一度に導入されている。
- 今回取得したファイル履歴では、その後のe9843e38d4796e38515070a76a17192a1aa1b54c（2026-11-06 08:07:41 UTC）にRevert temporary G36 integration after CodeQL validationというcommitも存在する。これは別の統合状態を戻した履歴であり、今回調査しているparser追加commitの内容・由来を変更するものではない。
- 現在の調査対象branch上でもrcp3.cppとrcp3.hを再取得でき、同parserの内容を確認した。

### 2. User SysEx slotの末尾F7処理 — 今回見つかった重要な類似点

RCPFormat.txtはG36 headerのUser SysEx領域について、各slotのデータが0x18 byteであり、先頭F0を含まず、残りをF7でpaddingすると記載している。

ValleyBellのRCP3 header処理は、User SysEx data長を次の汎用helperで求める。

- GetTrimmedLength(0x18, data, 0xF7, 1)
- helperは末尾のF7をすべてtrimし、trimが発生した場合は最後のF7を1 byteだけ残す。
- その後のUser SysEx処理では、templateを展開し、F7終端がなければ追加する。

S-MU2000のRCP3初回追加コードは、同じ目的に対して次の処理を直接記述している。

- 末尾のF7をwhile loopで取り除く。
- 取り除いた場合はlengthを1増やし、終端F7を1 byte残す。

両者は、対象データ・trim対象・最終F7を1 byte残す結果が一致し、処理手順もかなり近い。単に「User SysExはF7でpaddingされる」という仕様共通性より一段踏み込んだ類似として記録する。

ただし、S-MU2000はValleyBellの汎用helperを呼び出しておらず、コード表現も同一ではない。仕様から同じ処理を導ける可能性もあるため、この一致だけでコピー・翻案を確定しない。初回commit時点から存在するため、開発時にreference converterのどの箇所を見ていたか、実装経緯の確認対象とする。

なお、S-MU2000のRCP2 header parserはUser SysEx slotの末尾F7をすべて取り除き、後段のSysEx処理で終端F7を付ける方式である。今回のRCP3方式はRCP2側の現在の実装とは異なり、ValleyBellのRCP3側helperの結果に近い。この差も記録しておく。

### 3. RCP3 F6/F7/98の仕様とValleyBell実装

RCPFormat.txtのG36定義では、イベントは6 byteで、command code以外にp2 1 byte、p0 2 byte、p1 2 byteを持つ。したがってF7 continuationは各レコードにつき5 parameter byteを運ぶ。

ValleyBellのGetMultiCmdDataSize / ReadMultiCmdDataは、RCP2とRCP3で処理を明確に分ける。

- RCP2: 4-byte recordを4 byte間隔で走査し、各F7からp1/p2の2 byteを収集。
- RCP3: 6-byte recordを6 byte間隔で走査し、各F7からcode以外の5 byteを収集。
- RCP3 F6 comment: 初回イベントの5 parameter byteも含め、後続F7の5 byteずつを連結する。
- RCP3 98: 初回98のパラメータはSysEx templateへの置換値として渡し、後続F7から5 byteずつを収集してtemplateを展開する。RCPFormat.txtはRCPとG98で初期p1/p2の扱いが異なる旨を記載しているため、RCP2の2-byte処理をそのまま流用できない。

一方、S-MU2000の現在のsrc/rcp3.cppは、6-byte recordをraw eventとして保持する構造parserであり、F6 comment抽出、F7連結、98 SysEx展開、90..97 User SysEx command処理を実装していない。よって、これらの意味論についてS-MU2000とValleyBellの実装コードを直接比較して「同じ処理」と評価する段階にはない。

rcm2smfの現行parseRcpはRCP2 signatureを検査するRCP2 parserであり、今回確認した範囲ではG36/RCP3 parserではない。したがってrcm2smfをRCP3のF6/F7/98実装比較対象として扱わない。以前の比較でrcm2smfのRCP2 F7連結を説明した箇所は、RCP3の5-byte continuation仕様の根拠にはならない。

### 4. FC/FD・F8/F9の現状

- RCPFormat.txtはG36のFCでp1をmeasure内の先頭command IDとして扱い、最初のcommand IDが0x30であること、offset式が0x2E + (p1 - 0x30) * 6となることを説明している。
- ValleyBellはRCP3時に6-byte recordを読み、FCのp1から上記offsetを計算し、measure jump/FC chain/FD復帰を共通変換ループ内で処理する。
- ValleyBellはF8/F9について、入れ子loop stack、loop count、無限loop相当値、最大8段のnestingを扱う。
- S-MU2000 RCP3 parserはFC/FD/F8/F9の意味論を展開せず、raw eventとして保持する。RCP2用のFC/FD・F8/F9展開コードは4-byte eventを前提としており、RCP3側で共有されていない。

このため、現段階でこれらのRCP3制御フロー処理に関してS-MU2000がValleyBellのコードを移植したとする証拠はない。将来実装する場合は、RCP3の6-byte recordとcommand ID基準を別途扱う必要がある。

### 今回のライセンス上の暫定評価

1. RCP3 parserの初回追加commitと、User SysEx slot読込・track count互換処理の導入時期を特定できた。
2. User SysExの末尾F7処理には、ValleyBellのRCP3 helperと結果・処理手順が近い類似が見つかった。これまでの「構造が異なる」という評価だけでは見落とすため、今後の由来確認対象として明示する。
3. ただし、仕様上のpadding処理として同じ結果に至る可能性があり、現時点でコードコピーや翻案を確定できない。実装経緯・初回commit前の作業記録が追加で必要。
4. RCP3 F6/F7/98/FC/FD/F8/F9の意味論はS-MU2000側に未実装であり、現在の構造parserとのコード類似を評価できる対象ではない。
5. rcm2smfの現行parserはRCP2用であり、RCP3の独立した実装根拠として扱わない。
6. 今回の調査だけでBSD 3-Clause表記を変更すべきかは判断できない。特にUser SysEx trimの類似については、BSD維持を前提に結論を誘導せず、参照事実とコード表現の近さを作者に説明できる形で残す。

### 次の調査対象

- User SysEx trim処理のS-MU2000初回commit以前の作業履歴・RCP2側実装履歴・コメント追加履歴を追い、ValleyBell helperとの関係を確認する。
- RCP3 headerのUser SysEx slotに関して、ValleyBellが実際にどの順序でslotを読み込み、どの値を保持するかを初期commitと現行commitで比較する。
- RCP3の実サンプルが利用可能なら、User SysEx slotのF7 paddingパターン（全F7、末尾1個、途中F7、F7なし）を調べ、仕様とparserの境界条件を確認する。
- RCP3 F6/F7/98/FC/FD/F8/F9は、S-MU2000側の意味論実装が追加された段階で、コード比較を再開する。


## 2026-12-19 追加確認 — User SysEx trim処理の先行実装とRCP2側との差

### 確認済みの履歴

- ValleyBell/MidiConvertersのrcp2mid.c初回公開commitは2019-05-28のa4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e。
- この初回commitには、すでにRCP3/G36の識別・header解析・6-byte event処理・RCP3のF7 continuation処理が含まれている。
- 同じ初回commitに、RCP3 User SysEx slotのデータ長をGetTrimmedLength(0x18, data, 0xF7, 1)で取得する処理も含まれていた。後年追加された処理ではない。
- S-MU2000のRCP2 parser初回commitは2026-10-27の8ac4292698338f29a6629f4d4c9a8e1480eaf56f。初回版から、RCP2 User SysExの末尾F7 paddingはすべて取り除き、後段のSysEx処理で終端F7を追加する方式だった。
- S-MU2000のRCP3 parser初回commitは2026-11-06の9f90290347b96f7b5c02b96127b2fd6b12ffc436。こちらでは、末尾F7を取り除いた後、1 byteだけ戻して保持する方式が導入された。
- したがって、S-MU2000のRCP3 User SysEx trim処理は、S-MU2000自身の先行RCP2 parserの方式とは異なり、2019年から存在するValleyBell RCP3 helperと同じ結果・同じ条件分岐の形になっている。

### 類似性評価の更新

今回の履歴確認により、User SysEx trimの類似は単に現在の2つのコードを並べたときの偶然の一致だけではなく、ValleyBell側に同じRCP3処理が先行して存在したことまで確認できた。

これは、今回までに見つかった中では、仕様上のfield layoutや単純な数式一致よりも注意を要する実装パターンである。特に、末尾F7をすべて除去するのではなく、paddingをtrimした後に終端F7を1 byteだけ残す選択が一致している点を重視する。

ただし、次の点は未確認である。

1. S-MU2000のRCP3 parserを作成した際に、ValleyBellの該当コードを実際に参照したか。
2. この処理がRCPFormat.txtのpadding定義から独立に導かれたものか、reference converterの具体的な処理判断を採用したものか。
3. 具体的なコード表現の翻訳・移植があったか、単に同じ短いアルゴリズムを別表現で実装したか。

現時点で「コピーがあった」と断定しない。一方、これまでの「今回確認した範囲で具体的なコードコピーを立証できていない」という総括には、この類似を明示的な留保として付記する必要がある。RCP3 parser全体のライセンス評価を、単純に「構造が異なるため問題なし」と説明してはならない。

### 今後の確認方法

- RCP3 parser作成時の作業メモ、ChatGPTとの実装指示・回答、参照したソース範囲が残っている場合は、User SysEx trim処理をどの資料から導いたか確認する。
- 作者に説明する場合は、ValleyBellの2019年初回commit、S-MU2000のRCP2初回実装、S-MU2000のRCP3初回実装の3点を並べ、類似と差異を隠さず提示する。
- この1処理だけでBSD 3-Clause表示の変更要否を決めない。必要なら該当箇所の独立再実装を検討するが、先に作業経緯と権利関係を確認する。


## 2026-12-19 追加調査 — User SysEx trim helperの実コード・仕様文言・参照認識の切り分け

### 1. ValleyBell helperの実際の処理を再確認

ValleyBellのrcp2mid.cにあるGetTrimmedLengthの実装本体は、次の一般的な処理である。

- dataLenから末尾方向へ走査する。
- trimCharと異なるbyteに到達するまで長さを減らす。
- leaveLastが非0で、trimが発生していれば、長さを1増やす。
- RCP3 User SysExではdataLen=0x18、trimChar=0xF7、leaveLast=1で呼び出す。

S-MU2000のRCP3初回実装は、同じ動作を専用のwhile loopとifで直接記述している。関数名・引数構成・汎用helper自体はコピーしていないが、実行される条件と結果は一致する。

この差は、汎用helperをそのまま移植したケースではないことを示す一方、helperを読んで同じ処理を直接書き直した可能性までは否定しない。

### 2. RCPFormat.txtが明記している範囲

RCPFormat.txtのG36 User SysEx説明は次の内容である。

- 0x18 byteのname
- 0x18 byteのSysEx data
- leading F0を含まない
- F7 bytesでpaddingされる

確認した該当箇所には「末尾F7をtrimしたあと、最後の1 byteを残す」というアルゴリズムまでは明記されていない。

したがって、S-MU2000の処理は「F7 padding」という仕様記述だけから自然に実装し得る単純な方法ではあるものの、ValleyBell実装のleaveLast=1という具体的な選択と一致する点は、独立した確認事項として残す。

### 3. S-MU2000側でreference converterを認識していた証拠

S-MU2000 RCP3 parser初回commitのtrack_count処理には、次のコメントがある。

- track_countが0なら18に補正する。
- コメントに「legacy default used by the reference converter」と明記されている。

これは、少なくともRCP3 parser実装時にreference converterの互換動作を認識し、track countの判断に反映したことを示す直接的なソースコード上の証拠である。

ただし、このコメントはtrack countの0→18補正についての参照認識を示すものであり、User SysEx trimの具体的な実装もValleyBellから採用したことを直接証明するものではない。参照対象のどの部分を確認したかは未確定である。

### 4. ライセンス評価への影響

- User SysEx trimは、ValleyBellの2019年初回公開時点の実装と動作が一致する。
- 仕様書はF7 paddingを規定するが、leaveLast=1というアルゴリズムの詳細までは明記していない。
- S-MU2000はreference converterの互換動作を少なくともtrack count処理で明示的に参照している。
- したがって「ValleyBellを全く参照していない」とは言えない。一方、「User SysEx trimもValleyBellコード由来」とまでは証明できない。
- 短い末尾trim処理は独立に実装しやすい処理でもあるため、類似だけで著作権上の翻案・コピーを結論づけない。
- 今後の作者向け説明では、参照認識の存在、trim処理の具体的類似、直接的な由来証拠の欠如を別々に記載する。BSD 3-Clauseの結論を先に決めず、必要なら実装経緯を確認したうえで扱う。

### 次の調査対象

- RCP3初回commitの作業記録と当時の会話ログが残っていれば、track count 0→18とUser SysEx trimの判断根拠を個別に照合する。
- RCP3 header parserの残りの処理（固定文字列trim、offset、track length検査、FE終端）について、ValleyBellの同等箇所と比較し、単純な仕様実装と特有の処理選択を区別する。
- RCP3サンプルでUser SysExのpadding実例を確認し、F7を1 byte残すことがデータの実際の意味と整合するかを確認する。


## 2026-12-19 追加調査 — RCP3 header文字列・track構造検査の実装差

### 1. 固定長文字列の末尾処理

S-MU2000 RCP3のfixed_stringは、指定領域の末尾にあるNUL byteまたはASCII spaceを除去してstd::stringを作る。最初のNULで切る処理ではなく、末尾側だけをtrimする。

ValleyBellのReadRcpStrは、GetTrimmedLengthを使って末尾spaceをtrimする。NUL byteはReadRcpStrでは特別扱いされない。ファイル名用のReadRcpStr0は別関数で、最初のNULで停止した後に末尾spaceをtrimする。

したがって、S-MU2000 fixed_stringとValleyBellのReadRcpStr/ReadRcpStr0は目的が近いものの、NULの扱いと処理構造が異なる。今回確認した範囲で関数本体のコピーは見つからない。

### 2. Track header / record境界検査

S-MU2000 RCP3は、track headerのencoded_lengthについて、header size未満または利用可能な入力sizeを超える値を拒否する。track sequenceは6-byte record単位で読み、FE Track Endがない場合やrecord途中で終わる場合はエラーにする。trackごとの入力残量も事前に確認する。

ValleyBellはRCP3のtrack/event処理を既存のRCP変換ループと共通化し、raw buffer位置・track length・file lengthを使って読み進める。RCP3 record幅は6 byteとして分岐する。今回比較した範囲では、S-MU2000の境界検査・エラー処理は専用関数として独立しており、ValleyBellの変換ループをそのまま移した形ではない。

### 3. 評価

- 固定長文字列、track length、6-byte record、FE終端はRCP3形式を読むために必要な処理であり、機能上の一致だけではコード由来を示さない。
- 文字列trimのNUL処理、専用関数化、入力境界検査の組み立てには実装上の差がある。
- 今回の追加比較では、User SysEx trim以外に、ValleyBell固有のコード表現をS-MU2000 RCP3 parserへ移したと判断できる一致は見つからなかった。
- ただし、User SysEx trimの由来に関する留保は解消していない。RCP3 parser全体についてBSD 3-Clause表記の適否を最終確定するものではない。

### 次の調査対象

- RCP3実サンプルに含まれるUser SysEx slotの実データを確認し、末尾F7 paddingの実例とtrim結果を照合する。
- RCP3初回追加時の作業記録が残っている範囲で、reference converterの参照箇所を特定する。
- 以降はRCP2 parserの同tickイベント順序・Note Gateなど、既存のライセンス調査項目に戻り、特有の処理選択とコード表現の一致を引き続き確認する。


## 2026-12-19 追加調査 — 保存済みG36実サンプルの所在とバイナリ検証上の制約

### 1. private-data repository内のG36サンプルを確認

pikachu364/S-MU2000-private-dataのmain branchを確認し、次の実G36ファイルが保存されていることを確認した。

- G36_DATA/85SO018A/85SO018A.G36（59,396 bytes）
- G36_DATA/EVA3_22D/EVA3_22D.G36（19,650 bytes）
- G36_DATA/SAKURA/SAKURA.G36（37,110 bytes）
- G36_DATA/TAKARAJI/TAKARAJI.G36（105,638 bytes）

85SO018AにはRCPCVC、rcm2smf、ValleyBell各converterの出力MIDIも保存されている。TAKARAJIにもValleyBell変換出力と変換状況メモがある。

### 2. 既存の変換状況メモから確認できること

- 85SO018Aのrcm2smf変換メモには、無限loopを検出してloop回数を2に設定したというログが複数記録されている。
- TAKARAJIのValleyBell変換メモには、入力をRCP file version 3として認識し、複数trackのRhythm Modeを表示した後、変換完了したログが記録されている。

これらはRCP3実データとconverter出力が存在すること、および変換時のloop処理・track metadataの参考情報である。ただし、User SysEx slotのF7 padding byte列を直接示すものではない。

### 3. バイナリ内容の直接検査について

今回利用できるGitHub取得経路では、G36ファイル本体のbinary responseがUTF-8 textとして受け付けられず、バイナリbyte列を取得・解析できなかった。GitHubのファイル一覧からサイズ・配置は確認できたが、0xB18以降の8 slotを直接読み取ったとは扱わない。

したがって、今回の調査では次の事項を未確認のままとする。

- 各G36サンプルのUser SysEx slotに実際に何byteのF7 paddingがあるか。
- 末尾F7が0個、1個、複数個のどのパターンか。
- S-MU2000の「末尾F7をtrimして1 byte残す」処理が、これらの実データに対してどの長さを返すか。

### 4. ライセンス調査上の扱い

実サンプルの存在やconverterが正常にRCP3として認識したログは、形式・互換性の検証には有用だが、S-MU2000のUser SysEx trimコードの由来を証明しない。バイナリ内容を確認できていない以上、実データのpadding傾向を根拠に独立実装だったと結論づけることも避ける。

User SysEx trimの類似は引き続き由来確認対象として残す。次回は、G36データをローカル環境でbyte-level inspectionできる場合に限り、各slotのoffset 0xB18 + i*0x30、data開始位置+0x18、data長0x18を記録し、ValleyBell/S-MU2000双方のtrim結果を比較する。

### 次の調査対象

- ローカルで取得可能なG36サンプルのUser SysEx slotをbyte単位で確認する方法を確保する。
- その間はRCP2 parserの同tickイベント順序・Note Gateの比較に戻り、実コードの類似と仕様上の共通性を分けて記録する。


## 2026-12-19 追加調査 — RCP2 Note Gateと同一tickイベント順序の実装比較

### 1. 比較対象と確認したソース

- S-MU2000: `src/rcp.cpp`、対象ブランチ `feature/rcp2-parser-skeleton`。取得時blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。
- ValleyBell/MidiConverters: `rcp2mid.c`、master branchの公開ソース。
- ValleyBell側のRCP2/RCP3共通変換ループとNote Gate処理を確認した。

### 2. ValleyBell側のNote Gate処理

ValleyBellのトラック変換ループでは、ノートレコードの処理前に `CheckRunningNotes(fInf, &MTS->curDly, ...)` を呼び、同じ音程の再発音があれば既存のrunning noteの残り長を更新して新規Note Onを抑止する。新規ノートはNote Onを出力し、`AddRunningNote`でrunning note管理へ登録する。

また、MIDI delay処理のcallback `MidiDelayHandler` でも `CheckRunningNotes` を呼び、delay中に期限が到来したNote Offを処理した後、残存ノートの長さをdelay分だけ減算する。つまり、Note Off生成は単純な「全ノートを先に絶対tickへ変換して後でsort」だけではなく、変換ループとMIDI delay処理に結び付いた状態管理である。

ValleyBell側は `MAX_RUN_NOTES = 0x20` の固定配列 `RunNotes` を使用する。S-MU側のvector方式とはデータ構造が異なる。

### 3. S-MU側のNote Gate処理

S-MU `expand_note_gates` は、入力timelineを走査してrunning note vectorを管理し、ノートの終了tickを `event.tick + duration` で算出する。同一pitchかつchannel/port/enabledが一致するactive noteを探し、再発音時には既存Note Offのtickを更新する。duration=0の場合は既存Note Offを移動させ、該当するNote Onを新たに作らない。新規ノートではNote Onの直後に絶対tickのNote Offを追加する。

最後に `std::stable_sort` でtick順に並べ、同一tick内は生成前の相対順序を維持する。Note OffはMIDI出力時にNote On velocity 0として符号化される。

### 4. 実装類似性の評価

- 共通する機能意味論：同一pitchの再発音時に既存ノート長を更新し、重複Note Onを抑止すること、ノート長からNote Offを生成すること。
- 異なる実装構造：ValleyBellはMIDI出力時のdelay callbackと固定長running-note配列を使う。S-MUは絶対tick、vector、イベント列へのNote Off挿入、stable sortを使う。
- 今回確認した範囲では、ValleyBellの関数本体やデータ構造をS-MUへ逐語的に移したと判断できる一致は確認できない。
- ただし、同じ音程の再発音処理やNote Offタイミングの意味論はValleyBellと一致する。S-MUソースにはreference converterとの一致を意識したコメントがあるため、「ValleyBellを参照せず独立に設計した」と説明するのは不正確。
- 実装構造が異なることだけで著作権上の独立性が確定するわけではない。

### 5. 同一tickイベント順序に関する重要な観察

S-MUの `expand_note_gates` は、stable sort後に同一tick範囲を走査するが、現行コードではその範囲に対する並べ替え処理を行わない。コメントでは、Note Offをcontrollerより常に優先させる固定priorityはreference converterと一致しないため、source timelineの安定順序を保持すると説明している。

ValleyBell側では、MIDIイベント出力に伴うdelay処理中にもNote Off判定が行われる。そのため、controllerとNote Offの同一tick順序は、単純なイベント種別priorityではなく、実際のdelay callbackとコマンド出力順序に依存する。

この点は両実装の処理モデルが異なる重要な差である。S-MU側のコメントは参照コンバーターの挙動を意識している証拠だが、コメントだけでは実際の全ケースで出力順が一致することを証明しない。特に、Note Off期限とcontrollerの発生tickが一致するケース、同一tickに複数Note On/Offがあるケースをfixtureで個別検証する必要がある。

### 6. ライセンス上の暫定評価

今回のNote Gate比較では、ValleyBellのGPL実装と機能意味論の共通性・参照関係は確認できた。一方、固定配列・delay callback方式と、絶対tick/vector/stable-sort方式には明確な構造差があり、具体的なコードコピーを示す一致は今回確認できなかった。

したがって、現時点でGPLコードのコピーを立証したとはいえない。ただし、参照コンバーターの挙動を意識して互換動作を実装した事実は透明に扱う必要がある。BSD 3-Clause維持の最終判断には、開発時の実際の参照範囲・作業経緯と、他のコマンド処理を含む全体確認が引き続き必要である。

### 次の調査対象

- 同一tickのNote Off/controller/Note On組み合わせについて、S-MU fixtureとValleyBell出力をケース別に照合する。
- ValleyBellの `CheckRunningNotes` とrunning-note補助関数の定義・呼出条件を追跡し、S-MUの再発音処理と差分表を完成させる。
- RCP2のNote Gate以外のMIDIチャンネルイベント（EA/EB/EC/ED/EE、D0/D2/D3）について、ValleyBellのdelay処理・出力処理とS-MUの絶対tick方式を比較する。


### 7. Running-note helperの定義まで確認した追加差分

今回、ValleyBell/MidiConvertersの `midi_utils.h` と `midi_funcs.h` まで追跡し、前回は未確認だったhelper本体を確認した。

- `RUN_NOTE` は `midChn`、`note`、`velOff`、`remLen` を保持する。
- `AddRunningNote` は固定配列に1件追加し、上限に達するとNULLを返す。
- `CheckRunningNotes` は現在のdelay内で最も早く期限切れになるノートを探し、delayをその位置まで進め、Note OffをMIDIデータへ直接書き込む。複数ノートが同じ時点で期限切れになる場合は配列順に出力し、終了要素をmemmoveで詰める。
- `MidiDelayCallback` は `WriteMidiDelay` から呼ばれ、callbackが非0を返すと通常のdelay出力をスキップする。ValleyBellの `MidiDelayHandler` はrunning noteの期限切れ処理後、残存noteのremLenをdelay分だけ減らす。
- RCP変換ループではノートイベント処理前にも `CheckRunningNotes` を呼び、同じpitchが既にrunning中ならそのノートのremLenを `MTS->curDly + cmdDurat` に更新し、新しいNote Onを出さない。

### 8. S-MUとの条件比較に関する補足・訂正

ValleyBellのRCPループ内の再発音検索は `RunNotes[curRN].note == curNote`（pitch比較）である。running-note helper自体は出力用にMIDI channelを保持するが、このRCPループの再発音検索条件にはchannel/port比較が明示されていない。S-MUの `expand_note_gates` はpitchに加えてroute.channel、route.port、route.enabledを照合する。

ただし、ValleyBell側の処理はトラック単位の変換状態・MIDI channelと結び付いているため、この条件式だけを取り出して「異なるMIDI channelのノートを誤って統合する」と断定してはならない。確認できた事実は、検索式の表現が異なること、およびS-MU側がroute情報を比較条件に含めていることまでである。

### 9. 同一tick処理モデルのより具体的な差

ValleyBell `CheckRunningNotes` はdelayを消費しながら期限切れNote Offをその場で出力する。Note Offのdeltaを最初の期限切れノートに設定し、同時刻に期限切れになる後続ノートはdelta 0で続けて出力する。このため、期限が現在のdelay範囲内にある場合、次のchannel event等を書き出す前にNote Offが挿入される場合がある。

S-MUはNote Onを含むsource timelineから絶対tickのNote Offを生成し、stable sortでtick順に整列する。同一tickはstable sort前の順序を維持する。したがって、同じtickに見えるNote Offとcontrollerの順序を比較する際は、単純にイベント種別だけで比較せず、ValleyBell側でNote Offがdelay callbackにより出力された時点と、S-MU側で元イベント列へ挿入された位置を照合する必要がある。

### 10. コード由来評価の更新

helper本体まで確認した結果、ValleyBell側は固定配列・remLen・delay callback・MIDI byte列への直接出力という具体的な構成である。S-MU側は絶対tick・vector・Note Offイベントオブジェクト・stable sortという構成であり、今回確認した範囲でhelper本体の移植を示すコード表現の一致は見つからなかった。

一方、同音程再発音時のノート長更新という挙動は共通し、S-MUのコメントにもreference converterの同一tick挙動への言及がある。したがって、挙動参照の事実は明示しつつ、コードコピーを立証したわけではないという区別を維持する。

### 次の調査対象（更新）

- ValleyBellのRCPトラック処理でRunNoteCnt/RunNotesがトラック開始時・終了時にどう初期化/flushされるかを確認し、pitchだけの再発音検索が実際に作用する範囲を確定する。
- RCP2の同一tick fixtureについて、元イベント順、note gate expiry、controllerの順番をケース単位で確認する。
- S-MUのroute change（E6）をまたぐ同一pitchノートのfixtureを確認し、route固定の意味論を検証する。


### 11. ValleyBell running-note stateのtrack境界を確認

RCP変換ループ本体の初期化・終了処理まで確認した。

- `RcpTrk2MidTrk` の各track処理開始時に `RunNoteCnt = 0` としている。
- track処理終了時には `FlushRunningNotes(..., 0)` を呼ぶ。cutNotes=0は残っているノートを途中で切らず、最長ノートの終了までdelayを進めてNote Offを出す設定。
- したがって、RCPの各trackはrunning-note stateを共有しない。前節のpitchのみの再発音検索は、そのtrack内のRunNotesに対して行われる。
- `RUN_NOTE.midChn` はNote Off出力用に保持されるが、track内で再発音対象を検索する式はpitch比較のみ。trackごとに処理されるため、別trackのMIDI channelのノートを横断して統合するという解釈は誤り。
- `MidiDelayCallback = MidiDelayHandler` はmainで設定され、`WriteMidiDelay`経由のdelay処理にrunning-note expiryを組み込む。

この確認により、S-MU側がroute.channel/port/enabledまで比較することと、ValleyBell側がtrack単位でstateを分離したうえでtrack内のpitchを比較することの違いが明確になった。両者の条件式は異なるが、別track間のノート混同を示すものではない。

### 12. ライセンス比較上の整理

ValleyBellのNote Gate実装を構成する `rcp2mid.c`、`midi_funcs.h`、`midi_utils.h` の役割と呼出関係を確認した。RCP track開始時のstate reset、終了時のFlush、delay callbackまで含めて処理モデルを把握した。

S-MU側のabsolute-tick/vector方式とは具体的な実装表現が異なる。今回確認したソース範囲でhelper本体のコピーを示す一致は見つかっていない。一方で、同音程再発音時のNote Gate意味論およびreference converterの同一tick挙動を意識した設計は確認できる。したがって、機能・挙動の参照とコードの複製・翻案の判断は引き続き分離する。



### 13. RCP2 E6 route changeとNote Gateの追加比較

今回、ValleyBell `rcp2mid.c` のE6処理、`RUN_NOTE` helper、S-MU `src/rcp.cpp`、S-MU `src/verify.cpp` のE6回帰fixtureを照合した。

**ValleyBell E6処理**
- E6の `cmdP1` から1を引き、bit 7が立つ場合はdummy routeとして扱う。
- 通常routeでは上位側からMIDI port、下位4bitからMIDI channelを取り出す。
- MIDI Port Prefix（Meta 0x21）とMIDI Channel Prefix（Meta 0x20）を出力し、`MTS->midChn` を更新する。
- Note On時には `AddRunningNote(..., MTS->midChn, pitch, ...)` で、その時点のchannelをRUN_NOTEに保存する。
- 後続E6でactive channelが変わっても、`CheckRunningNotes` は保存済み `RUN_NOTE.midChn` を使ってNote Offを出力する。したがって、Note Offは発音時channelに保持される。
- MIDI portはMIDI Port Prefixで表現され、Note Off自体のRUN_NOTE構造にはport fieldがない。MIDI Port Prefixの解釈はMIDI track内のメタイベント順序に依存するため、port変更をまたぐNote OffについてはSMFイベント列を含めた追加確認が必要。

**S-MU E6処理**
- E6は独立した `route_change` timed eventとして保持され、tick進行も通常timelineへ反映される。
- Note Gate展開前にtimelineを走査し、各Note Onへその時点のroute（channel/port/enabled）を固定する。
- Note Gateで生成するNote Offへ元Note Onのrouteと `route_fixed` を引き継ぐ。
- MIDI出力時はroute_changeでactive mappingを更新する一方、route_fixedなNote OffはNote On時のchannel/portを使う。
- そのためE6後のNote Offも発音時のrouteへ送られる設計である。

**既存回帰fixtureの確認**
- `src/verify.cpp` のE6 route fixtureは、E6によるport/channel切替、dummy切替、tick進行を検査している。
- E6 Note Off回帰fixtureは、最初のNote Onをport 0/channel 0、E6後の別Note Onをport 1/channel 2で出力し、それぞれのNote Offが発音時portへ戻ることを検査する。
- さらにtrack MIDI mapping fixtureは、Note On後にE6でrouteを変更しdummyへ切り替えた後でも、Note Offが元のport/channelへ出ることを確認している。
- `tests/verify.txt` に上記項目の合格記録がある。ただし今回の調査はソースと既存テスト記録の確認であり、この場でCIを再実行したものではない。

**比較評価**
- 両実装とも、Note OffをNote On時のMIDI channelに保持するという必要な意味論を実現している。
- ValleyBellはRUN_NOTE内のchannel保存とSMF MIDI Port Prefixを使う。S-MUはroute情報をNote On/Note Offイベントに保持し、出力時にrouteを選択する。
- 実装表現は異なり、今回のE6/Note Gate比較でValleyBellコードの逐語コピーを示す一致は確認できなかった。
- E6とNote Gateの意味論が共通すること、reference converterの挙動を意識した設計があることは引き続き明記する。挙動一致のみでコード由来を断定しない。
- port変更をまたぐNote OffのSMFイベント順序・実際のMIDI port解釈は、ValleyBell側の出力生成経路をもう一段確認する余地がある。

### 14. 次の調査対象

- ValleyBellの `WriteMetaEvent(0x21)`、track output、MIDI port prefixの出力順と、E6をまたぐrunning Note Offの実際のSMF event列を確認する。
- S-MUの同一tick Note Off/controller/Program Change fixtureの具体的な入力順と期待出力を確認する。
- Note Gateの再発音処理で、E6 route変更直前・同tick・変更直後のケースを分けて比較する。


### 15. ValleyBell MIDI Port Prefixとrunning Note Offの追加確認

ValleyBell `rcp2mid.c`、`midi_funcs.h`、`midi_utils.h` のイベント出力経路を追加追跡した。

**確認できた実装事実**
- E6の通常route処理は、MIDI Port Prefix（Meta 0x21）を出力し、その後MIDI Channel Prefix（Meta 0x20）を出力する。続いて `MTS->midChn` を更新する。
- `RUN_NOTE` の構造体は `midChn`、`note`、`velOff`、`remLen` を保持し、MIDI port番号を保持するfieldはない。
- `CheckRunningNotes` は期限到来時、保存済み `midChn` を使ってNote Offまたはvelocity-zero Note OnをMIDI byte列へ直接書き込む。ここではMIDI Port Prefixを再出力しない。
- `WriteMetaEvent` はイベントを書き込む前に `WriteMidiDelay` を呼ぶ。`WriteMidiDelay` は設定済み `MidiDelayCallback`（`MidiDelayHandler`）を呼び、callback内で `CheckRunningNotes` が実行される。
- したがってE6で新しいPort Prefixを出力する直前に期限が到来するNote Offは、callbackによってE6の新しいPrefixより先に出力される。一方、E6の後に別イベントのdelay callbackで出力されるNote Offは、その時点でtrackに設定されているPort Prefixの影響を受ける。
- Note Offはchannelについては発音時channelを保持するが、portについては発音時portを個別保持していない。

**具体的な含意（ソース構造からの条件付き推論）**
- Port AでNote Onを出し、そのノートが継続中にE6でPort Bへ切り替え、その後Port BのPrefixが有効な状態でrunning Note Offが出力される場合、Note Offのstatus byteは保存channelを使う一方、MIDI Port PrefixはPort Bのままである可能性が高い。
- これはNote Offを発音時Port Aへ戻す処理が `RUN_NOTE` helperに存在しないためである。
- ただし、実際の出力MIDIを生成してparserで確認したわけではない。E6後にNote Offを発生させる具体的RCP fixtureで、出力SMFのMeta 0x21とNote Offの並びを検査する必要がある。したがって現段階では「異なるportへ誤出力する可能性のある構造」とし、実サンプルでの発生を断定しない。

**S-MUとの比較**
- S-MUはNote On時のroute.channel/route.port/route.enabledをNote Offへ引き継ぐ設計であり、E6後のNote Offを発音時routeへ戻すための情報をイベント側に保持する。
- ValleyBellはRUN_NOTE内にchannelのみ保持し、portはtrack上のMIDI Port Prefix状態に依存する。
- この差は単なる関数名・配列とvectorの違いではなく、Note Offの出力先を復元するための状態情報の違いである。
- 今回の差分はS-MU側のroute固定設計の根拠になるが、コードコピー/翻案の有無を直接証明するものではない。むしろ両者の内部表現・出力モデルが異なることを示す比較材料である。

### 16. 次の検証対象

- ValleyBell converterを実行可能な環境で、Port A Note On → E6 Port B → Note Off expiryの最小RCP fixtureを作り、出力SMFのMeta 0x21、Meta 0x20、Note Offをbyte-levelで検査する。
- E6とNote Off expiryが同一tickの場合、およびE6後の次のcontroller/program changeでexpiryする場合を分ける。
- S-MUの同等fixtureの期待出力と比較する。現時点ではS-MU側の既存route固定fixture合格記録を確認済みだが、ValleyBell出力との直接比較は未実施。


### 17. S-MU RCP2同一tick Note Off / Controller順序のfixture精査

最新branchの `src/verify.cpp` と `tests/verify.txt` を再取得し、既存fixtureの入力レコードと期待timelineを確認した。

**確認できたfixture A：Note Off → CC → 次のNote On**
- 入力：Note 60（p0 delay 10、duration 10）、CC7（delay 0）、Note 61（delay 1、duration 2）、FE。
- 期待timeline：Note 60 On at tick 0、Note 60 Off at tick 10、CC7 at tick 10、Note 61 On at tick 10、Note 61 Off at tick 12。
- よって、このfixtureでは同一tick 10にNote OffがCCより先、次のNote Onより先に並ぶ。

**確認できたfixture B：Note Off → CC7 → CC32**
- 入力：Note 60（delay 10、duration 10）、CC7（delay 0）、CC32（delay 0）、FE。
- 期待timeline：Note 60 On at tick 0、Note Off at tick 10、CC7 at tick 10、CC32 at tick 10。
- このfixtureもNote Offが2つのcontrollerより先に並ぶ。

**既存テスト記録**
- `tests/verify.txt` には「RCP2 同一tick明示的 Note Off順序: CCの後にNote Off 合」と記載された別ケースもある。
- 同ファイルには「RCP2 トラック MIDI 割当: ... Note Off 発音時ルート維持 合」「RCP2 E6 Note Off 回帰: ... Note Off 発音時ポート維持 合」と記録されている。
- 今回は既存ソースと記録を読んだものであり、この場でCIを再実行した結果ではない。

**重要な解釈**
- S-MUの `expand_note_gates` はNote Offをtimelineへ追加し、stable sortで同tickの元の相対順序を保持する。固定priorityによる全イベントの一律並べ替えは行わない。
- したがってfixture A/BのNote Off先行は、その入力とNote Off挿入位置に対する結果であり、「Note Offは常にcontrollerより先」という一般規則ではない。
- 既存の別fixtureがCC→Note Offを検査しているため、S-MUは同tick順序を入力構造・gate生成位置に応じて扱う設計と理解するのが適切。
- ValleyBell側との正確な比較には、同一のRCPレコード列を両converterへ与え、出力SMFをbyte-levelで比較する必要がある。現段階で同tick全パターンの一致/不一致を断定しない。

### 18. E6 / Note Gate比較の現在地と未解決点

- ValleyBellではE6のMeta 0x21/0x20出力前に `WriteMetaEvent` が `WriteMidiDelay` を通じてdelay callbackを実行する。期限がそのdelay内に来たNote Offは新Prefix出力前に処理される。
- E6後に残存Note Offが出力される場合、RUN_NOTEにはportが保存されていないため、SMFの現在のMIDI Port Prefix状態に依存する。発音時portへ復帰する処理は確認できない。
- S-MU側はNote On時のrouteをNote Offへ引き継ぐ回帰fixtureを持ち、`tests/verify.txt` に合格記録がある。
- ただし、両者へ同一入力を与えた出力SMFの直接比較はまだ未実施。ValleyBell側のport誤出力を実証済み不具合として扱わず、構造上のリスクとして記録する。


### 19. 同一tick Note Off順序に関する追加fixture確認と前節の補足

`src/verify.cpp` の `check_rcp_document_timeline` 内にある明示的Note Off fixtureを確認した。

**明示的Note Off fixture**
- 入力：Note 60（delay 5、duration 10）、CC（delay 0、controller 11/value 127）、明示的Note Off（delay 0）、FE。
- 期待timeline：Note On at tick 0、CC at tick 5、Note Off at tick 5。
- テスト名は「RCP2 明示的 Note Off 同tick順序: CC の後に Note Off」。
- これは、前節17で確認したNote Gate生成Note Offのfixture（Note Off → CC → 次のNote On、およびNote Off → CC7 → CC32）とは異なる順序である。

**解釈の精密化**
- Note Gate生成Note Offは、`expand_note_gates` がNote On処理時にNote Offイベントをtimelineへ挿入する。その後stable sortはtickだけを比較するため、同tickでは挿入時点の相対順序が保持される。
- 明示的Note Offはsource eventとしてtimelineへ追加されるため、同tickのCCとの順序は入力record順序を反映する。
- よって、S-MUの同一tick順序は「Note Offを常に優先」でも「CCを常に優先」でもない。Note Gate生成時の挿入位置とsource event順序の両方が結果を決める。
- 前節17の「Note Off先行fixture」と今回の「CC先行fixture」は矛盾ではなく、イベント生成経路の違いを示す。

**ライセンス調査上の意味**
- この順序モデルはS-MUの具体的なtimeline構築・stable sortの設計に関する観察であり、ValleyBellのdelay callback方式と同一の実装構造ではない。
- ただし、同じtickでの最終SMF出力がValleyBellと一致するかどうかは、同一入力の変換出力を比較するまで未確定。
- 既存 `tests/verify.txt` の合格記録は参照したが、この調査中にCIを再実行したものではない。


### 20. ValleyBellの明示的Note Off相当レコードとdelay callback順序の追加確認

ValleyBell `rcp2mid.c` のtrack event loopを再確認し、RCP note record（`cmdType < 0x80`）の処理順を追跡した。

**確認できた処理順**
1. note recordの処理に入ると、まず `CheckRunningNotes(fInf, &MTS->curDly, ...)` を呼ぶ。
2. 同じpitchのrunning noteがあれば、`RunNotes[curRN].remLen = MTS->curDly + cmdDurat` として残り長を更新する。
3. duration 0の同pitch recordでは、新しいNote Onは出さず、既存running noteの残り長を現在位置まで短縮する。
4. event loop末尾で `MTS->curDly += cmdP0Delay` を行う。
5. 次のMIDI出力関数が `WriteMidiDelay` を呼ぶと、delay callback内で期限到来Note Offが出力される。track終端でも `FlushRunningNotes` が残存ノートを処理する。

**明示的Note Off fixtureとの対応**
- S-MUの明示的Note Off fixtureは、Note On後にCC、同tickの明示的Note Offを置き、CC→Note Offを期待する。
- ValleyBellでは同pitch・duration 0のRCP note recordがrunning noteの残り長を0へ更新するが、Note Offの実際のMIDI byte出力は後続のdelay callback/flushで行われる。
- そのため、RCP recordの順序、`WriteEvent` がdelayを消費するタイミング、次のrecordの有無によって、明示的Note Off相当イベントとCCのSMF上の順序が決まる。
- 「RCP note duration 0 recordを見た瞬間にNote Off byteを直接書く」という実装ではない。

**E6 / portとの関連**
- E6はMeta 0x21/0x20の出力に `WriteMetaEvent` を使い、同関数は出力前に `WriteMidiDelay` を実行する。
- よってE6 recordより前に消費されるdelay中に期限到来したNote Offは、新Port Prefixより前に出る。
- E6を通過した後に期限到来するNote Offは、RUN_NOTEにport情報がないため、新しいPort Prefix状態の影響を受ける構造である。
- ただし、この動作を実際のValleyBell変換SMFで確認したわけではない。port切替fixtureのbyte-level出力検証は未完了。

**比較上の結論**
- S-MUのNote Offはabsolute-tick timeline上のeventとして挿入される。ValleyBellはrunning-note残り長とdelay callbackで出力時点を決める。
- 明示的Note OffのCCとの順序も、両実装では異なる内部処理段階を経る。単純なイベント優先順位の比較ではなく、同一RCP入力を使った出力SMF比較が必要。
- この追加確認は実装構造の相違を示すが、コード由来の法的結論を単独で確定するものではない。


### 21. ValleyBell RCP converterの公開説明・ライセンス・ビルド構成の確認

ValleyBell/MidiConvertersの公開README、LICENSE、RCP converter関連ソースを確認した。

**ライセンス**
- リポジトリ直下の `LICENSE` はGNU General Public License version 2（GPL-2.0）の本文。
- 今回確認した `rcp2mid.c`、`midi_funcs.h`、`midi_utils.h` の先頭には個別の別ライセンス表記は見つからなかった。
- したがって、公開リポジトリのLICENSEを踏まえ、これらのソースを比較対象として扱う際はGPL-2.0のコードとして慎重に扱う。
- これはS-MU側のコードがGPL派生物であることを意味しない。ライセンスの適用範囲・由来は、実際のコピー/翻案の有無と各ファイルの履歴を別途確認する必要がある。

**作者自身によるRCP readerの説明**
- READMEの `rcp2mid` 節は、RecomposerファイルをMIDIへ変換するツールと説明している。
- 同節は、作者がLinux用custom MIDI player向けにRCP readerを書いたこと、kuma4649のMDPlayerを一部参考にしたこと、RCP形式を独自にreverse-engineerしたことを説明している。
- READMEは、作者がテストしたRCP/G36ファイルは変換できたと述べる一方、R38/G18は未確認としている。
- `rcp2mid.c` 冒頭には「Written by Valley Bell」「based on FMP -> Midi Converter」「rcm2smfをexotic commandsのreferenceとして謝辞」というコメントがある。
- つまりValleyBell自身の公開説明でも、RCP reader全体の開発背景と、特定コマンドの参考資料は区別されている。ValleyBellのコードを形式仕様そのものと同一視したり、全実装が単一の由来だと扱ったりしない。

**ビルド可能性の調査**
- 公開treeには `rcp2mid.c`、`midi_funcs.h`、`midi_utils.h`、`stdtype.h` が存在する。
- 今回取得したtreeでは、これらを対象にしたMakefile、CMakeLists.txt、Visual Studio project、専用GitHub Actions workflowは確認できなかった。
- READMEのRCP節にも、`rcp2mid` の具体的なコンパイルコマンドや実行例は見当たらなかった。
- したがってソースと必要なheaderの所在は確認できたが、今回の調査ではconverterを実際にビルド・実行していない。実行SMFのbyte-level比較は未実施のままである。
- 次段階では、ソースのmain/引数処理・OS依存箇所を確認し、最小限の一時ビルド手順を組めるか検討する。公開プロジェクトへビルド用変更を加えることはしない。

**ライセンス調査上の意味**
- ValleyBellのRCP実装がGPL-2.0の公開リポジトリに置かれていることは確認できた。
- 同時に、作者はRCP readerの背景としてMDPlayer参照と形式reverse engineeringを説明し、特定のexotic commandについてはrcm2smfをreferenceとして謝辞している。
- これらはValleyBell側の由来説明であり、S-MU共同実装の由来を直接証明するものではない。
- S-MU側では、どの仕様・参考実装・挙動を見て、どのコードを独自に記述したかを機能単位で記録する方針を維持する。


### 22. ValleyBell converterのCLI・実行条件と実サンプル検証の準備

`rcp2mid.c` の `main`、file type判定、ファイルI/Oを追加確認した。

**CLI仕様（ソース上の確認）**
- Usageは `rcp2mid.exe [options] input.bin output.mid`。
- RCP/R36/G36を入力として扱う説明がUsageにある。
- RCP2 magicは `RCM-PC98V2.0(C)COME ON MUSIC\r\n`、RCP3 magicは `COME ON MUSIC RECOMPOSER RCP3.0` で判定する。
- オプションは `-Loops n`、`-NoLpExt`、`-WtLoop`、`-KeepDummyCh`。
- 入出力は標準Cの `fopen/fread/fwrite` を使用し、path separatorとして `/` と `\\` の両方を扱う。
- MSVC以外では `strcasecmp` を `stricmp` として使う。ソース内のINLINE定義にもGNUC対応分岐がある。
- 入力ファイルは `ReadFileData` 内で1 MiBを上限として読み込む。今回候補にしているG36サンプルはいずれもこの上限未満。

**ビルドについての評価**
- ソース上はWindows専用APIに強く依存する構造ではなく、GCC系環境でビルド可能である可能性がある。
- ただし、実際のコンパイル・リンクはまだ実行していない。警告や追加依存関係の有無を含めて「Linuxでビルド成功」とは扱わない。
- 前節21の「ビルド手順がREADME/treeにない」という確認は維持する。今回、CLIとOS依存箇所を把握したため、次は一時的なソース取得・GCCビルド・Usage起動を実証できるか検討する。

**実サンプル検証の候補**
- private-data repositoryには85SO018A、EVA3_22D、SAKURA、TAKARAJIのG36本体と、ValleyBell変換済みMIDIがある。
- 既存の変換済みMIDIが保存されているため、同一バイナリを再変換できれば既存結果との再現性も比較できる。
- ただし、これらの実サンプルはE6 Port A→Port B→Note Off expiryの最小fixtureではない。まずconverterの実行環境を確立するための実データ候補であり、E6挙動の証明には別途制御したfixtureが必要。


### 23. ValleyBell E6 route changeとNote Off expiryの再確認（静的ソース比較）

2026-12-19に、前節22で確認したCLI/実行条件に続き、ValleyBellのE6処理、MIDI Port Prefix、Note Gate callbackと、S-MUのroute固定処理を再確認した。

**ValleyBell側の確認**
- `rcp2mid.c` のE6処理は、`cmdP1`を1減算した後、bit 7でdummy routeを判定する。
- 通常routeでは `midiDev = cmdP1 >> 4`、`midChn = cmdP1 & 0x0F` とし、Meta 0x21（MIDI Port Prefix）を出力した後にMeta 0x20（MIDI Channel Prefix）を出力する。
- E6処理は `MTS->midChn` も更新する。
- `RUN_NOTE` のNote Off情報には発音時のMIDI channelが保存されるが、MIDI portは保存されない。
- Note Off expiryは `MidiDelayHandler` → `CheckRunningNotes` を通じて処理される。`CheckRunningNotes` は期限到来時にNote Off bytesを直接出力し、その時点でのdelayを消費する。
- `WriteMetaEvent` は出力前に `WriteMidiDelay` を呼ぶため、E6のPort/Channel Prefixを出力する前に、すでに期限到来しているNote Offは先に出力される。
- 一方、E6後に期限到来するNote Offは、RUN_NOTEにport情報を持たず、Note Off出力時に新しいMIDI Port Prefixが有効になっている可能性がある。したがって、Note On時のportとNote Off時のportが異なる可能性はソース構造上残る。
- ただし、これは静的ソースから導いた検証対象であり、実際の変換SMFのbyte列で確認した事実ではない。MIDI Port Prefixの有効範囲を含む最終確認には、制御したRCP入力と出力SMFの解析が必要。

**S-MU側の確認**
- S-MUはtimeline生成時にE6を独立したroute_changeとして保持する。
- Note Gate展開前にNote Onごとのactive routeを確定し、Note Gateが生成するNote Offにもrouteとroute_fixedを引き継ぐ。
- MIDI event出力時、route_fixedなNote Offはactive mappingではなくNote On時に固定したchannel/port/enabledを使用する。
- したがってS-MUの設計は、後続E6によって先行Note OnのNote Offが別portへ移ることを避ける構造になっている。
- `verify.cpp` にはE6 route切替、dummy route、Note Off発音時route維持のfixtureが存在する。ただし、今回これらのCI/実行結果を新たに取得したわけではなく、ソース上のfixtureと既存記録を確認したもの。

**比較上の評価**
- 両者は「Note OffをNote On時のchannelへ戻す」点では共通するが、ValleyBellはrunning-note stateにchannelを保持し、S-MUはroute全体をNote On/Off eventへ保持する。
- Portの保持方法は異なる。ValleyBellはMIDI Port Prefixというtrack上の状態に依存し、S-MUはNote Off event自身にportを保持する。
- この差は実装構造上の相違を示すが、これだけでコードの独立性やライセンス適合を確定するものではない。
- ValleyBellの該当箇所からS-MUのroute_fixed実装が直接コピーされたと判断できる一致は今回確認していない。

**ビルド・実行検証の状態**
- `rcp2mid.c` は `stdtype.h`、`midi_funcs.h`、`midi_utils.h` をincludeし、確認した範囲ではOS固有APIへの依存は見当たらない。GCC系でのビルド可能性は引き続きある。
- しかし今回も実コンパイル・実行およびSMF生成は行えていない。よってE6のport切替リスクは未検証のままであり、「ValleyBellのNote Offが実際にPort Bへ出る」と断定しない。
- 次段階は、実行環境でValleyBell converterをビルドし、Port AでNote On→E6でPort Bへ変更→元Noteのexpiryという最小fixtureを変換し、SMFのMeta 0x21/0x20とNote Offの順序・port解釈をbyte-levelで確認すること。

**ライセンス調査上の意味**
- 今回の追加確認はE6/Note Gateの動作差を明確化するもので、GPLコードのコピー・翻案を示す新たな証拠ではない。
- ValleyBellのGPL-2.0コードを比較対象として慎重に扱う方針を維持する。
- この節単独でBSD 3-Clause表記の変更が必要とも、問題がないとも確定しない。


### 24. ValleyBell Note Gate expiryと同tick Controller / 明示的Note Offの順序比較

2026-12-19に、ValleyBellのRCP record処理、MIDI delay callback、running-note expiry、およびS-MUの同tick順序fixtureを再確認した。

**ValleyBellのNote Gate生成Note Off**
- RCP note record（`cmdType < 0x80`）の処理前に `CheckRunningNotes(fInf, &MTS->curDly, ...)` を呼び、現在までに期限到来したNote Offを先に出力する。
- 通常のMIDI channel eventは `WriteEvent` → `WriteEventOpt` → `WriteMidiDelay` を通る。`WriteMidiDelay` は登録された `MidiDelayCallback` を呼び、callbackの `MidiDelayHandler` が `CheckRunningNotes` を実行する。
- `CheckRunningNotes` は、Note Off期限が現在のdelay内に到達していればdelayを期限まで進め、Note Off bytesを直接出力してから残りdelayを処理する。
- したがって、Note Gateの終了tickと次のController出力tickが一致する場合、Controllerの `WriteEvent` がdelayを消費する前にNote Off expiryが処理される。Note OffがControllerより先に出る構造である。
- 同tickに次のNote Onが来る場合も、note record処理の先頭で `CheckRunningNotes` を呼ぶため、期限到来済みNote Offが新しいNote Onより先に処理される。

**ValleyBellの明示的Note Off相当レコード**
- RCPのNote recordでduration=0の場合、独立した即時Note Off MIDI eventをその場で直接書くわけではない。
- 既存running noteと同じpitchなら、`RunNotes[curRN].remLen = MTS->curDly + cmdDurat` として既存Noteの終了時刻を現在位置へ短縮し、新しいNote Onは出さない。
- このduration=0 record自体は `WriteEvent` を呼ばない。そのため、その直前に同tickのControllerが出力済みなら、Controllerが先、短縮されたNote Offは後続のdelay消費またはtrack終端処理で出力され得る。
- `FlushRunningNotes` は残存noteの期限までdelayを設定してから `CheckRunningNotes` を呼ぶ。従って、明示的Note Off相当recordは、Note Gate expiryと同じタイミング・出力経路とは限らない。

**S-MUの同tick fixtureと実装**
- `expand_note_gates` はNote Onの直後にNote Offをtimelineへ挿入し、tickのみを比較する `std::stable_sort` で同tickの相対順序を維持する。
- 現行コードには同tickイベントをNote Off優先に再ソートする処理はない。コメントも「固定的なNote Off-before-controller priorityはreference converterと一致しない」と明記し、source timelineのstable orderを維持している。
- 既存fixtureでは、Note Onの後にControllerが続き、Note Gate終了tickがController tickと一致するケースをNote Off→CC→次のNote On、およびNote Off→CC7→CC32として検査している。Note Offが先になるのは、この入力順とNote Off挿入位置・stable sortの結果であり、全イベントに適用する絶対的優先順位ではない。
- 別の明示的Note Off fixtureは、Note On→CC→duration=0 Note recordの入力でCC→Note Offを期待する。これはNote Gate生成Note Offとは別の経路であり、fixture同士は矛盾しない。

**比較上の評価**
- Note Gate終了tickとController tickが一致する場合、ValleyBellのdelay callbackはController出力前に期限到来Note Offを処理する。S-MUの該当fixtureもNote Off→Controllerとなる。
- duration=0の明示的Note Off相当recordでは、ValleyBellはrunning-note期限を短縮する方式、S-MUはtimeline上のNote Off eventとして扱う。Controllerとの順序はsource record順と出力タイミングに依存し、両者の実SMF出力を同一入力で確認する必要がある。
- したがって「ValleyBellは常にNote OffをControllerより先に出す」「S-MUも常にNote Offを先にする」という一般化は不正確。Note Gate expiryとduration=0 recordを分けて扱う。
- 今回確認した処理構造・意味論の一致はRCPのNote Gate機能に関するもの。ValleyBell関数本体やデータ構造をS-MUへ逐語移植した証拠は確認していない。意味論の類似だけでコードコピー・翻案やライセンス適合を確定しない。

**未実施事項**
- ValleyBell converterの実ビルド・実行、および同一RCP入力から生成したSMFのbyte-level比較はまだ実施できていない。
- 次段階では、Note Gate expiryとduration=0 recordをそれぞれ含む最小RCP入力を用意し、ValleyBellとS-MUの出力イベント順序を比較する。実行できるまでは静的ソース比較として扱う。


### 25. RCP2 0x98 SysExテンプレート置換とValleyBell実装の比較（静的ソース比較）

2026-12-19に、RCP2の0x98 SysEx送信について、ValleyBell rcp2mid.c とS-MU src/rcp.cpp の継続レコード読取、テンプレート置換、チェックサム、終端処理を比較した。

**ValleyBell側で確認した処理**
- 0x98では GetMultiCmdDataSize / ReadMultiCmdData を使い、後続のRCP2 F7継続レコードから各2 byte（p1/p2）を連結してSysExテンプレート列を得る。
- 取得した列を ProcessRcpSysEx に渡し、0x80をcommand p1、0x81をcommand p2、0x82を現在MIDI channelに置換する。
- 0x83はチェックサム累積値を0に初期化し、0x84は (0x100 - chkSum) & 0x7F に置換する。
- 0xF7に到達するとSysEx終端byteを書き、処理を終了する。
- その他の未知のhigh-bit値は警告を出し、MIDIデータbyteとしては出力しない。
- 0x98の変換後は WriteLongEvent(..., 0xF0, ...) でSysEx eventを出力する。

**S-MU側で確認した処理**
- src/rcp.cpp の0x98処理は、expanded sequence上で後続0xF7 recordを連結し、各recordのp1/p2をpayloadへ追加する。
- 末尾に連続する0xF7 paddingを取り除いた後、F0を付けてテンプレートを走査する。
- 0x80/0x81/0x82の置換対象はValleyBellと同じくcommand p1/command p2/current MIDI channel。
- 0x83で累積checksumを0に戻し、0x84を (0x80 - checksum) & 0x7F として出力する。
- checksumは追加byteごとに7 bit maskされる。ValleyBell側の8 bit累積後の最終7 bit maskと、checksum値の7 bit結果は同値となる。
- 0xF7に到達するとF7を出して走査を終了し、テンプレート中に終端がなければ最後にF7を補う。
- 未知のhigh-bit値はスキップし、MIDIデータbyteとして出力しない。これはValleyBellの0x98処理にある警告付きskipと結果上対応するが、警告の扱いは異なる。

**一致点と相違点**
- 置換コード0x80～0x84の意味、checksumの7 bit結果、0xF7終端という動作は一致する。
- これらはRCP SysExテンプレート仕様を実現するための短い規則であり、意味・定数の一致だけではコードコピーや翻案を示さない。
- データ取得は、ValleyBellが GetMultiCmdDataSize / ReadMultiCmdData と可変長bufferを使用する一方、S-MUはexpanded sequenceのrecordを順に走査してvectorへ連結する。
- 変換もValleyBellは独立関数 ProcessRcpSysEx、S-MUはtimeline生成処理内のlambdaとvectorで行う。今回見た範囲では、同一の関数構造・データ構造を移植した形跡は確認できない。
- 0x84の式表記は異なるが、7 bit結果としては同値であり、機能差を示すものではない。
- S-MUは0x98処理前に末尾F7 paddingを除去し、最後に終端を補う。ValleyBellは列を走査して最初のF7で終了する。通常の終端・padding列では同じ最終SysExになり得るが、全ての異常テンプレートでbyte-for-byte同一とまでは確認していない。

**User SysEx（0x90～0x97）に関する注意**
- S-MUはヘッダー内User SysEx slotを同じ置換規則で処理するが、未知の置換コードがあればエラーとして当該変換を中止する。
- ValleyBellの ProcessRcpSysEx は未知high-bit値を警告してskipする構造である。
- したがって、0x98の未知コード処理と、User SysEx slotの未知コード処理を同一視しない。User SysExの異常テンプレートに対する挙動差は残る。
- この差はエラー処理方針の相違であり、それ自体はコードの由来を示さない。

**ライセンス調査上の評価**
- 0x98の置換コード・checksum・終端の意味論は共通するが、これはフォーマット仕様に直接結び付く処理である。
- 今回の比較で、ValleyBellのGPL-2.0ソースからS-MUへ関数本体や独自データ構造を逐語移植したと判断できる証拠は確認していない。
- ただし、今回の静的比較だけで独立開発やBSD 3-Clause適合を法的に確定することもできない。既存の出典コメントと調査記録を維持し、ライセンス適合の最終判断は別途行う。
- 実サンプルまたは制御fixtureを両converterで変換したbyte-level比較は未実施。今回の結論はソース構造と式の静的比較に限る。


### 26. RCP2 User SysExヘッダーslot読取と末尾F7 trimmingの比較

2026-12-19に、RCP2固定ヘッダー内のUser SysEx 8 slot（0x90～0x97）について、slot配置、名前領域、テンプレート領域、末尾F7 paddingの扱いをValleyBellとS-MUで比較した。

**ヘッダー配置**
- S-MU `src/rcp.cpp` はUser SysEx領域の開始を0x406、slotサイズを0x30、name/dataを各0x18 byteとして定義している。
- 8 slotの各slotは0x18 byteのnameに続き0x18 byteのtemplate dataを持つ。S-MUは固定ヘッダー全体の最低サイズ0x586を確認してからslotを読み取る。
- ValleyBell `rcp2mid.c` は8要素の `USER_SYX_DATA` 配列を持ち、RCPヘッダー処理中に各slotについて `ReadRcpStr(..., 0x18, ...)` で名前を読み、続く0x18 byteをtemplate dataとして参照する。名前読み取り後にdata pointerを設定し、次のslotへ0x18 byte進む。
- したがって、8 slot・name 0x18・data 0x18という配置は一致する。これはRCP2固定ヘッダー形式に由来する一致であり、コード移植を示すものではない。

**末尾F7 trimmingの実装差**
- ValleyBellは `GetTrimmedLength(0x18, data, 0xF7, 0x01)` を使う。関数は末尾のF7列を走査して除き、`leaveLast` が有効で元データにF7があれば、そのうち最後の1 byteを長さに含め直す。
- その後 `ProcessRcpSysEx` は先頭から走査し、最初のF7を出力して即時returnする。User SysEx出力側にも、処理結果の末尾がF7でなければF7を追加する保険処理がある。
- S-MUはslot読取時に末尾のF7を全て除去してvectorへ格納し、User SysEx送信時にテンプレート内のF7で終端する。テンプレート中に終端がなければ最後にF7を追加する。
- つまり、ValleyBellは末尾F7を最大1 byte残して後段のprocessorに終端させる方式、S-MUは末尾F7列を全て除去して後段で終端を補う方式である。

**通常データと境界ケースの評価**
- 末尾にF7が1 byteある場合、ValleyBellはその1 byteを残しprocessorがそこで終了する。S-MUはそれを除去しprocessor後段でF7を補う。出力されるSysEx終端は同じになる。
- 末尾にF7が複数ある場合、ValleyBellは末尾列の最後の1 byteだけをprocessor入力に残し、S-MUは全て除去してから終端を補う。いずれも通常は終端F7を1 byteだけ出力する。
- テンプレート途中にF7がある場合、ValleyBellのprocessorは最初のF7でreturnし、S-MUも走査中に最初のF7を出してbreakする。後続byteは出力しない点で対応する。
- 全24 byteがF7の場合、ValleyBellはtrim後に1 byteを残しprocessorがF7を返すが、呼出側はSysEx長が1 byteなのでMIDI SysExとして書かず空User SysEx警告を出す。S-MUはslot dataが空となり出力を作らない。少なくともMIDI SysEx eventを生成しない点では一致するが、診断メッセージは異なる。
- 24 byte全てにF7がなくても、S-MUは24 byteを保持して終端F7を追加する。ValleyBellは24 byteをprocessorへ渡し、終端がなければprocessorは24 byteを返す。User SysEx呼出側がF7を追加する。通常の有効データについては同じ長さのデータ部と終端を生成する構造である。

**ライセンス調査上の評価と留保**
- ヘッダーslotの位置・サイズ、F7 paddingの意味はファイル形式上の情報である。
- trimmingの実装は異なり、ValleyBellはleaveLast付き汎用trim関数、S-MUはslot読取時のwhile loopと送信時の終端補完を使用する。今回の比較ではValleyBell関数の移植を示す一致は確認していない。
- 通常ケースの出力動作が対応することは、コードの由来やBSD 3-Clause適合を確定する根拠にはならない。
- RCPFormat.txt原文との逐語照合、および実ファイルを用いた両converterのbyte-level比較は未実施。今回の確認は両ソースの静的比較に限る。



### 27. RCP2 User SysEx（90..97）置換コード0x80..0x84の境界挙動

#### 比較対象と取得状態

- S-MU2000: `src/rcp.cpp`、branch `feature/rcp2-parser-skeleton`、取得時blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。
- ValleyBell: `rcp2mid.c`、branch `master`、取得時blob SHA `09f84edd986cbb9765230d63e54af1906a79ade7`。
- ValleyBellの仕様資料: `RCPFormat.txt`、branch `master`、取得時blob SHA `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`。
- 今回はソースコードの静的比較。実コンバーターをビルドして同一入力のMIDI出力を比較したものではない。

#### 仕様資料で確認できること

- RCPFormat.txtは90..97をヘッダーに定義されたUser SysExの送信コマンドとし、98と同じ前処理規則を使うと説明している。
- 置換コードは、0x80=p1、0x81=p2、0x82=現在のMIDIチャンネル番号、0x83=Roland checksum初期化、0x84=Roland checksum挿入。
- 0x82のチャンネル値はポート番号を含まない。
- User SysExのヘッダーテンプレートは18h byteで、先頭F0を含まず、末尾側はF7でpaddingされる。
- 資料はp1/p2を「data bytes」と記載するが、今回確認した該当箇所には、90..97のp1/p2が7-bit外の場合のエラー方針までは明記されていない。

#### 置換・checksum処理の比較

ValleyBellのProcessRcpSysEx:
- checksumを0で初期化する。
- 0x80/0x81/0x82はそれぞれp1/p2/current MIDI channelに置換する。
- 0x83はchecksumを0に戻し、SysEx出力には何も追加しない。
- 0x84は`(0x100 - chkSum) & 0x7F`を出力データにする。
- 通常データおよび置換後の値が7-bit値の場合に出力し、その出力値をchecksumへ加算する。
- 置換後の値が0x80以上の場合は、最終的な7-bit判定で出力されず、checksumにも加算されない。
- F7は出力して処理を終了する。

S-MU2000の90..97 User SysEx:
- checksumを0で初期化する。
- 0x80/0x81/0x82はp1/p2/current MIDI channelに置換する。
- 0x83はchecksumを0に戻し、出力データには追加しない。
- 0x84は`(0x100 - checksum) & 0x7F`を出力し、通常データと同じappend処理でchecksumにも加算する。
- 通常データは7-bit値だけを出力する。
- 0xF7は出力して終了する。テンプレート内にF7がなければ最後にF7を追加する。
- 0x80..0x84、F7以外の未知のhigh-bit値はエラーとして変換を中止する。
- さらに、90..97コマンドのp1またはp2が0x7Fを超える場合、テンプレート処理より前にエラーとして変換を中止する。

#### checksum式の等価性

- ValleyBellは8-bitのUINT8 checksumへ加算し、0x84で`(0x100 - sum) & 0x7F`を出力する。
- S-MU2000の90..97も8-bit値へ加算し、0x84で同じ式を使う。
- 各加算を7-bitで折り返す実装と8-bitで折り返す実装は、このchecksum出力の下位7-bitについて等価である。理由は最終結果が`(-sum) mod 128`だからである。
- 0x84で出力したchecksum値自体も次のchecksum状態へ加算される点は両者共通。したがって、checksum出力後にさらにデータが続く場合や、複数回0x84が現れる場合も、同じ入力値が7-bit範囲内なら算術的に同じ状態遷移になる。
- 0x83が途中に複数回現れた場合は、その都度checksumが0へ戻る。両実装の処理は一致する。
- 以上はコード式の算術比較であり、実MIDI出力の実行比較ではない。

#### 境界値・不正値での差

1. p1/p2が0x00..0x7Fの場合: 置換値は両実装で出力され、checksumへの加算も一致する。
2. p1/p2が0x80..0xFFの場合: ValleyBellは置換後の値を出力せずchecksumにも加えず続行する。一方S-MU2000は90..97コマンド全体をエラーにする。これは明確な動作差。
3. テンプレート中の未知high-bit値（例: 0xFF）: ValleyBellは警告してスキップ、S-MU2000はエラーとして変換を中止する。これは以前の比較で確認した差を、90..97経路について再確認したもの。
4. F7: 両者ともF7を終端として出力し、その後のテンプレートデータは処理しない。
5. F7がない場合: S-MU2000は最後にF7を追加する。ValleyBellの90..97呼び出し側も、処理結果の末尾がF7でなければ追加する。
6. テンプレートが空、または処理結果がF7だけの場合: ValleyBellはsyxLen > 1を条件にMIDIイベントを出し、それ以外はempty User SysEx警告。S-MU2000は空テンプレートを送信せず、F7だけの結果もsysex.size() > 1条件で出力しない。実質的にイベントを出さない点は一致するが、診断表示の詳細は異なる。

#### ライセンス・出自に関する評価

- 0x80..0x84の意味、checksum初期化、checksum挿入、7-bit SysExデータという共通点は、RCPFormat.txtに明記された形式仕様から説明できる。
- checksum式もRoland checksumの定義に沿う短い算術式であり、式が一致することだけでGPLコードのコピー・翻案を示すものではない。
- 一方、S-MU2000の処理はValleyBellのProcessRcpSysExと同じ置換規則・処理結果を参照している。既存コメント・開発経緯を含め、ValleyBellの具体的動作を参照した事実は隠さない。
- 今回の比較で、ProcessRcpSysEx関数本体をそのまま移植したと判断できる固有のコード構造の一致は確認していない。S-MU2000の90..97は専用ブロック内の処理であり、入力値検証・未知値の扱いも異なる。
- ただし、コード構造の相違や仕様資料の存在だけで法的独立性が確定するわけではない。BSD 3-Clauseのままで問題ないという最終判断も行わない。

#### 次の確認事項

- RCPFormat.txtの原文・版履歴をさらに確認し、p1/p2の7-bit制約が別の箇所で規定されていないか調べる。
- RCP2実サンプルの90..97コマンドについて、p1/p2が0x80以上となる実例の有無を調べる。実例がなければ、現時点の差は異常入力に対する方針差として扱う。
- S-MU2000の98経路にも同じp1/p2境界検査があるかを別途調査する。90..97の検査結果を98へ一般化しない。
- 0x83/0x84の連続・反復パターンを含む合成テストで、両実装の出力バイト列を実行比較する。



#### 27.7 E6 dummy route時の90..97検証順序（2026-12-22追加）

固定ValleyBell commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` の `rcp2mid.c` 930–965行では、90..97分岐の最初に `midiDev == 0xFF` を検査し、該当すればslot参照や `ProcessRcpSysEx` 呼出しより前にskipする。E6 handler（約1126–1142行）はdummy routeで `midiDev = 0xFF` にする。

S-MU2000現行 `src/rcp.cpp`（blob `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）は、90..97分岐でp1/p2の7-bit検査を行ってから `current_route_enabled` を確認する。従ってE6で出力無効となった後の90..97でp1/p2が0x80以上なら、ValleyBellはコマンドをskipするが、S-MUは範囲エラーで変換を中止する。有効なp1/p2なら両者ともSysExを出力しない。

これはE6後の無効route時における検証順序の互換性差であり、コードコピーの証拠ではない。通常のheader parseではslot長は0x18以下であるため、通常入力で意味のある差として確認できたのはp1/p2検査である。

### 28. RCP2 Channel Exclusive（0x98）p1/p2境界検査と90..97との差

#### 確認したコード

- S-MU2000 `src/rcp.cpp`の0x98処理は、F7 continuationを収集する前に、初期イベントのp1/p2が0x7Fを超えていないか検査し、範囲外なら変換を中止する。
- 90..97処理にも同じp1/p2検査がある。したがって、S-MU2000では両経路とも初期コマンド引数を7-bitに制限している。
- 0x98のテンプレート置換は0x80=p1、0x81=p2、0x82=current MIDI channel、0x83=checksum reset、0x84=checksum outputである。
- 0x98の未知high-bit値はS-MU2000ではスキップされる。90..97の未知high-bit値はエラーとなる。この差は、0x98と90..97を同じ置換規則として実装していても、エラー方針まで共通ではないことを示す。
- ValleyBellの0x98呼び出しはF7 continuationをReadMultiCmdDataで集めた後、同じProcessRcpSysExにp1/p2/current MIDI channelを渡す。ProcessRcpSysEx自体は置換後の値が7-bit外なら出力せずchecksumにも加えない。
- RCPFormat.txtはRCP2の98についてp1/p2をデータ値として扱い、F7イベントのp1/p2を継続データとして使用すると説明する。

#### 90..97との比較から分かったこと

1. S-MU2000のp1/p2 7-bit検査は90..97だけの個別仕様ではなく、0x98にも実装されている。
2. ValleyBellは共通ProcessRcpSysExで置換後のhigh-bit値を暗黙に出力対象外とする。S-MU2000はコマンド開始時点のp1/p2を明示的に検査し、範囲外をエラーにする。
3. よって、p1/p2が0x00..0x7Fなら置換値の出力とchecksum処理は同じ意味になる。0x80..0xFFならValleyBellは値を捨てて処理続行、S-MU2000は0x98/90..97ともコマンド全体を拒否する。
4. ただし0x98の継続データ自体は別扱いである。継続レコードから集めたpayload中の未知high-bit値はS-MU2000の0x98経路ではスキップされる。初期コマンドのp1/p2検査と、継続payloadの置換コード判定を混同しない。
5. 0x98はF7 continuationを必要とする一方、90..97は固定ヘッダーのUser SysEx slotを使う。データの供給元・連結方法は異なり、同一処理経路ではない。

#### ライセンス上の評価

- 0x98でも90..97でも置換コードの意味はRCPFormat.txtに明記されている。
- ValleyBellが共通helper ProcessRcpSysExを使うことに対し、S-MU2000は0x98と90..97のそれぞれの処理ブロック内で置換を実装している。今回確認した範囲では、ProcessRcpSysExの関数構造を移植したと判断できる一致は確認していない。
- ただし、同じ意味論・境界動作を参照した事実は残る。コード構造の差だけで法的独立性やBSD 3-Clauseの適法性を確定しない。

#### 次の確認事項

- RCP2サンプルで0x98初期イベントのp1/p2が7-bit外となる実例があるかを調べる。
- F7 continuationのp1/p2に0x80..0xFFが現れる場合、仕様上どの値が置換コードとして有効か、RCPFormat.txtと実サンプルを照合する。
- 0x98と90..97の両方について、初期p1/p2境界値、未知high-bit値、F7終端、checksum reset/outputを含む合成ケースの実出力比較を行う。




#### 28.1 0x98 caller codeの実装前提示とcontinuation処理構造（2026-12-22追加）

private-dataの会話アーカイブにある sed -n '840,1010p' /tmp/rcp2mid.c の貼付出力を再確認したところ、90..97 callerだけでなく、ValleyBell rcp2mid.cの0x98 caller（962–979行付近）も含まれていた。提示されていた処理は次のとおり。

1. GetMultiCmdDataSizeで後続F7 recordのデータbyte数を算出。
2. 必要なbufferを16-byte境界へround-upしてrealloc。
3. ReadMultiCmdDataで各F7 recordのp1/p2をbufferへ集め、入力位置を進める。
4. 収集後にmidiDev == 0xFFなら出力をskip。
5. ProcessRcpSysExへp1/p2/current MIDI channelを渡し、WriteLongEventでF0 SysExとして出力。

ただし、この840–1010行の貼付範囲にはGetMultiCmdDataSize（1671行付近）、ReadMultiCmdData（1695行付近）、ProcessRcpSysEx（1832行付近）の定義は含まれない。別の貼付出力（sed -n '1460,1680p'）にはGetMultiCmdDataSizeの宣言、ローカル変数、初期化、RCP2分岐、およびF7 recordを4 byte刻みで走査するfor文の先頭までが含まれていた。loop body、RCP3分岐、returnは含まれず、ReadMultiCmdData / ProcessRcpSysExの関数本体も確認できない。この会話区間はS-MUの0x98実装commit 52591cef7debbd183a3505c790ec058896fae363（2026-10-24 21:28:04 UTC）より前に位置するが、アーカイブに個別message timestampは残っていない。

実装構造は次のように異なる。

- ValleyBell: GetMultiCmdDataSizeとReadMultiCmdDataの2段階処理、動的txtBuffer、共通ProcessRcpSysEx helperを使う。
- S-MU: commit 52591cefでloop展開後のexpanded_sequenceから隣接F7 recordのp1/p2をvectorへ直接集め、同じtimeline処理内でinline展開する。二段階size/read、txtBuffer、ProcessRcpSysEx呼出しはない。
- S-MU commit b9a3e37e2a100f912eaeaa7c7eafa80a6de2af2bは0x98/F6とF7をloop展開時にowner単位で保持し、commit 1632352660a246bb4cb633b4daf970e8d0f1d7b4は孤立F7をloop展開前に除去した。sequence/vector方式に固有のloop境界対策である。

境界動作について、通常の末尾F7/F7 paddingはValleyBellが最初のF7で処理を終了し、S-MUが末尾F7をすべてtrimしてからF7を1個付加するため、最終的な終端byte数は一致する。一方、次の条件差がコード上で確認できる。

- 空またはF7だけのcontinuation: S-MUはtrim後payloadが空ならSysEx eventを出さない。ValleyBell callerは0x98で戻り値の長さを検査せずWriteLongEventへ渡すため、空ならlength 0、F7のみならlength 1の出力呼出しとなる。固定commit af54e536のmidi_funcs.h 142–155行にあるWriteLongEventはevent statusとdataLenを出力するため、空入力ではF0 + length 0、F7のみではF0 + length 1 + F7 byteをMIDI track bufferへ書く。
- F7が存在しないpayload: S-MUは最後にF7を補完する。ValleyBellの0x98 callerには90..97 callerと異なりF7補完がない。正常な0x98 templateでF7欠落が許容されるか、実サンプルに欠落例があるかは未確認。
- 初期p1/p2の範囲: S-MUはcontinuation収集前に7-bit検査する。ValleyBell callerに同じ事前検査はなく、ProcessRcpSysExはhigh-bit置換値を出力せずchecksumにも加えず続行する。section 28の既存評価を維持する。

**ライセンス評価:** 実装前の0x98 caller codeへの接触は確認済みとなり、0x98の来歴懸念は従来より具体化した。ただし、GetMultiCmdDataSizeの冒頭断片は会話内に提示されているものの、loop bodyを含む完全な関数本体は確認できず、ReadMultiCmdData / ProcessRcpSysExの関数本体も提示された記録は見つかっていない。この追加断片がS-MUの0x98実装commitより前か後かもtimestamp欠落により確定できない。S-MUのデータ構造・処理段階・loop境界対策は異なる。現時点で長い逐語的一致、helper本体の移植、著作権上保護される表現の複製・翻案は確認していない。GPL派生物ともclean-room独立とも法的に確定せず、BSD-3-Clauseのクリアランスは未解決のままとする。



補足: 固定ValleyBell commit af54e53696698c2f49f205fc9ed9068f1a82306d のmidi_funcs.h WriteLongEvent（142–155行）を追加確認した。length 0/1時の出力形式は上記のとおり。実サンプルDINA.RCPの唯一確認済み0x98は13件のF7 continuation（26 byte）を持ち、末尾F7 F7を除く24 byteがpayloadであるため、この空/F7-only境界差の実例ではない。length 0時にNULL data pointerを渡すmemcpyのC規格上の適否は未評価。



#### 28.2 GetMultiCmdDataSize冒頭断片の追加確認（2026-12-22）

会話「RCP対応コミット調査」（ID 6ac2fc8e-c784-83ee-8633-2e278cedd88e）の別の貼付出力 sed -n '1460,1680p' /tmp/rcp2mid.c は、GetMultiCmdDataSize定義の冒頭（rcp2mid.c 1671–1680行）を含む。見えているのは関数宣言、ローカル変数、MCMD_INI_INCLUDEに基づく初期化、RCP2分岐、F7 recordを4 byte strideで走査するfor文のheaderまでである。loop bodyや関数の残りは貼付範囲外。

ReadMultiCmdData（1695行付近）およびProcessRcpSysEx（1832行付近）の関数本体は、今回の会話アーカイブ全文検索では見つからなかった。GetMultiCmdDataSize冒頭断片がS-MUの0x98実装commit 52591cef（2026-10-24 21:28:04 UTC）より前か後かは、個別message timestampが保存されていないため未確定。従って、この断片を実装前の接触証拠としては数えず、時刻不明の追加source exposureとして扱う。



#### 28.3 DINA.RCPの0x98実レコード（2026-12-22追加）

private-dataの実ファイル DINA.RCP（blob 835eb433e953c8b30fc902c27d1dda740bf5aabc、137,650 bytes）をBase64で取得し、RCP2のtrack lengthと4-byte record境界に従って18 tracksを直接走査した。全tracksがFEで終わり、track列はfile sizeまで整合した。

- 0x98は全18 tracks中1件のみ。Track 0、record index 993、file offset 5430。
- owner record: 98 5E 00 00（p0=0x5E、p1/p2=0）。
- 直後に13件のF7 continuation recordが連続。各p0は0。
- continuation payloadは26 byte:
  41 10 42 12 40 01 10 00 00 00 06 00 03 06 00 02 00 00 02 00 03 00 02 17 F7 F7
- 次recordはindex 1007、offset 5486の95 60 00 00。F7 chainは次commandを越えない。

このpayloadには置換token 0x80..0x84も内部F7もない。末尾2 byteだけがF7/F7である。ValleyBellは13 continuationから26 byteを収集し、ProcessRcpSysExが最初のF7でreturnするため、出力payloadは24 literal bytes + F7の25 byte。S-MUは末尾F7を2 bytetrimし、24 literal bytesを処理してからF7を1 byte追加するため、同じ25 byteになる。両者の論理SysEx列は次のとおり（F0を含め26 byte）。

F0 41 10 42 12 40 01 10 00 00 00 06 00 03 06 00 02 00 00 02 00 03 00 02 17 F7

これは固定ValleyBellコードとS-MUコードから導いた期待結果であり、DINA専用の実MIDI出力ファイルを直接比較した結果ではない。

#### 28.4 sample-10 event dumpの対象ファイル訂正

sample-10 directoryのrcp2-event-dump.txtとrcp2-reference.midはDINA.RCP用ではない。rcp2-event-dump-info.txt（blob f32de82bdccc1ba8acf68206daf5bd39d55f02db）とrcp2-reference-midi-info.txt（blob b558d90f834f12afb935a4ac4a010ef70563d8ab）の双方がSelected sampleをBUTTFLY.RCPと明記する。event dumpの先頭行もBUTTFLY.RCP（86,078 bytes）である。

したがって、これらをDINAの0x98出力確認に使わない。DINAについて確認できるのはraw RCP recordとsample-10 reportのrecord chain記録であり、当該directoryにはDINA専用の実変換MIDIが見つかっていない。

#### 28.5 ValleyBell 0x98 continuation長のUINT16境界

固定ValleyBell commit a73c748960d57bd194fb64931ce07d2c1fa1bd01のrcp2mid.cでは、GetMultiCmdDataSizeのcmdCount、戻り値、およびReadMultiCmdData / ProcessRcpSysExの長さ・位置変数がUINT16である。RCP2ではF7 recordごとに2 byteを数えるため、32,768 continuation recordsでbyte count 65,536がUINT16へ折り返して0になる。32,768件以上では全continuationの長さを正確に表現できない。

この閾値はRCP2 track length fieldの理論範囲内にある。ValleyBell RcpTrk2MidTrkは下位2 bitを16/17 bit目へ移すため、最大track lengthは0x3FFFC。0x2C-byte track headerを除くsequenceは最大65,524 recordsで、0x98 ownerとFEを各1 record使ってもF7 continuationを最大65,522 records置ける。RCPFormat.txtの98 command説明にcontinuation byte数の明示的上限は見つからなかった。ただし、32,768件以上の実ファイルは今回確認していない。

S-MUの0x98 collectorはstd::vector<u8>を使い、loop-expanded record budgetは1,000,000。現行parser/timeline処理には同じUINT16 byte-length演算は見つからない。これは当該処理段階に同じ16-bit capが見つからないという比較であり、アプリケーション全体の最大MIDI SysEx長を保証するものではない。

#### 28.6 0x98 continuationのtrack boundary

ValleyBellのRcpTrk2MidTrk本体のイベントループはtrkEndPosを条件とするが、0x98 callerはGetMultiCmdDataSize / ReadMultiCmdDataにtrack endではなくfile-wide rcpLenを渡す。FEが欠落し、0x98後のtrack boundaryを越えた位置にF7 byteがある異常入力では、helperが次track領域をcontinuationとして読む可能性がある。

S-MUはtrack_lengthからsequence_sizeを切り出してparse_sequenceへ渡し、FEまでの4-byte recordsのみをsequenceに格納する。track外byteは0x98 collectorへ渡らず、FE欠落sequenceは拒否される。これはmalformed inputに限った境界方針の違いであり、正常なFE終端を持つDINA.RCPで発生した問題ではない。

**ライセンス評価:** DINA実例は、末尾F7の停止・trim処理でValleyBellとS-MUの出力目的が一致し、実装構造は異なることを示す。UINT16上限やtrack-boundary差も実装固有の処理構造・制約の違いであり、GPLコードコピーの証拠ではない。0x98 caller codeへの実装前接触という既存の来歴証拠は維持するが、直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。


### 29. 実RCP2サンプル報告書における90..97 User SysEx出現確認

#### 調査対象

- Private data repository: `pikachu364/S-MU2000-private-data` branch `main`。
- `Sample report files/rcp2-sample-report/sample-10/rcp2-sample-report.txt` blob SHA `2252ea9cf2ee7e74e2bb6d7a7d166493172005f3`。
- 同ディレクトリの `rcp2-event-dump.txt` blob SHA `2e2838782bee083e06419819736ea10ffd0b7ec0`。
- sample-10の報告書は12件のRCP2入力ファイルについて、track/command histogramおよび変換パイプライン結果を記録している。
- 今回は報告書テキストの静的調査。元のRCPバイナリはGitHubファイル取得機能から直接読み出せていない。

#### 実サンプルで確認できたこと

- sample-10の報告書にある12件分のcommand histogramを集計すると、90..97の出現数は次のとおり。
  - 0x90: 15件
  - 0x91: 232件
  - 0x92: 9件
  - 0x93: 8件
  - 0x94: 7件
  - 0x95: 4件
  - 0x96: 3件
  - 0x97: 1件
  - 合計: 279件
- 0x98は1件確認された。
- したがって、少なくともこの報告書に含まれる実サンプル群では90..97は実際に使われており、特定の異常入力だけに現れるコマンドではない。
- ただし、histogramはコマンドコード別の出現数であり、各イベントのp1/p2値を示していない。今回の集計だけでは、p1/p2に0x80..0xFFが含まれるかどうかは判断できない。
- 0x91が多いことも、p1/p2が範囲外であることを意味しない。コマンド番号とパラメーター値は別のフィールドである。

#### event dumpの限界

- sample-10の `rcp2-event-dump.txt` は、先頭に `fields=index,track,tick,time_seconds,port,midi_bytes` と記載されている。
- 内容は変換後のMIDIイベントであり、元RCPレコードのcode/p0/p1/p2を保持したraw event dumpではない。
- そのため、SysEx MIDI出力から置換後の値を確認できる場合はあっても、置換前のp1/p2や、どのUser SysExスロットのどのテンプレートバイトに由来したかを確実に逆算できない。
- 報告書のcommand histogramにもp1/p2の個別値は含まれていない。
- したがって、今回の段階では「実サンプルに90..97が存在する」ことは確認済みだが、「実サンプルに7-bit範囲外p1/p2が存在する」ことは未確認である。

#### 暫定評価

- 90..97の処理差は、利用頻度の低い機能に限った机上の差とは扱えない。実サンプル群で合計279件が集計されているため、正常範囲のp1/p2処理が実データで重要である。
- 一方、現時点で見つかった動作差はp1/p2が0x80以上の場合の異常値処理である。実サンプルのp1/p2を確認できていない以上、通常データの互換性に影響するとはまだいえない。
- これらの互換性評価は、GPL由来コードの有無やBSD 3-Clause適合性とは別の論点である。サンプルに存在することや出力が一致することだけでコードの出自は確定しない。

#### 次の調査事項

1. 元RCPファイルを読み出せる手段を確保し、90..97のraw record（code/p0/p1/p2）を直接抽出する。
2. 12件の各RCPについて、90..97のp1/p2最小値・最大値、0x80以上の件数、該当レコード位置を記録する。
3. 0x98についても同じ統計を取り、初期コマンドのp1/p2とF7 continuation payloadの値を別々に集計する。
4. バイナリ取得ができない場合、現状の報告書とMIDI dumpだけではraw p1/p2境界を確定できないことを維持し、推測で補完しない。



### 30. 元RCPバイナリの存在確認と現在の取得制約

#### 元ファイルの所在・メタデータ

- Private data repository `pikachu364/S-MU2000-private-data` の `RCP_DATA` ディレクトリに実RCPファイル群が存在する。
- `RCP_DATA/BUTTFLY/BUTTFLY.RCP` はGitHub Contents APIのディレクトリ一覧で確認でき、サイズは86,078 bytes、blob SHAは `602dac27bfa8a4c79767e2edc3abcbcd417cee11`。
- sample-10の報告書先頭にも同じ `BUTTFLY.RCP (86078 bytes)` と記録されており、ファイルサイズは一致する。
- したがって、元データの所在が不明なのではなく、プライベートリポジトリに実データが保管されていることは確認済み。

#### 取得手段の検証

- GitHub連携のContents API取得を試したが、RCPバイナリはUTF-8テキストではないため取得機能がHTTP 400で拒否した。
- Git blob APIでも同様に「GitHub Fetch only accepts UTF-8 text」となり、バイナリ本文は返らなかった。
- GitHub連携のfetch機能の仕様上、バイナリダウンロードはサポートされない。
- そのため、現環境ではblob SHA・ファイルサイズ・保存場所のメタデータまでは確認できるが、RCPバイト列を読み出してp1/p2を直接走査することはできていない。
- バイナリ本体を取得できていないため、raw record抽出・0x80以上のp1/p2件数・該当オフセットは未調査。値を推測して補完しない。

#### 調査を再開するための具体的手段

1. 元RCPファイルを会話に添付してバイナリを解析可能な状態にする。
2. または、既存のサンプル解析workflow／ツール側で、RCPレコードのraw dump（track番号、record index、byte offset、code、p0、p1、p2）をテキスト出力する機能を追加し、そのテキスト結果を取得する。
3. raw dumpが得られたら、90..97のp1/p2と、0x98初期レコードのp1/p2、F7 continuationのp1/p2を分離して統計化する。
4. 実サンプルで範囲外値が見つかった場合のみ、そのrecord index/offsetを根拠としてValleyBellとS-MU2000の挙動差を評価する。

#### 現時点の結論

- 90..97がsample-10の12サンプルで合計279件あることは、前節29で確認済み。
- それらのp1/p2に0x80以上があるかどうかは、依然として未確認。
- よって「実データに境界差が発生する」とも「異常入力だけの差」とも結論しない。
- この取得制約はライセンス出自の判断とは別の調査上の制約であり、GPL由来性やBSD 3-Clause適合性について新しい結論を与えるものではない。



### 31. sample-10全12件の元RCPバイナリ直接走査（90..97 / 0x98）

#### 取得・解析方法

- 前節30でUTF-8取得が失敗した後、GitHubのファイル取得機能に `encoding=base64` を指定できることを確認した。
- この方法で元RCPファイルをBase64として取得し、Base64をバイト列へ復号して直接走査した。テキスト化やMIDI変換結果からの逆算ではない。
- RCP2固定ヘッダー開始後の18トラックを、各トラックヘッダーのエンコード長に従って順に走査。各トラック内は4 byte record単位で読み、FEまでを確認した。
- sample-10報告書に列挙された12件を対象とした。各ファイルで18トラックのヘッダー・レコード境界とFE終端を確認し、全ファイルでトラック列がファイル末尾まで整合した。
- 取得ファイルはsample-10報告書記載の12件と一致。sample-10に含まれない `L_WING88.RCP` は今回の12件集計に混ぜていない。

#### 0x90..0x97 実レコード集計

12件のraw recordを直接集計した結果：

| Command | 件数 |
|---|---:|
| 0x90 | 15 |
| 0x91 | 232 |
| 0x92 | 9 |
| 0x93 | 8 |
| 0x94 | 7 |
| 0x95 | 4 |
| 0x96 | 3 |
| 0x97 | 1 |
| **合計** | **279** |

- p1の実測範囲：0x00..0x1B（0..27）。
- p2の実測範囲：0x00..0x64（0..100）。
- p1またはp2が0x80以上のレコード：**0件**。
- したがって、sample-10の12件に限れば、前節27/28で問題にした90..97の初期p1/p2境界差（ValleyBellは7-bit gateで値を落として続行、S-MUは初期値を検証してエラー）は、実データ上では発生していない。
- これは今回の12サンプルに対する確認であり、すべてのRCP2ファイルや将来入力に対する保証ではない。

#### 0x98とF7 continuation

- sample-10報告書の0x98は合計1件。raw scanでもDINA.RCPのTrack 0、record index 993、file byte offset 5430で1件を確認。
- 初期0x98 recordのp1/p2は `00/00`。
- 直後にF7 continuation recordが13件連続し、各recordのp1/p2は合計26 byte。
- continuationの最後の2 byteは `F7 F7`。RCP2 SysExテンプレートの末尾パディングとして扱われる。
- この末尾2 byteを除く24 byteの実データ範囲は0x00..0x66（0..102）で、0x80以上は0件。
- 初期0x98のp1/p2と、F7 continuationのp1/p2は役割が異なるため、同じ境界チェックの対象として混同しない。continuation側のF7はテンプレート終端・パディングとして存在する。
- 以上はDINA.RCPの当該1件に関する観測。ほかのRCP2入力全般への一般化はしない。

#### 影響・結論

- 前節30の「バイナリ本文を取得できずraw scan未実施」という状態は、Base64取得経路の発見により解消した。前節30はその時点の調査記録として残す。
- 90..97の範囲外p1/p2について、sample-10の12件では発生しないことを実データで確認できた。これにより、当該差異は少なくとも今回のサンプル群に対する互換性問題ではない。
- 0x98についても、今回の唯一の実例では初期p1/p2とcontinuation実データに範囲外値はなく、末尾のF7 F7はパディングとして識別できた。
- この調査はRCP動作互換性の確認であり、ValleyBell GPLコードのコピー有無やS-MU2000 BSD 3-Clause適合性を判定するものではない。ライセンス結論は変更しない。


### 32. G36実サンプル4件のRCP3.0ヘッダー・User SysEx・0x98/F7直接走査

#### 対象ファイルと構造検証

Private data repository `pikachu364/S-MU2000-private-data` のG36_DATAから4件をBase64取得し、RCP3.0の6-byte sequence recordとして直接走査した。

| ファイル | サイズ | ヘッダーtrack count | FE終端確認 | track列終端 |
|---|---:|---:|---|---|
| 85SO018A.G36 | 59,396 | 36 | 全36 | ファイル末尾 |
| EVA3_22D.G36 | 19,650 | 18 | 全18 | 19,616（34 byte残り） |
| SAKURA.G36 | 37,110 | 36 | 全36 | 37,076（34 byte残り） |
| TAKARAJI.G36 | 105,638 | 36 | 全36 | ファイル末尾 |

- 全ファイルでsignature `COME ON MUSIC RECOMPOSER RCP3.0`、0xC98開始のtrack列、各trackの6-byte record境界、FE Track Endを確認した。
- EVA3_22DとSAKURAの末尾34 byteはASCIIで `RCFW Ver2.0-000 Serial:10-901255\0\x80` および `RCFW Ver2.0-000 Serial:10-901809\0\x80` に相当する。トラック列の外側にある。用途・仕様上の位置付けは未確認であり、トラックイベントとして数えていない。
- sample files blob SHA:
  - 85SO018A.G36: `3a3e9de58c547d0ca221aebc6940d3a55350f700`
  - EVA3_22D.G36: `1af5ca8b7ef99393f8ac214884bae5f75ee2798c`
  - SAKURA.G36: `cb2ee8384fe87755a65be332253b56fff6fccdb6`
  - TAKARAJI.G36: `02f11e2a286759515a027f7a468811ac839803d9`

#### 参照仕様・recordの解釈

- ValleyBell `RCPFormat.txt` のRCP3 header表はtrack data開始を0xC98、User SysEx領域を0xB18、8 slots x 0x30 bytesとする。
- User SysEx slotは0x18 byte name + 0x18 byte SysEx templateで、templateは先頭F0を含まずF7 paddingを持つ。
- 同資料は0x90..0x97をUser SysEx 1..8、0x98 [G98]をChannel Exclusiveとして記載する。G98の0x98はp1/p2のlow byteのみを初期データに使い、後続F7は全5 parameter bytesを使用する。stream中の0x80..0x84はp1/p2/channel/checksum関連の特殊コード。
- 同資料はF6 [G36]をCommentとし、p2・p0の2 bytes・p1の2 bytes、計5 parameter bytesすべてが文字データで、F7イベントで継続すると説明する。
- S-MU `src/rcp3.cpp` の `sequence_event` parserはcode、p2、p0(LE16)、p1(LE16)を6 byte単位で読み取る。今回のraw scanもこのrecord配置を用いた。
- 参照ファイルSHA: RCPFormat.txt `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`。S-MU src/rcp3.cpp `728d7beffd423aca83833864e65017f6320e2513`。

#### 0x90..0x97 User SysEx実使用

4件合計4件:
- EVA3_22D: 0x90 x1、0x92 x1、0x93 x1
- TAKARAJI: 0x90 x1
- 85SO018AとSAKURA: 0件

0x90..0x97の初期パラメータはG36 recordのp2 byteとp1 low byteとして評価した。今回の4件では0x80以上は0件。確認範囲はp2/p1 low byteであり、p0 delayやp1 high byteをSysEx data byteと誤認していない。

#### 0x98 Channel ExclusiveとF7 continuation

| ファイル | 0x98件数 | 直後F7 continuation records |
|---|---:|---:|
| 85SO018A | 16 | 48 |
| EVA3_22D | 12 | 63 |
| SAKURA | 4 | 8 |
| TAKARAJI | 0 | 0 |
| **合計** | **32** | **119** |

- 0x98初期レコードのp2/p1 low byteは4ファイルとも0x80未満。
- 後続F7 continuationは仕様記載どおり5 parameter bytesずつを取得。合計595 byteを確認した。
- 595 byte中、0x80以上の値は209 byte。内容を値別に集計すると、確認された高bit値は0x80 x3、0x81 x16、0x83 x28、0x84 x28、0xF7 x134。0x82は今回の4ファイルでは0件。
- 0x80..0x84はRCPFormat.txtが説明する置換・checksum制御コード、0xF7はSysEx終端値として現れている。したがって、これらを一律に「MIDI SysExの不正な8-bit data」と扱ってはならない。
- 85SO018Aの0x98の具体例では、F7 continuation recordの5 parameter bytesに `41 10 42 12 83`、`40 80 22 81 84`、終端F7列が現れ、User SysEx templateの制御コード規則と整合する。
- この結果はG36の0x98処理において、F7 recordの5 parameter bytesをすべて保持・解釈する必要性を実サンプルで裏付ける。初期0x98のp1/p2だけを見る実装や、F7 continuationを2 byteだけ読む実装では情報を失う可能性がある。

#### User SysEx header slotの観測

- 85SO018A: slot 0..6にGS Master Volume / Key-Shift / Pan / System Reset / Reverb Macro / Chorus Macro / Master Tuneのtemplateがあり、slot 7は空。
- EVA3_22D: slot 0..5にGS/SC-88関連template。slot 6はF7のみ。slot 7は名前空欄で、template内に多数のF7と内部の00 byteを含む24 byte領域が見られた。通常の末尾F7 paddingと異なる配置のため、意図・有効性は未確認。
- SAKURA: 8 slotsすべて名前がUSER EXCLUSIVE 0..7、templateはF7のみ。
- TAKARAJI: slot 0..2にGS Reset/System Mode template、slot 7にDrum Assign template。slot 3..6はF7のみ。
- 実データのslot内容を確認したが、S-MUがこのtemplateを実際に再生・変換した出力とのbyte-level比較は未実施。

#### 重要な訂正

- 前回の探索用出力では、0xF6と0xF7をまとめて「SysEx-like」として抽出したが、これは分類として不正確だった。
- RCPFormat.txtによれば0xF6 [G36]はCommentであり、F7は直前コマンドのContinuation。0x98の後のF7はChannel Exclusive continuationとして扱う一方、F6の後のF7はComment continuationとして扱う。code 0xF7だけで用途を判定せず、直前コマンドとの関係を保持する必要がある。
- したがって、前回の0xF6件数をSysEx件数として解釈しない。今回の調査では0x98直後のF7列だけをChannel Exclusive continuationとして集計した。

#### 現時点の評価と残課題

- G36の実データで0x98が合計32件、F7 continuationが119 records存在し、5 parameter bytesに制御コードを含む実例が確認できた。
- G36の0x90..0x97も4件確認。今回の初期p1/p2 low byteに0x80以上はなかった。
- RCP3 User SysEx header slotの実例は得られたが、S-MUのheader parserによるslot trim結果と、実際のMIDI出力を比較するfixtureはまだ必要。
- 次は、0x98の連続F7を「直前の0x98に結びつける」条件、F6 Comment後のF7との区別、slot padding（特にEVA3_22D slot 7）を独立fixtureで検証する。
- 本調査はフォーマット互換性・実データ確認であり、ValleyBell GPL由来コードのコピー有無やBSD 3-Clause適合性を判断するものではない。ライセンス結論は変更しない。


### 33. RCP3 parserの0x98/F7・F6/F7保持能力とUser SysEx trimの静的確認

#### 調査対象・版

- branch: `feature/rcp2-parser-skeleton`
- `src/rcp3.cpp` blob SHA: `728d7beffd423aca83833864e65017f6320e2513`
- `src/rcp3.h` blob SHA: `e2fa05bbd5bb98c550d5f09fb7d2a1ebd73f23a1`
- 今回はソースコードとbranch treeの静的確認。ビルド、実行、G36再生は行っていない。

#### 0x98/F7とF6/F7の保持

- `sequence_event` は `code:u8`、`p2:u8`、`p0:u16`、`p1:u16` を持ち、6-byte recordの全フィールドを格納する。
- `parse_sequence()` は各recordを順番に読み、`code` が0xFEになるまでvectorへ追加する。0x98、0xF6、0xF7を特別扱いせず、各recordのcodeと全parameterを保持する。
- したがって、0x98直後のF7列も、F6直後のF7列も、入力順序と5 parameter bytesを失わずに構造データへ格納できる。
- ただし、parser自身は「直前の0x98に属するF7」か「直前のF6に属するF7」かを意味解釈していない。前後関係を保持する段階までであり、Channel ExclusiveとCommentのcontinuation処理は未実装。
- 先行0x98/F6との関連付け、0x80..0x84置換、SysEx出力、Comment文字列化を実装済みと評価してはならない。

#### User SysEx slotのtrim処理

- `parse_header()` は0xB18から8 slotを読み、各slotの0x18-byte nameと0x18-byte templateを取得する。
- template末尾の連続F7を除去した後、除去が発生した場合はF7を1 byteだけ戻す。つまり末尾F7 paddingを短縮しつつ、終端F7を1個保持する意図の処理である。
- 末尾以外のbyteはこのtrim処理では変更しない。したがってEVA3_22D slot7のように内部に0x00を含むtemplateは、その0x00を含めて保持される。名前が空であることを理由にslot自体を無効化する処理も見当たらない。
- ただし、slot7の内部0x00が仕様上有効か、テンプレートとしてどう解釈すべきかは未確認。今回の静的確認でtrim後のvector長を実行検証したわけではない。
- payload全体がF7で埋まるslotは、trim後に1 byteのF7を保持する動作となる。空slotを空vectorにする設計ではない。

#### テスト有無・検証限界

- 対象branchのGit treeを検索した範囲では、`rcp3.cpp` と `rcp3.h` 以外にRCP3専用testファイルは見つからなかった。
- したがって、今回確認した保持・trim動作は実サンプルfixtureによる自動テストで裏付けられていない。
- `parse_sequence()` はFEを見つけるとそこで成功を返す。FEより後ろにtrack領域内の余剰record/byteがあっても、sequence parserはそれらを検査しない。一方、`parse_tracks()` は次track位置をencoded_lengthで進める。この余剰領域を許容するのが正しいかは仕様確認が必要であり、現時点で不具合とは断定しない。
- `parse_tracks()` はtrackごとのencoded_lengthを境界として渡すため、F7連続列がtrack境界を越えて次trackへ結び付く構造にはなっていない。ただし、同一track内での0x98/F6との意味上の関連付けは未実装。

#### 評価・次の検証課題

- **確認済み:** 6-byte record全体と順序を保持できる。0x98/F7とF6/F7を後段で区別するための情報はparser出力に残る。
- **未実装:** continuationの意味解釈、0x98 template substitution/checksum、F6 Comment連結、MIDI変換。
- **要検証:** EVA3_22D slot7の内部0x00を含むtemplateの扱い、末尾F7 trimの境界fixture、FE後の余剰recordの仕様上の扱い。
- 次段階では、実サンプルから抽出した最小fixtureを用い、8 slot全パターン（all-F7、内部0x00、末尾F7複数、末尾F7なし）と、0x98/F7およびF6/F7の連続列をテスト化する必要がある。現段階では実装変更を行わない。
- 本節はRCP3 parserの構造保持能力に関する調査であり、ValleyBell GPL由来コードのコピー有無やBSD 3-Clause適合性の判断は変更しない。


### 34. G36実サンプル4件の各Track LengthとFE終端一致・parser境界検証

#### 調査対象

Private data repository `pikachu364/S-MU2000-private-data` branch `main` の次の4ファイルをBase64取得し、バイナリを直接走査した。

| ファイル | サイズ | header track_count | track領域終端 | ファイル末尾余剰 |
|---|---:|---:|---:|---:|
| 85SO018A.G36 | 59,396 | 36 | 59,396 | 0 |
| EVA3_22D.G36 | 19,650 | 18 | 19,616 | 34 |
| SAKURA.G36 | 37,110 | 36 | 37,076 | 34 |
| TAKARAJI.G36 | 105,638 | 36 | 105,638 | 0 |

対象ファイルのblob SHAはsection 32記載の値と一致。RCP3 track data開始位置0xC98、track headerのencoded_lengthを使って各trackを順に走査し、sequenceは6-byte record単位でFEを探索した。

#### 各trackのFE位置とencoded_length

- 4ファイルすべてで、headerに記録されたtrack_count分のtrack headerを正常に走査できた。
- **全trackでFE Track Endが見つかった。**
- **全trackでFE recordの6 byte終端とtrack encoded_lengthの終端が完全一致した。**
- FEの後ろにtrack内の余剰byte/recordがあるtrackは4ファイル中0件。
- FEが見つからないtrackも0件。
- EVA3_22DとSAKURAの各34 byteは、全trackのencoded_lengthを合算した終端より後ろにあり、track sequence内の余剰データではない。section 32記載のRCFW serial文字列footerと整合する。

この実サンプル範囲では、`parse_sequence()` がFEで停止し、`parse_tracks()` がbytes_consumedをtrack領域の残量と比較しないことによるデータ欠落は発生していない。

#### 現行parserとの照合

対象ソース `src/rcp3.cpp` blob SHA `728d7beffd423aca83833864e65017f6320e2513`。

- `parse_tracks()` は各trackのencoded_lengthを境界として`parse_sequence()`へ渡し、次trackへはencoded_length分だけ進む。この点は今回の4サンプルのtrack配置と整合する。
- 一方、`parse_sequence()` はFEを見つけるとその時点で成功し、`bytes_consumed`を返すが、呼び出し側の`parse_tracks()`はその値を検査していない。
- よって、FE後に余剰recordや余剰byteを含むtrackも、FEまでのsequenceが有効なら受理される。仕様資料はsequence dataをFEで終端すると説明するが、FE後のtrack内paddingを明確に許容/禁止する記述は今回確認できていない。これは現時点では**検証不足/仕様未確定**であり、確定した不具合とはしない。
- `parse_tracks()` はheader.track_count件を読んだ後、ファイル末尾までposが一致するかを検査しない。実サンプル2件に34 byte footerが存在するため、ファイル末尾一致を必須にする単純な検査は互換性を壊す。footerの存在を踏まえ、track領域終端とファイル終端を区別する必要がある。

#### Track Count 0 fallbackの仕様差

- `parse_header()` はtrack_countが0の場合、18へ置き換える。
- 参照資料 `RCPFormat.txt` のG36 Header v3記述はTrack Countを「should be 12h or 24h」とし、0を有効値として記載していない。
- 今回の4実サンプルは18または36であり、0 fallbackは一度も使われていない。
- ソースコメントは「legacy default used by the reference converter」と説明するが、G36の正式仕様との整合性や、実際にtrack_count=0のG36ファイルが存在するかは未確認。
- よって0→18は互換性目的の推定fallbackとして区別し、仕様確定動作として扱わない。将来の検証では、0を拒否するべきか、既存converter互換のため許容するべきかを独立に判断する。

#### 結論・次の確認

- **確認済み:** 4つのG36実サンプルすべてで全trackのFE終端がencoded_length境界に一致。2ファイルの34-byte footerはtrack領域外。
- **潜在的な検証不足:** FE後のtrack内余剰データを拒否/許容する基準が未確定で、現行parserは余剰を無視する。
- **仕様確認待ち:** G36 header track_count=0の扱い。参照資料の記載は18または36を示し、現行コードの0→18 fallbackとは一致しない。
- 次はG36のtrack_count=0を扱う参照実装の挙動と、RCPFormat.txt以外の仕様記述を確認する。実装変更はまだ行わない。
- 本節はparserの構造検証であり、ValleyBell GPL由来コードのコピー有無やBSD 3-Clause適合性に関する結論は変更しない。


## 35. G36 Track Count 0 の参照実装根拠と FE 後続バイトの扱い

### 調査対象・取得内容

- S-MU2000 `src/rcp3.cpp`（branch: `feature/rcp2-parser-skeleton`）
  - blob SHA: `728d7beffd423aca83833864e65017f6320e2513`
- ValleyBell/MidiConverters `rcp2mid.c`（branch: `master`）
  - blob SHA: `09f84edd986cbb9765230d63e54af1906a79ade7`
- 比較対象は実装上の分岐・境界処理。今回も実行ビルドや実ファイル変換は行っていない。

### 35.1 Track Count 0 の扱い

確認できた事実:

- S-MU2000 `parse_header()` はヘッダーの 16-bit Track Count を読み、0 の場合は 18 に置き換える。
- ValleyBell `Rcp2Mid()` も RCP3 の Track Count を `ReadLE16()` で読み、共通処理で 0 の場合に 18 を設定する。
- ValleyBell側のコメントは「early RCP files have the value set to 0 and assume always 18 tracks」と説明している。
- したがって、S-MU2000の `0 -> 18` は参照コンバーターに同じ互換動作が存在することを確認できた。単なるS-MU2000独自の推測ではない。
- RCPFormat.txt の通常の記載値は 0x12 または 0x24（18/36）。0を通常値として列挙しているわけではない。

評価・留保:

- 参照実装のコメントは、少なくともValleyBellが「初期RCPファイルでは0が格納され、18トラックと仮定する」互換性を認識していたことを示す。
- ただし、このコメントだけで全てのRCP3/G36作成ソフト・全ファイルに対する仕様上の保証が得られるわけではない。
- よって現行の `0 -> 18` fallback は、参照実装との互換性を根拠に維持する合理性が高まった。一方、0を正式な標準値と断定しない。

### 35.2 FE Track End 後のトラック内残余バイト

確認できた事実:

- S-MU2000 `parse_sequence()` は6-byteレコードをFEまで読み、FEを含むレコード終端位置を `bytes_consumed` に設定して成功を返す。
- `parse_tracks()` は `bytes_consumed` とトラック領域の残りサイズを比較していない。そのため、FE後に `encoded_length` の範囲内で余分なバイトがあっても、現在の実装では受理される。
- ValleyBell `PreparseRcpTrack()` はトラック長から `trkEndPos` を計算し、その範囲内を走査する。FE（0xFE）を読むと `trkEnd = 1` として走査を終了する。
- ValleyBell側もFE後にトラック長の終端までレコード検証を続けず、次トラック位置は別途 `trkLen` に基づいて進める構造である。
- したがって「FE後の残余バイトを検査せず、トラック長で次トラック位置を決める」という大枠の挙動は、参照コンバーターにも見られる。

評価・留保:

- FE後の残余バイトを許容することがRCP3仕様上必須とは確認できていない。
- しかし、参照実装もFEでシーケンス走査を終了するため、S-MU2000だけに存在する独自の寛容化とは言えない。
- 一方、今回の4実サンプル126トラックでは、すべてFEレコードの終端と `encoded_length` の終端が一致し、FE後のトラック内残余バイトは0だった（section 34）。
- よって実サンプル互換性の観点で問題は観測されていない。異常データ検出を厳格化するかは、仕様・実ファイル追加調査とテスト方針を確認してから判断する。
- ファイル末尾の34-byte footer（section 34でEVA3_22D/SAKURAに確認）と、トラック内部のFE後残余バイトは別の境界であり、混同しない。

### 35.3 現時点の判断

1. Track Count 0 を18として扱う動作は、ValleyBell参照実装の明示コメントとコードで裏付けられた。現時点では削除・変更を提案しない。
2. FE後のトラック内残余バイトを未検査とする挙動も参照実装と共通する。ただし、仕様上の許容範囲は未確定。
3. 次の調査では、独立したRCP3/G36実装または実データでTrack Count 0の実例を探し、FE後の残余領域の実例も確認する。見つからない場合は未解決として維持する。
4. 今回の互換性調査は、GPL-2.0参照コード由来かBSD-3-Clauseを維持できるかというライセンス判断を解決しない。section 1以降の暫定ライセンス評価は変更しない。
5. この節はソース静的比較であり、ビルド・実行・実ファイル変換の検証結果ではない。



## 36. 独立RCP3/G36実装 rcm2smf との Track Count・FE・footer 比較

### 調査対象

- shingo45endo/rcm2smf
  - 公開リポジトリ: https://github.com/shingo45endo/rcm2smf
  - default branch: `master`
  - リポジトリ説明は RCP/R36/G36/MCP からSMFへの変換ツールと明記。
  - repository metadata上のlicense: MIT
  - `rcm_converter.js` blob SHA: `66ff9d5f378c52d641ac39d467afcf50762e3d12`
- S-MU2000 `src/rcp3.cpp` blob SHA: `728d7beffd423aca83833864e65017f6320e2513`
- ValleyBell/MidiConverters `rcp2mid.c` blob SHA: `09f84edd986cbb9765230d63e54af1906a79ade7`（Git tree APIで確認）
- 今回は公開ソースの静的読解。実行・変換テストは行っていない。

### 36.1 rcm2smf がG36/RCP3を独立に解析している根拠

- `parseRcm()` は `parseRcp(buf) || parseG36(buf) || parseMcp(buf)` の順に解析を試す。
- `parseG36()` はヘッダー文字列 `COME ON MUSIC RECOMPOSER RCP3.0` を確認し、G36として別経路で解析する。
- G36のTrack Countはoffset `0x0208` のlittle-endian 16-bit値として読み込む。
- User SysEx領域後のtrack開始位置は `0x0C98`、track header長は46 bytes、event長は6 bytes。
- 各trackは先頭4 bytesのsizeを読み、sizeがheader長以上かつファイル範囲内か確認している。
- したがって、RCP2の4-byte event parserとは別に、RCP3/G36の6-byte record構造を扱う実装である。

### 36.2 Track Count 0 の相違

- rcm2smfの `parseG36()` は `maxTracks = view.getUint16(0x0208, true)` として読み込む。
- G36解析ループは `i < rcm.header.maxTracks` を条件にしており、0を18へ置換する処理は確認できなかった。
- そのため、Track Count 0ではG36 track loopを一度も実行せず、track開始位置以降をtrailerとして扱う動作になる。
- ValleyBell `rcp2mid.c` はTrack Count 0を18へ置換する。
- S-MU2000も18へ置換する。

評価:

- 2つの公開実装で互換方針が異なることを確認した。Track Count 0を18とする動作はValleyBellとの互換性根拠を持つ一方、rcm2smfの実装は0をそのまま扱う。
- rcm2smfの挙動が「0は無効値」という仕様判断なのか、単にfallbackを実装していないのかはソースだけでは断定できない。
- 4つのG36実サンプルはすべてTrack Count 18または36であり、0の実例はまだ確認できていない（section 34）。
- よって現時点でS-MU2000のfallbackを変更する根拠にはならない。Track Count 0の仕様上の意味は未解決のままとする。

### 36.3 FEとtrack lengthの相違

- rcm2smfの `parseG36()` はtrack bodyを `buf.slice(index + HEADER_LENGTH, index + size)` で取得し、6-byte単位に分割してevents配列へ格納する。
- この解析段階ではFEを見つけて配列を打ち切る処理はない。track lengthで指定されたbody全体を保持する。
- ValleyBell `PreparseRcpTrack()` はFEを読むと走査を終了する。
- S-MU2000 `parse_sequence()` もFEで終了し、`bytes_consumed` 以降のtrack bodyをsequenceに含めない。
- したがって、FE後にtrack length内のデータがある場合、rcm2smfのraw parse段階では保持され、ValleyBellとS-MU2000の解析段階ではFE以降が捨てられるという実装差がある。
- rcm2smfの後段変換でFE後イベントをどう扱うかは別段階であり、今回の確認範囲だけで最終SMF出力への影響は断定しない。
- 4つの実サンプル126 tracksではFEレコード終端とencoded_length終端が一致し、FE後データは0 bytes（section 34）。よってこの差が既存4サンプルに影響する証拠はない。

### 36.4 footerの扱い

- rcm2smfはtrack loop内で現在位置の先頭4 bytesが `RCFW` で始まる場合、track読み込みを終了する。
- loop終了後、現在位置からファイル末尾までを `trailer` として保持する。
- これはsection 34でEVA3_22D/SAKURAに確認した34-byte file footerと整合する構造である。
- S-MU2000もtrack_count分のtrackをencoded_lengthで進め、全ファイルEOFとの一致を要求しない。footerをトラック本体と混同しない点は重要。

### 36.5 現時点の判断・次の確認

1. Track Count 0はValleyBellとS-MU2000が18 fallback、rcm2smfはfallbackなし。公開実装間で不一致があるため、仕様根拠または実ファイル実例が得られるまで現行動作を変更しない。
2. FE後データはrcm2smfがraw parseで保持し、ValleyBell/S-MU2000はFEで走査終了する。FE後領域の実ファイル実例を探し、必要なら後段変換まで追う。
3. rcm2smfのfooter判定は `RCFW` signatureを使う。実サンプル2件の34-byte footerの先頭signature・配置を改めて照合する。
4. rcm2smfは比較対象として参照しただけであり、S-MU2000へのコード移植・コピーを推奨するものではない。
5. この追加調査もGPL-2.0参照コード由来かBSD-3-Clause維持可否の法的判断を解決しない。既存のライセンス評価は変更しない。



## 37. rcm2smf後段のFE処理と実サンプルRCFW footer照合

### 調査対象・取得根拠

- shingo45endo/rcm2smf `rcm_converter.js`
  - branch: `master`
  - blob SHA: `66ff9d5f378c52d641ac39d467afcf50762e3d12`
- private sample repository:
  - `G36_DATA/EVA3_22D/EVA3_22D.G36` blob SHA `1af5ca8b7ef99393f8ac214884bae5f75ee2798c`
  - `G36_DATA/SAKURA/SAKURA.G36` blob SHA `cb2ee8384fe87755a65be332253b56fff6fccdb6`
- 今回はソース静的読解と、上記2ファイルの末尾34 bytesのraw binary照合。アプリ実行・SMF出力比較は未実施。

### 37.1 rcm2smfのFE後イベント処理

確認できた事実:

- `parseG36()` は各trackのbodyを `buf.slice(index + HEADER_LENGTH, index + size)` で取得し、6-byte単位でevents配列へ格納する。FEを見つけてここで打ち切る処理はない。
- `parseRcm()` の後処理は各trackの `track.events` を `extractEvents()` に渡す。
- `extractEvents()` は `index < events.length` の間処理するループで、`EVENT.TrackEnd`（0xFE）を処理した際、ループを終了せず次のイベントへ進む。
- TrackEnd caseでは未終了loopを警告し、note-off待ち時間を考慮するためのTrackEndイベントを `extractedEvents` に追加する。
- 後段の `convertRcmToSeq()` にもTrackEnd caseがあり、現在のstep timeをnote-off待ち時間まで拡張する処理を行う。TrackEndを検出した時点で後続イベント全体を破棄する分岐ではない。

評価:

- rcm2smfでは、track length内のFE後イベントはraw parseだけでなく、少なくともextractEvents段階でも処理対象になり得る。
- したがってsection 36の「raw parseで保持」より一段進み、FE後のレコードが後段イベント処理へ渡される構造を確認した。
- ただし、FE後の任意レコードが最終SMFに必ず出力されるとは断定しない。イベント種別・時刻・変換条件に依存し、実行比較も未実施。
- これはS-MU2000/ValleyBellの「FEでsequence走査を終了する」実装との差異である。仕様上どちらが正しいかは未解決。

### 37.2 実サンプルの34-byte footerとRCFW signature

raw binary末尾34 bytesを確認:

- EVA3_22D:
  - file size: 19,650 bytes
  - footer hex:
    `52 43 46 57 20 56 65 72 32 2e 30 2d 30 30 30 20 53 65 72 69 61 6c 3a 31 30 2d 39 30 31 32 35 35 00 80`
- SAKURA:
  - file size: 37,110 bytes
  - footer hex:
    `52 43 46 57 20 56 65 72 32 2e 30 2d 30 30 30 20 53 65 72 69 61 6c 3a 31 30 2d 39 30 31 38 30 39 00 80`
- 両方とも先頭4 bytesはASCII `RCFW`（hex `52 43 46 57`）。
- rcm2smf `parseG36()` はtrack loopの現在位置で先頭4 bytesが `RCFW` で始まる場合、track解析を止め、残りを `rcm.trailer` として保持する。

評価:

- section 34でtrack areaの直後に確認した34-byte領域は、今回raw binaryでも `RCFW` signatureと一致した。
- rcm2smfのfooter判定は、少なくともこの2実サンプルのfooterを認識できる形式である。
- S-MU2000はtrack_countとencoded_lengthでtrackを進めるため、ファイルEOFとの一致を要求しない。現状のサンプルではfooterをtrack bodyへ誤って含めていない。
- footerの全フィールドの意味・version/serialの仕様は未調査。末尾2 bytesの `00 80` の意味も未確定。

### 37.3 現時点の判断・次の確認

1. rcm2smfはFE後イベントを解析対象として残し、extractEventsもFEで終了しない。S-MU2000のFE後バイト無視とは挙動差がある。
2. 既存4 G36実サンプル126 tracksではFEがtrack length末尾と一致するため、この差による実サンプル上の影響は未観測（section 34）。
3. RCFW footerはEVA3_22D/SAKURA両方で実データのsignatureを確認。34-byte footerとrcm2smfのRCFW判定が一致した。
4. 次は、FE後レコードを持つ実ファイルまたは信頼できるfixtureを探す。見つからない場合、合成fixtureで parser/extract/SMF出力の各段階を分離して比較する案を検討する。ただし現段階で仕様を決め打ちしない。
5. footerの末尾2 bytesおよびversion/serialフィールドの意味は未解決として残す。
6. この互換性調査はGPL-2.0参照コード由来かBSD-3-Clause維持可否を解決しない。section 1以降のライセンス評価は変更しない。
7. 今回もソース静的読解とraw byte確認であり、rcm2smf実行・S-MU2000ビルド・SMF出力の実行比較は行っていない。



## 38. G36/RCP3.0の追加実装・フォーマット資料によるFE終端仕様の再照合

### 調査対象・取得根拠

- ValleyBell/MidiConverters `RCPFormat.txt`
  - branch: `master`
  - blob SHA: `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`
- stuerp/libmidi `tools/rcpdump/Format.md`
  - default branch
  - blob SHA: `1dec962d883c4c146846275438d4773a3982c128`
- dsp56300/gearmulator `source/framework/synthLib/midi/rcpDecoder.cpp`
  - default branch
  - blob SHA: `d18119567d70deff5cda1f57ff52ed82b1ed8b02`
- QB64-Phoenix-Edition/QB64pe `internal/c/parts/audio/extras/libmidi/Recomposer/RCPConverter.cpp`
  - default branch
  - blob SHA: `eddcf9dc0dac11d14061ee61aae80c0426db38ce`
- 今回は公開ソース・フォーマット資料の静的読解。各アプリの実行、SMF出力比較、S-MU2000のビルドは未実施。

### 38.1 フォーマット資料が記述するFE

ValleyBell `RCPFormat.txt` と stuerp/libmidi `Format.md` の両方で、G36 Sequence Dataは6-byte eventの列であり、Track End command (FEh) で終端すると記載されている。

- G36 event size: 6 bytes
- event先頭byteがcommand IDで、FEhがTrack End
- track headerのlengthはheaderを含む
- G36 track headerは0x2E bytes

この記述は、少なくとも公開されている複数のフォーマット資料が「FEをsequence終端」として説明していることを示す。

ただし、stuerp/libmidi資料とValleyBell資料の記述には構成・数値・説明の強い共通性がある。独立した一次仕様書や独立解析による裏付けとまでは扱わない。どちらもRecomposer公式仕様書であることは確認できていない。

### 38.2 gearmulator実装のFE処理

gearmulator `rcpDecoder.cpp` の冒頭コメントには、G36 decodingが `shingo45endo/rcm2smf` からadaptedされたこと、および参照commit `30e744559e554f5aa25fb7c97cdcc5ed994708e8` が明記されている。

確認できた処理:

- G36のtrack header sizeを0x2E、event sizeを6として扱う。
- declaredLengthがheader size以上、ファイル内に収まり、event領域が6-byte単位であることを検証する。
- track eventを順に読み、commandが0xFEまたは0xFFの場合にevent loopをbreakする。
- したがって、FE後のレコードがtrack length内に存在しても、gearmulatorの `track.events` にはFE/FF以降を追加しない。

重要な来歴上の注意:

- gearmulatorはrcm2smf由来のadaptationを明記しているため、FE終端の一致を「完全に独立した第三実装による裏付け」とは数えない。
- 冒頭にMIT Licenseと著作権表示が含まれる。これは当該実装のライセンス表示であり、S-MU2000へのコード転用を推奨する意味ではない。
- 今回は比較調査のみ。コード移植・コピーは行っていない。

### 38.3 QB64 Recomposer converterのFE調査範囲

QB64-Phoenix-Editionの `RCPConverter.cpp` 冒頭コメントは、当該converterがValley Bellの `rcp2mid` を基にしたと明記する。

今回取得した範囲では:

- G36 Track Countをoffset 0x208からLE16で読む。
- Track Count 0を18へ置換し、「Early RCP files have the value set to 0 and assume always 18 tracks」とコメントしている。
- G36のtrack data開始位置を0xC98相当として読み進める構造を確認した。
- 実際のFE処理は `RCPFile.ReadTrack()` / `ConvertTrack()` 側にあるため、今回取得した `RCPConverter.cpp` の範囲だけではFE後の扱いを確定しない。

この実装もValleyBell由来を明示しているため、Track Count 0→18の追加の独立証拠とは数えない。既存のsection 35の評価を変更しない。

### 38.4 FE後レコードの扱いに関する比較評価

| 実装・資料 | FEの扱い | 証拠の性質 |
|---|---|---|
| ValleyBell RCPFormat.txt | sequenceはFEで終端と記述 | フォーマット資料。公式一次仕様ではない |
| stuerp/libmidi Format.md | sequenceはFEで終端と記述 | ValleyBell資料との共通性が強く、独立性は未確認 |
| ValleyBell rcp2mid.c | FEでsequence走査終了（section 35） | 実装 |
| S-MU2000 rcp3.cpp | FEでsequence走査終了（section 33） | 実装 |
| rcm2smf rcm_converter.js | FE後もextractEventsの走査が継続（section 37） | 実装 |
| gearmulator rcpDecoder.cpp | FEまたはFFでevent loop終了 | rcm2smf由来のadaptationを明記 |
| QB64 RCPConverter.cpp | 今回確認範囲では未確定 | ValleyBell由来を明記 |

評価:

1. フォーマット資料の記述と、ValleyBell/S-MU2000/gearmulatorの実装はFE終端で一致する。
2. rcm2smfはFE後のイベントも後段処理へ渡す構造であり、上記との実装差が残る。
3. ただし、gearmulatorはrcm2smf由来のadaptationであり、stuerp資料もValleyBell資料との共通性が強い。証拠の数をそのまま独立した実装数として扱ってはいけない。
4. 現時点では「FEをsequence終端とするのが公開資料・複数実装で優勢」と評価できるが、Recomposer公式仕様または実機動作による最終確定には至らない。
5. 既存4つのG36実サンプル126 tracksではFEとencoded_length末尾が一致し、FE後データは観測されていない（section 34）。この実装差が既存サンプルの演奏結果に影響する証拠はない。

### 38.5 今後の確認とライセンス上の注意

- FE後データを含む実ファイルまたは公式に近いfixtureの探索は継続する。
- 必要なら合成fixtureで「FE直後に別イベント」「FE後に不正な端数byte」「FE前にFEがない」ケースを分けて検証する。ただし合成fixtureの結果は実ファイルの仕様証拠とは区別する。
- QB64の `ReadTrack()` / `ConvertTrack()` を次回調査し、FE停止の有無とtrack lengthとの関係を確認する。
- gearmulatorの明示的なrcm2smf由来表示は、コード来歴調査の例として記録する。MITコードの利用可否とS-MU2000のBSD-3-Clauseライセンス維持可否は別問題であり、今回の調査で法的判断は行わない。
- GPL-2.0参照コードとの関係、独立実装の証拠、BSD-3-Clause維持可能性について、section 1以降の慎重な評価を変更しない。


## 39. QB64 / ValleyBell MidiPlayerのFE終端確認とTrack Count 0の追加差異

### 調査対象・取得根拠

- QB64-Phoenix-Edition/QB64pe `internal/c/parts/audio/extras/libmidi/Recomposer/RCP.cpp`
  - blob SHA: `7293f98bb1f6169c8c0fb1b44ff4bd2014d07feb`
  - 同 `RCPConverter.cpp`
  - blob SHA: `eddcf9dc0dac11d14061ee61aae80c0426db38ce`
- ValleyBell/MidiPlayer `RCPLoader.cpp`
  - blob SHA: `deddcb1dd3475f1d6026ed81a3ed6c8fd67ea963`
- 今回はソース静的読解のみ。ビルド・実行・SMF変換比較は未実施。

### 39.1 QB64 ReadTrack()でFE終端を確認

QB64 `RCP.cpp` の `rcp_file_t::ReadTrack()` を確認した。

- TrackSizeを読み、`TailOffset = min(TrackHead + TrackSize, size)` を計算する。
- ループ条件は `Offset < TailOffset && !EndOfTrack`。
- G36 (Version 3)では6-byte eventとして読み込む。
- `case 0xFE` で `EndOfTrack = true` とし、後続のevent読込みを停止する。

同ファイルの `ConvertTrack()` にも独立したイベント処理ループがあり、こちらも `Offset < TrackTail && !EndOfTrack` が条件。FE caseでEndOfTrackをtrueにする処理が存在する。

したがってQB64は、少なくとも事前解析(ReadTrack)とMIDI変換(ConvertTrack)の両方でFEをトラック終端として扱う。トラック長はFEに到達するまでの上限としても使われる。

ただし、QB64のRCPConverter.cppはValley Bellのrcp2midを基にしたと明記している。QB64とValleyBellを独立した二つの仕様根拠として数えない。

### 39.2 ValleyBell MidiPlayer RCPLoaderでもFE終端を確認

`ReadRCPTrackAsMid()` では次の構造を確認した。

- track lengthから `trkEndPos = trkBasePos + trkLen` を計算。
- イベントループ条件は `ftell(infile) < trkEndPos && !feof(infile) && !trkEnd`。
- `case 0xFE` で `trkEnd = true` とする。

よって、ValleyBell/MidiPlayerでもFEでイベント処理を止め、track lengthを読み込み上限として併用する。

ValleyBell/MidiConvertersと同一作者系の実装であるため、完全に独立した第三者証拠とは扱わない。ただし、別のreader実装でも同じ停止構造であることは確認事項として残す。

### 39.3 Track Count 0の解釈に追加の不一致

ValleyBell/MidiPlayer `RCPLoader.cpp` のTrack Count処理コメントには次の趣旨が記載されている。

- MDPlayer/RCP.csで許容されるtrack countは18と36。
- RCPではtrack count 0も許容され、36 tracksと仮定する。
- G36では不正値は18 tracksにフォールバックする。

ただし、実際の直後のコードは `if (rcpInf.trkCnt == 0) rcpInf.trkCnt = 36;` という単一条件であり、fileVerによる分岐がない。したがって、コメントに書かれた「G36 invalid values fallback to 18」と、この0→36の実コードの関係は完全には明瞭でない。コメントと実コードの適用範囲に曖昧さがある。

既存調査との比較:

| 実装 | G36/RCP3 Track Count 0 |
|---|---|
| S-MU2000 | 18へフォールバック（section 35） |
| ValleyBell/MidiConverters | 18へフォールバック（section 35） |
| rcm2smf | 0のまま、track loop 0回（section 36） |
| QB64 | 18へ置換するコード・コメント（RCP2/RCP3共通箇所） |
| ValleyBell/MidiPlayer | 0を36へ置換するコード。コメントはRCPとG36の説明を併記 |

このため、Track Count 0を一律に18とする根拠は、依然として確定していない。少なくとも実装間に18/0/36の差がある。実ファイルでの0件サンプル、Recomposer公式資料、MDPlayer/RCP.cs原典の該当箇所を確認する必要がある。

### 39.4 RCFW検索の結果

GitHubコード検索で `RCFW` および `Ver2.0-000` を検索したが、Recomposer G36 footerの意味を説明する関連ソース・仕様資料は発見できなかった。検索結果の大半は無関係な同名文字列だった。

これは公開GitHubコード検索の範囲で資料を発見できなかったという意味であり、インターネット上に資料が存在しないことの証明ではない。section 37で確認した2つの実サンプルの34-byte footerの観測事実は変わらない。

### 39.5 現時点の評価と次の調査

- FE終端については、形式資料とS-MU2000、ValleyBell、QB64、ValleyBell MidiPlayer、gearmulatorの各処理がFE停止で整合する。gearmulator/QB64は由来関係が明記されているため、独立性を過大評価しない。
- rcm2smfだけはFE後のイベントを後段処理へ渡す構造であり、依然として実装差が残る。
- 既存G36実サンプル126 tracksではFEとtrack length末尾が一致しているため、今回の差異による既存サンプル上の影響は確認されていない。
- Track Count 0は18/36/0の不一致が増えたため、G36実サンプル・MDPlayer/RCP.cs・各実装の履歴を優先して追跡する。
- RCFW footerは公開コード検索で説明資料を発見できず、実サンプル横断比較とRecomposer関連ソフトの配布物・ドキュメント調査を継続する。
- 今回もS-MU2000のソース変更、コード移植、ライセンス判断は行っていない。BSD-3-Clause維持可能性とGPL参照コードの来歴評価は未解決のまま維持する。


## 40. MDPlayer/RCP.cs原典によるTrack Count 0のRCP2・G36区別

### 調査対象・取得根拠

- kuma4649/MDPlayer `MDPlayer/MDPlayerx64/Driver/RCP/RCP.cs`
  - branch: `stable`
  - blob SHA: `89dff3d41074931baae2d58c0fa12b6cc2d93794`
- ValleyBell/MidiPlayer `RCPLoader.cpp`
  - blob SHA: `deddcb1dd3475f1d6026ed81a3ed6c8fd67ea963`
- Electric-ray/E-rayMIDI内 gearmulator由来 `rcpDecoder.cpp`
  - blob SHA: `d18119567d70deff5cda1f57ff52ed82b1ed8b02`
- 今回は公開ソースの静的読解。実ファイル変換・実機再生・ビルドは未実施。

### 40.1 MDPlayer RCP.csの実際の処理

MDPlayerの原典 `RCP.cs` を取得し、ヘッダー読込処理を確認した。

**G36 / RCP3:**
- `Header_G36()` はTrack Countを1 byte読み込む。
- 値が18または36以外なら18へ置き換える。
- したがってG36のTrack Count 0は18として扱われる。

**RCP2:**
- `Header_RCP()` はTrack Countを1 byte読み込む。
- 値0の場合は36へ置き換え、`rcpVer = 0`。
- 値18の場合は`rcpVer = 1`、値36の場合は`rcpVer = 2`。
- 18/36/0以外の値にはswitch defaultがなく、明示的なfallback処理はない。

これはValleyBell/MidiPlayerのコメントにある「RCPでは0を許容し36 tracksと仮定」「G36の不正値は18へfallback」という説明を、MDPlayer原典の実コードが裏付ける。

### 40.2 ValleyBell/MidiPlayerの0→36処理の適用範囲

ValleyBell/MidiPlayerはRCP2ではTrack Countを1 byte、G36ではLE16で読み込む。その後の共通処理に次のコメントとコードがある。

- コメント: RCPでは0を許容し36 tracksと仮定。G36の不正値は18へfallback。
- コード: `if (rcpInf.trkCnt == 0) rcpInf.trkCnt = 36;`

この0→36処理自体にはfileVer分岐がないため、G36のLE16値が0の場合にも36へ置き換わる。これは直前コメントの「G36 invalid values fallback to 18」およびMDPlayerのG36実装と一致しない。

したがって、ValleyBell/MidiPlayerの0→36コードをG36の仕様根拠として扱うのは不適切。コメントの意図はRCP2の0値処理を指していると読むのが、MDPlayer原典との整合上もっとも自然。ただし、ValleyBell側の実コードはG36にも0→36を適用するため、実装上の差異として残す。

### 40.3 追加比較と評価

| 実装 | RCP2 Track Count 0 | G36 Track Count 0 |
|---|---:|---:|
| MDPlayer RCP.cs | 36 | 18へfallback |
| ValleyBell/MidiPlayer | 36 | 共通処理により36 |
| ValleyBell/MidiConverters | 18へfallback | 18へfallback |
| QB64 | 18へ置換 | 18へ置換 |
| S-MU2000 | 対象外/別parserで確認要 | 18へfallback |
| rcm2smf | 0のまま | 0のまま |
| gearmulator由来decoder | 18へfallback相当のRCP2処理 | 0は不正として拒否 |

gearmulatorのコードではRCP2について0を18-track形式として扱うコメント・処理があり、G36については0または最大36超をinvalidとして拒否する。これはMDPlayerのG36 fallback18とは異なる。さらに同ファイルはG36 decodingをrcm2smfからadaptedしたと明記しているため、独立した一次仕様根拠には数えない。

**重要な結論:**
- 「Track Count 0」の意味はRCP2とG36で同一ではない。
- MDPlayer原典ではRCP2の0は36、G36の0は18へfallback。
- ValleyBell/MidiPlayerの0→36はRCP2の意図と合うが、共通コードのためG36にも適用されてしまう。
- これまでのG36中心の比較でRCP2とG36の0値処理を一括して扱った点を修正する。
- S-MU2000のG36 0→18はMDPlayerのG36実装と一致する。現時点で変更する根拠はない。
- RCP2側のTrack Count 0については、S-MU2000のRCP2 parser実装と仕様・サンプルを別途照合する必要がある。

### 40.4 今後の調査

1. S-MU2000のRCP2 parserにおけるTrack Count 0の読み取り位置・fallback・track走査数を確認する。
2. RCP2のTrack Count 0を含む実ファイルまたは信頼できるfixtureを探し、36 track分の実データが存在するかを確認する。
3. G36ではMDPlayerの「0/不正値→18」とS-MU2000の動作一致を保持し、実サンプルまたは一次資料で追加確認する。
4. ValleyBell/MidiPlayerの共通0→36処理は、コメントとfileVer別の入力幅の不整合として記録し、G36仕様の根拠に使わない。
5. 今回の結果は公開ソースの静的読解であり、実行結果・実機挙動の確認ではない。
6. 今回もRCP実装のコード変更・移植・ライセンス変更は行っていない。BSD-3-Clause維持可能性とGPL参照コードの来歴評価は未解決のまま維持する。


## 41. RCP2 Track Count 0の追加比較 — 形式資料・S-MU・rcm2smf

### 調査対象・取得根拠

- ValleyBell/MidiConverters `RCPFormat.txt`
  - blob SHA: `be56c5f7953e8529ccd583d34c12ba47f6cd4ed8`
- S-MU2000 `src/rcp.cpp`
  - branch: `feature/rcp2-parser-skeleton`
  - blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`
- shingo45endo/rcm2smf `rcm_converter.js`
  - blob SHA: `66ff9d5f378c52d641ac39d467afcf50762e3d12`
- 今回は公開資料・ソースの静的読解。RCP2実ファイルのTrack Count 0を用いた実行比較は未実施。

### 41.1 RCPFormat.txtの記述

RCP2 header offset 0x1E6のTrack Countについて、RCPFormat.txtは次の値を記載している。

- 0: RCP v0
- 0x12: RCP v1
- 0x24: RCP v2

この記述は0を単純な「0 tracks」としてではなく、RCP v0という形式/版の識別値として説明している。ただし、RCP v0で実際に何トラックを走査すべきか、0が18/36のどちらを意味するかまでは、この箇所に明記されていない。

### 41.2 S-MU2000 RCP2 parser

`src/rcp.cpp` の `parse_header` はoffset 0x1E6の1 byteを読み、0なら18へ置き換える。

`parse_tracks` はheader.track_count回だけtrackを走査する。

したがって現行S-MU2000 RCP2 parserは、Track Count 0を18 tracksとして扱う。これはValleyBell/MidiConvertersおよびQB64の18 fallback、rcm2smfの18扱いと一致する。

### 41.3 rcm2smf RCP2 parser

`parseRcp()` はoffset 0x01E6を1 byteで読み、`maxTracks = (trackNum === 0) ? 18 : trackNum` とする。`parseRcp`のtrack loopはこのmaxTracksを上限にする。

したがってrcm2smfのRCP2 Track Count 0も18 tracksとして扱われる。これは「0のまま0 tracks」とした以前の比較表の記載を訂正する。section 36の「rcm2smf Track Count 0は0のまま」という評価はG36 parserについてのものであり、RCP2には適用しない。

### 41.4 RCP2実装比較の更新

| 実装 | RCP2 Track Count 0 |
|---|---:|
| MDPlayer RCP.cs | 36 |
| ValleyBell/MidiPlayer | 36 |
| ValleyBell/MidiConverters | 18 |
| QB64 | 18 |
| S-MU2000 | 18 |
| rcm2smf | 18 |

この比較から、RCP2では18扱いが複数実装で一致する一方、MDPlayerとValleyBell/MidiPlayerは36扱いである。後者2つは関連するValleyBell/MDPlayerの参照関係を含むため、独立した複数の証拠として数えない。

RCPFormat.txtの「0 = RCP v0」は版の識別を示すが、トラック数を明示していない。MDPlayerの36扱いが実ファイル構造と合うか、18扱いの実装がどの世代のファイルを想定しているかは未解決。

### 41.5 評価・次の確認

1. RCP2 Track Count 0について、S-MU2000の18 fallbackはValleyBell/MidiConverters、QB64、rcm2smfと一致する。
2. MDPlayer/ValleyBell MidiPlayerは36扱いであり、無視できない実装差である。
3. 形式資料の「RCP v0」は0値が版を示すことを補強するが、18/36のどちらが正しいかは決めない。
4. 次はRCP v0を明示的に扱うRecomposer旧版資料・サンプル・ソフトウェア挙動を探す。特に0値ファイルに実際に18本を超えるtrack領域が存在するかを確認する。
5. RCP2とG36のTrack Count 0は別々に扱う。G36ではMDPlayerの18 fallbackが確認済みであり、RCP2の36説をG36へ転用しない。
6. 今回も静的読解のみ。実行・再生・変換テストは未実施。コード変更・移植・ライセンス変更も行っていない。


## 42. 既存回帰fixtureの確認 — RCP2 Track Count 0とRCP3 User SysEx末尾F7

### 調査対象・取得根拠

- S-MU2000 `src/verify.cpp`
  - branch: `feature/rcp2-parser-skeleton`
  - blob SHA: `58792f729835e5eb0ab16da4d082fed2a8117ffb`
  - RCP2 parser fixture: 225–274行付近
  - RCP3/G36 player・User SysEx fixture: 2645–2715行付近
- S-MU2000 `src/rcp.cpp`
  - blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`
  - RCP2 Track Count読込: 91行付近
- S-MU2000 `src/rcp3.cpp`
  - blob SHA: `728d7beffd423aca83833864e65017f6320e2513`
  - RCP3 User SysEx slot読込・末尾F7 trim: 31–45行付近
- 今回はソースと既存fixtureの静的読解のみ。ビルド、テスト実行、実RCP/RCP3ファイルによる再現は未実施。

### 42.1 RCP2 Track Count 0のfixture範囲

`src/verify.cpp` のRCP2 parser fixtureでは、次を確認した。

- 合成ヘッダーのoffset `0x1e6` に0を設定する。
- `parse_header()` の結果が `track_count == 18` になることを検査する。
- 別の合成バッファに18個のtrack headerとFE終端recordを構築する。
- `parse_tracks()` が18 tracksを返し、各trackのsequenceがFE record 1件であることを検査する。

これはS-MU2000の0→18処理が、ヘッダー値の補正だけでなく18 track分の走査にも接続していることを示す回帰fixtureである。

ただし、入力はテストコードが生成した合成データであり、実際のRCP v0ファイルではない。18 trackを超える実データを含むRCP v0サンプル、Recomposer本体の動作、公式仕様による18/36の確定を示すものではない。section 41の未解決事項は維持する。

### 42.2 RCP3 User SysEx末尾F7のfixture範囲

`src/verify.cpp` の `check_rcp3_player()` は、合成G36ヘッダーのUser SysEx slotへ次のテンプレートを設定する。

`41 10 82 80 81 83 01 02 84 F7`

その後、イベント0x90からslot 0を呼び出し、期待するSysEx出力byte列との完全一致を検査する。

一方、`src/rcp3.cpp` のslot読込は、0x18-byte領域の末尾F7をすべて後退走査で除き、trimが発生した場合は長さを1 byte戻す。結果として末尾F7を最大1 byte保持する。

今回確認したfixtureには末尾F7が1 byteだけ存在する。そのため、次の境界条件を区別するテストにはなっていない。

- 末尾F7が複数byte連続する場合
- 0x18 byte全体がF7の場合
- 末尾F7が存在しない場合
- F7が途中にあり、その後に非F7 byteがある場合

したがって、既存fixtureは通常の終端F7を含むテンプレートがSysExへ展開されることを検査するが、ValleyBellの `GetTrimmedLength(..., 0xF7, 1)` と同じ境界動作を検証したとはいえない。

### 42.3 ライセンス調査上の評価

- User SysEx trimの具体的な類似は、ValleyBell側に先行実装が存在し、仕様書のpadding説明だけでは「末尾を1 byte残す」という選択まで直接規定されていないため、引き続き注意を要する。
- S-MU2000側のfixtureは単一終端F7の通常ケースのみであり、複数padding F7に対する独立した設計判断・実データ上の必要性を裏付けていない。
- 今回のfixture確認は、コードの由来やコピーの有無を証明しない。テストが通ることと、アルゴリズムの独立性・BSD-3-Clause適合性は別問題である。
- RCP2 Track Count 0のfixtureも合成データであり、RCP v0の実仕様を確定する根拠にはしない。

### 42.4 次の確認事項

1. RCP3 User SysExの末尾F7について、0個・1個・複数個・全領域F7の合成fixtureが既存テストにないことを記録し、必要なら今後のテスト追加候補とする。今回、ソース変更は行わない。
2. 実G36サンプルのUser SysEx slotを直接byte-levelで取得できる場合に限り、実データのpadding形態を確認する。
3. RCP2 Track Count 0は、実RCP v0ファイルまたは信頼できるRecomposer挙動資料が得られるまで18/36の最終判断を保留する。
4. User SysEx trimの由来については、実装時の作業記録・会話ログなど直接の開発経緯資料が得られない限り、類似の確認と由来の立証を混同しない。
5. 今回は静的読解のみ。実行テスト・コード変更・ライセンス変更は行っていない。


## 43. RCP3 User SysEx末尾F7 trim — ValleyBell初回公開コードとの具体的アルゴリズム一致

### 調査対象・固定情報

- ValleyBell/MidiConverters `rcp2mid.c`: 初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e`（2019-05-28）、初回blob SHA `6b37fc623c97598c3d1102e5dece2c6382c01f42`。
- ValleyBell/MidiConverters `RCPFormat.txt`: 同commit、初回blob SHA `44bfe658e491f5d4f445d312f598b4afd7e76578`。
- S-MU2000 `src/rcp3.cpp`: branch `feature/rcp2-parser-skeleton`、現行blob SHA `728d7beffd423aca83833864e65017f6320e2513`、初回追加commit `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）。
- rcm2smf `rcm_converter.js`: 今回取得した公開masterを静的読解。過去に記録したblob SHA `66ff9d5f378c52d641ac39d467afcf50762e3d12` はcommit refとして取得できなかったため、今回の比較は取得時点のmaster内容に限定。

### 43.1 ValleyBellの処理

ValleyBellの初回公開commitに、User SysEx payloadの長さを `GetTrimmedLength(0x18, data, 0xF7, 0x01)` で決める処理と、その汎用helperがすでに含まれている。helperは末尾からtrim対象byteを走査し、trimが発生した場合に長さを1 byte戻す。User SysEx slot読込はRCP2/RCP3別のheader解析分岐の後に共通処理として配置され、RCP3 header branchも同じslot読込へ到達する構造である。

### 43.2 仕様書が明示すること・しないこと

初回commitのRCPFormat.txtはRCP3.0 headerのUser SysEx領域がoffset B18にあり、各slotのSysEx dataは18h bytesでF7 paddingされると記載する。一方、末尾F7列を全てtrimした後に1 byteだけ戻すという格納長計算までは明記していない。仕様との整合は確認できるが、このアルゴリズムだけが唯一の実装方法として要求されるとはいえない。

### 43.3 S-MU2000との一致と公開履歴

S-MU2000 `src/rcp3.cpp` は各0x18-byte payloadについて、lengthを0x18で初期化し、末尾F7が続く間lengthを減らし、trimが発生した場合に1を加え、該当範囲をvectorへ格納する。これはValleyBellの `GetTrimmedLength(..., 0xF7, 1)` と境界条件を含めて同じ動作である。

GitHub公開履歴上、S-MU2000の `src/rcp3.cpp` はcommit `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）で新規追加され、今回のtrim処理は初回diffにすでに含まれていた。ValleyBellの同等処理は2019-05-28の初回公開commitに存在する。これは公開履歴上の先行とアルゴリズム一致を示すが、S-MU2000側が実際にコードを参照・翻訳・移植したことまでは証明しない。

### 43.4 rcm2smfとの比較

今回取得したrcm2smf公開masterでは、RCP2/G36 header parserはUser SysEx bytesをsliceとして保持し、ValleyBellと同じ末尾F7 trim関数は確認できなかった。後段の `convertSysEx` はpayloadを走査して最初のF7で終了し、最後にF7を追加する。これは出力上のSysEx終端を正規化する処理であり、header読込時にpayloadの長さを決めるValleyBell/S-MU2000のtrim手順とは実装段階・方法が異なる。

### 43.5 暫定評価と限界

- 本件は公開仕様に書かれたデータ形式が同じというだけでなく、具体的なtrimアルゴリズムまで一致するため、ValleyBell由来の可能性を検討する優先度が高い。
- ただし、この処理は「末尾paddingを除き、SysEx終端を1 byte保持する」という短い機能的処理であり、仕様から独立に導かれた可能性も残る。
- 現時点で確認できたのはアルゴリズムの一致と公開履歴上の先行関係であり、逐語コピー、翻訳、派生物該当性、開発時の実際の参照元は未確認。
- コメント `retain one terminating F7` は意図の説明であり、出典表示ではない。
- これだけでGPLv2違反やBSD-3-Clause維持不可と法的に確定しない。逆に、独立実装とクリアランス済みとも判断しない。
- rcm2smfはValleyBellが参考にしたと明記しているが、今回確認したrcm2smfのheader parsingはこのtrimアルゴリズムと異なる。三者の関係を混同しない。

### 43.6 次の確認事項

1. S-MU2000 RCP3 parserの実装時に、このtrim処理を採用した直接の出典・会話・作業記録が残っているか確認する。
2. RCPFormat.txtのF7 padding記述だけから、この処理の仕様上の必然性があるかを検討する。
3. 実G36サンプルのUser SysEx slotでF7 padding形態を確認する。実データは処理の必要性を補強するが、コード出自の直接証拠ではない。
4. 法的判断が必要な場合は、処理の短さ・機能性・表現の選択肢・開発経緯を含めて専門家に確認する。
5. 今回は公開ソース・Git履歴の静的読解のみ。コード変更、ビルド、テスト実行は行っていない。


### 43.7 RCPFormat.txtの独立性に関する補足

- ValleyBell/MidiConvertersの初回公開commit `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e` は、`rcp2mid.c` と `RCPFormat.txt` の両方を同じcommitで新規追加している。
- `RCPFormat.txt` はValleyBell/MidiConvertersリポジトリにある第三者の形式解析資料であり、今回確認した範囲ではCOME ON MUSIC公式の仕様書であることを示す根拠はない。
- したがって、同資料の「F7 padding」記述を、ValleyBell実装とは独立した公式仕様の裏付けとして数えない。形式理解の参考資料ではあるが、独立した一次資料とは扱わない。
- この点により、F7 paddingの一般的な形式根拠と、末尾F7を1 byte残す具体的アルゴリズムの由来は、いずれも追加の独立資料がない限り未確定である。


## 44. TiMidity++のUser SysEx処理 — 同じ出力目的を別の方法で実現する実装例

### 取得資料

- TiMidity++ Debian Sources `timidity/rcp.c`
- Package snapshot: `timidity 2.10.4-2.2`
- Source URL: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c
- 該当箇所: User SysEx header読込（概ね1715–1727行）、0x90..0x97イベント（2028–2045行）、`preprocess_sysex`（2785–2824行）。
- 今回はソースコードの静的読解のみ。TiMidity++のライセンス本文・当該処理の開発履歴・S-MU2000との参照関係は調査していない。

### 44.1 処理方式

TiMidity++は各User SysEx slotの24 bytesをそのまま配列へ読み込む。0x90..0x97イベントでは24 bytesを一時バッファへコピーし、その直後にF7を追加して `preprocess_sysex` へ渡す。

`preprocess_sysex` はpayloadを先頭から走査し、最初のF7で終了する。その後、出力へF7を1 byte追加する。

したがって、header parse段階で末尾F7 paddingをtrimして格納長を短縮するValleyBell/S-MU2000方式とは異なる。最終的にはF7終端を持つSysExを生成するが、入力slotのpaddingは後段で無視される。

### 44.2 ライセンス調査上の意味

- F7 paddingを含む固定長User SysEx slotから、最終的に終端F7を1 byteだけ持つSysExを生成する方法は、header時点でtrimする方式だけではない。
- TiMidity++の実装は、同じ機能目的を別の段階・別の処理で実現する具体例となる。これにより「末尾F7を1 byte残す」結果が機能要件から独立に導かれうることを示す補助材料にはなる。
- ただしTiMidity++の実装がS-MU2000より独立した開発であること、またS-MU2000の開発時に参照されたかは今回未確認。独立性や由来の証明には使わない。
- 本資料は挙動比較のための参照であり、TiMidity++のコードをS-MU2000へ取り込んだり、ライセンス適合性を判断したりしたものではない。

### 44.3 暫定評価

ValleyBellとS-MU2000の具体的なtrim-lengthアルゴリズム一致は引き続き記録する。一方で、F7 paddingを除外してSysEx終端を1 byteに正規化するという機能目的自体は、別の実装方式でも達成できる。したがってアルゴリズム一致の重要性は維持しつつも、それだけで派生物やコピーと判断することはできない。

### 44.4 次の確認事項

1. TiMidity++の当該処理がいつ導入されたか、公開履歴で確認できる場合は確認する。
2. S-MU2000のRCP3 parser開発時にTiMidity++を参照した記録があるかは、直接資料が得られない限り未確認のままとする。
3. 今回は静的読解のみ。コード変更・ビルド・テスト実行は行っていない。



## 45. TiMidity++ User SysEx処理のライセンス・公開履歴補足

### 45.1 ライセンス表示

- TiMidity++公式サイトは、TiMidity++がGNU GPLの条件で配布されると説明している。
- Debian Sourcesの `timidity/rcp.c`（snapshot `2.10.4-2.2`）のファイル先頭には、GNU GPL version 2 or (at your option) any later version と明記されている。
- GitHub上のTiMidity++公開ミラー `geofft/timidity` でも、`timidity/rcp.c` の先頭に同じGPLv2-or-later表示がある。取得時のblob SHAは `bbc1a0a3179e0f4521c92717b077ae2d7e1439ed`、参照branchは `cvs`。
- よって本比較対象はGPLv2-or-laterのコードである。S-MU2000へコードを取り込んだ事実はなく、挙動の比較資料としてのみ扱う。

### 45.2 公開履歴の確認範囲

- `geofft/timidity` の公開履歴で、RCP関連のcommit messageとして `7c3d920916266a87cae0c8ae5b41ee7f40823440`（2003-10-11、「RCP tempo gradation is supported」）を確認した。これはtempo gradation対応の変更であり、User SysExのF7処理の初出を示すものではない。
- `25ae1e7ec13435d2f90c455c64e14ba4913c6fe0`（2003-12-24）のdiffにはsystem exclusive message関連の変更が含まれる。ただし、確認したdiffは主にSysExイベント処理・再生側の変更であり、現在確認できるUser SysEx slotの24-byte読込と `preprocess_sysex` による最初のF7での終了処理が、このcommitで初めて導入されたとは確認できない。
- 今回のGitHub commit検索で得られた履歴だけでは、当該User SysEx処理の最初の導入commit・日付を特定できなかった。TiMidity++の処理がS-MU2000より先に存在したことは現行の公開資料から確認できるが、具体的なtrim相当処理の独立した開発時期までは未確定。

### 45.3 暫定評価

- TiMidity++は、User SysEx slotをheader段階でtrimせず、後段でF7まで処理する別方式の実例である。
- TiMidity++もGPL対象であるため、これをValleyBellから独立したBSD向けコード出典として扱うことはできない。今回の目的は処理方式の比較に限る。
- TiMidity++の存在は、同じ出力目的に複数の実装方式があることを示すが、ValleyBellとS-MU2000の具体的trimアルゴリズム一致の由来を説明しない。
- S-MU2000開発時にTiMidity++を参照したか、また同実装がValleyBell等から独立して開発されたかは未確認。

### 45.4 参照資料

- TiMidity++ project information: https://timidity.sourceforge.net/
- Debian Sources `timidity/rcp.c`, snapshot `2.10.4-2.2`: https://sources.debian.org/src/timidity/2.10.4-2.2/timidity/rcp.c
- GitHub mirror `geofft/timidity`, `timidity/rcp.c`: https://github.com/geofft/timidity/blob/cvs/timidity/rcp.c
- Commit `25ae1e7ec13435d2f90c455c64e14ba4913c6fe0`: https://github.com/geofft/timidity/commit/25ae1e7ec13435d2f90c455c64e14ba4913c6fe0
- Commit `7c3d920916266a87cae0c8ae5b41ee7f40823440`: https://github.com/geofft/timidity/commit/7c3d920916266a87cae0c8ae5b41ee7f40823440

今回も静的読解・公開履歴確認のみ。TiMidity++コードの取り込み、S-MU2000ソース変更、ビルド、テスト実行は行っていない。


## 46. 初期調査報告書 #01〜#10・中間引き継ぎ資料のライセンス観点確認

### 46.1 確認した資料

対象は初期調査リポジトリ `pikachu364/S-MU2000-RCP2-research` の `main` branch。

- `README.md`（blob `e26f7005137faf933158143fc726754f017f038d`）
- `PROGRESS.md`（blob `c28ab86dcbf1cfe70281e7a503d087fec3d4de2e`）
- `doc/RCP2_FORMAT_NOTES.md`（blob `f1d37520fec9326ba16084ee32949036cabfea19`）
- `reports/調査報告書 #01.md`（blob `f8fa2dc406b9dd6254d66e167b3645e237487235`）
- `reports/調査報告書 #02.md`（blob `adcb5820a4c2cd1dd81297bdc1a3fe07d0889309`）
- `reports/調査報告書 #03.md`（blob `5a4e496fa827aa072fb0c4c06bfb8082f66c793f`）
- `reports/調査報告書 #04.md`（blob `8307396c677da3f5f2aea9a07ec93e76360dfcb0`）
- `reports/調査報告書 #05.md`（blob `7f46327bf43cf3dab2962ba9a2f7d0f7a403758d`）
- `reports/調査報告書 #06.md`（blob `595f619c80b0a47c4b2638b5594c287e9cb4aa91`）
- `reports/調査報告書 #07.md`（blob `8f480453bcf098d691c51ca548634a0b20002f6a`）
- `reports/調査報告書 #08.md`（blob `e02e7445da6eb00ce7e8a6cd321fd203bc25f741`）
- `reports/調査報告書 #09.md`（blob `047d8fd4f72f769dbab6e88cfe6eb103af5b929b`）
- `reports/調査報告書 #10.md`（blob `bea67ef9f8456a66b668009b057a43a191171d91`）
- `reports/# S-MU2000 RCP2再生対応 調査途中経過・引き継ぎ報告書.txt`（blob `5188ef96e158a5358daf3ce9d11ab0b09bc236dc`）

GitHub Contents APIでファイルを取得し、ライセンス・コードの由来・参照関係に関係する語句と該当箇所を中心に確認した。全資料の全行を逐語的に再監査したという意味ではない。

### 46.2 初期方針として確認できたこと

README / PROGRESS / RCP2_FORMAT_NOTESには、次の方針が明記されている。

- 既存の変換ツール・プレイヤーは挙動比較の参考資料として扱う。
- 既存コードをコピーする前提にはしない。
- コードを再利用する場合は、先にライセンス条件を確認する。
- 既存ツールの出力や挙動を参考にする場合も、入力と出力を記録し、推測を仕様として断定しない。
- 初期対象はRCP2であり、RCP3/G36は確認できた根拠なしに対応済みと扱わない。

これは初期段階における文書化された開発方針である。独立実装を意図していたことを示す補助的な経緯資料にはなるが、実際に作成された全コードが独立していること、特定のコードを参照していないこと、またはライセンス義務が発生しないことを証明しない。

### 46.3 報告書群の主な対象とライセンス調査上の位置づけ

今回確認した範囲では、#01〜#10は主にgearmulator等のRCP対応アーキテクチャ、S-MU2000へのMIDIイベント接続、タイミング境界、実装・テスト構成を調べた技術報告書である。

- #01はgearmulatorのRCP対応、RCPイベント解釈、ループ処理等の調査。
- #04はgearmulatorのRCPファイル読込からMIDI Player・音源処理までの経路調査。
- #07はRCP由来イベントがMIDI byte列へ変換され、S-MU2000側へ接続される境界の調査。
- #02〜#03、#05〜#06、#08〜#10も、今回確認した見出し・該当箇所では主として実装構造、MIDI処理、タイミング、統合上の課題を扱っている。

今回の選択的確認範囲では、これらの報告書からValleyBell GPLコードをS-MU2000へ取り込んだ、または取り込んでいないと直接立証する記録は見つけられなかった。技術的な参考実装を比較していた事実と、ソースコードの由来は別の問題として扱う。

### 46.4 Glosa / rcm2smf / CVS.EXEに関する中間引き継ぎ記録

中間引き継ぎ報告書には、Glosaの変化テーブルについて、コードコメント上で `rcm2smf` に由来し、さらにRecomposerの `CVS.EXE` に由来すると説明されている、という記録がある。

この記述が示す対象はGlosaの変化テーブルに関する由来説明であり、S-MU2000のRCP parserやValleyBellの `rcp2mid.c` の由来を直接示すものではない。また、今回の確認は引き継ぎ文書に記録された説明の確認であり、Glosa側の該当コード・コメント・各ソースの履歴を独立に照合したものではない。

したがって、現時点では「Glosaの該当テーブルについて、引き継ぎ資料がそのような由来説明を報告している」と記録するにとどめる。S-MU2000のコード由来の証拠として転用しない。

### 46.5 BSD-3-Clause / GPL互換性の説明を再確認

GNU GPL FAQは、広告条項を含む旧BSDライセンスがGPLと互換でない理由を説明し、広告条項を除いた revised BSD はその問題がないと説明している。またGPLv2本文 §2(b) は、GPL対象プログラムまたはその一部を含む派生作品を配布する場合、作品全体をGPL条件で許諾する旨を規定する。独立した別作品の単なる集合は同条の対象と区別される。

このため、次のように方向を分けて説明する。

- BSD-3-ClauseのコードをGPLプロジェクトへ取り込むことができる、という互換性の説明。
- GPLコードをS-MU2000へ取り込んだ場合に、S-MU2000全体をBSD-3-Clauseだけで配布し続けられるか、という別の問題。

前者が成り立つことは後者を許可するものではない。ValleyBellの `rcp2mid.c` は既調査のとおりGPLv2（確認したLICENSE本文にor-later指定なし）であり、実際のコード取り込み・翻訳・派生作品該当性が確認された場合は、その具体的範囲と配布条件を個別に検討する必要がある。ライセンスの一般説明だけで、S-MU2000の個別実装が派生作品かどうかを決めることはできない。

参照:
- GNU GPL FAQ（旧BSD広告条項とrevised BSDの説明）: https://www.gnu.org/licenses/old-licenses/gpl-2.0-faq.html#OrigBSD
- GNU GPL v2 §2（配布条件・派生作品・独立した別作品の区別）: https://opensource.org/license/gpl-2.0

### 46.6 暫定評価・限界

1. 初期調査時点で、既存ツールを挙動比較の参考に限定し、コード再利用前にライセンスを確認する方針が文書化されていた。
2. 初期報告書群の主眼は技術的なRCP対応・MIDI接続調査であり、今回の選択的確認範囲からS-MU2000のコード出自を確定できる資料は得られなかった。
3. Glosaの変化テーブルに関する由来説明は、S-MU2000の実装の出典を示す証拠ではない。
4. これらの初期資料は、ValleyBellとのUser SysEx trimアルゴリズム一致に関するsection 43の評価を覆さない。
5. 「初期方針が独立実装だった」ことと「個々のコードが独立に書かれた」ことを混同しない。逆に、類似した処理があるだけでコピーと断定しない。
6. BSD-3-Clause / GPLの一般的な互換性説明は方向性を持つ。BSDコードをGPL側に取り込めるという説明を、GPLコードをBSD単独配布へ取り込める根拠として使わない。

### 46.7 次の確認事項

1. Glosaの該当変化テーブルとコメント、rcm2smf側の該当テーブル、CVS.EXEに関する一次資料を、S-MU2000の実装由来とは分離して確認する。
2. 初期調査の残り資料について、開発時の参照先・コード出典・コピー禁止方針の具体的な適用範囲を追加確認する。
3. S-MU2000のRCP実装初出commitで参照コメントが存在する事実と、実際のコード表現の一致・差異を関数単位で照合する。
4. User SysEx trimについては、ValleyBell以外の独立した一次資料または実装時の直接記録が得られるかを優先する。

今回もGitHub資料の静的読解と公開ライセンス資料の確認のみ。ソースコード変更、ビルド、テスト実行は行っていない。


## 47. RCP3初回実装差分・ValleyBellの公開ライセンス追加履歴の照合

### 47.1 比較した一次資料とコミット

- ValleyBell/MidiConverters 初回RCP実装コミット: `a4a3fcc14c5e5d1f3584b0d5ab94869fd5e25b0e`（2019-05-28）。`rcp2mid.c` と `RCPFormat.txt` が追加された。
- 同コミット時点の `rcp2mid.c` blob: `6b37fc623c97598c3d1102e5dece2c6382c01f42`。
- ValleyBell/MidiConverters の GPL LICENSE 追加コミット: `6426a6b6f997fa832561b94e0cdece5674c7007c`（2019-11-09）。commit message は `add LICENSE file / using GPL v2, with the consent of superctr`。
- 同コミットで追加された LICENSE blob: `d159169d1050894d3ea3b98e1c965c4058208fe1`。本文は GNU GPL Version 2。
- S-MU2000 RCP3 parser初回追加コミット: `9f90290347b96f7b5c02b96127b2fd6b12ffc436`（2026-11-06）。`src/rcp3.cpp` を新規追加。
- 同コミット時点の `src/rcp3.cpp` blob: `728d7beffd423aca83833864e65017f6320e2513`。

### 47.2 User SysEx末尾F7処理の初回差分比較

ValleyBell初回 `rcp2mid.c` では、User SysEx slot読込時に次の処理を使用する。

- 固定領域長0x18を対象に `GetTrimmedLength(0x18, ..., 0xF7, 0x01)` を呼ぶ。
- `GetTrimmedLength` は末尾から指定byteを走査してtrimし、trimが発生していて `leaveLast` が真なら1 byteを戻す汎用関数。

S-MU2000初回 `src/rcp3.cpp` では、同じ0x18-byte payloadに対して次の処理を直接記述している。

- lengthを0x18で初期化。
- 末尾byteがF7の間、lengthを減らす。
- 元の長さより短くなった場合、lengthを1増やす。
- payload先頭からその長さ分をvectorへ格納する。

両者は末尾F7の連続個数が0個・1個・複数個・全領域の場合を含め、保持される長さの境界動作が同じになる。S-MU2000はValleyBellの汎用helperをそのまま呼ぶのではなく、対象byteと領域長を固定した短い処理としてインライン化している。関数名や引数構成の逐語的一致はないが、処理順と境界条件の一致は残る。

これは単なる「SysEx終端がF7」という一般的な機能一致より具体的なアルゴリズム一致である。一方、処理は短く機能的で、形式上のF7 paddingを扱う際に独立して導かれた可能性も残る。初回diffだけでは参照・翻訳・複製の事実を確定できない。

### 47.3 初回実装内の「reference converter」コメント

S-MU2000の初回 `src/rcp3.cpp` には、track_countが0の場合に18へ補正する行に、次のコメントがある。

`legacy default used by the reference converter`

このコメントは、少なくともRCP3 track countのlegacy defaultについて何らかの「reference converter」の挙動を参照していたことを示唆する。ただし、コメントはconverter名を明記していない。

ValleyBell初回 `rcp2mid.c` は、RCP2とRCP3のheader解析後にtrack countを共通処理し、0の場合に36を設定するコードを含む一方、同じ周辺コメントではG36の不正値は18へfallbackすると記述している。実コードの0→36とコメント上のG36 fallback 18には差がある。したがって、S-MU2000の「reference converter」がValleyBellの `rcp2mid` であるとは、このコメントだけから特定できない。MDPlayer等の別実装も候補となる。

このコメントは「S-MU2000開発時に外部converterを全く参照していなかった」という仮説を弱めるが、参照先の特定や、User SysEx trim処理の参照元を示す直接証拠ではない。track countの参照とUser SysEx trimの由来を混同しない。

### 47.4 ValleyBellのGPL LICENSE追加時期

GitHub上で確認した公開履歴では、ValleyBell/MidiConvertersのRCP実装追加コミット（2019-05-28）時点で、リポジトリrootの `LICENSE` は存在せず、同commitをrefとしてContents APIから取得すると404となった。

その後、2019-11-09のcommit `6426a6b6f997fa832561b94e0cdece5674c7007c` でrootの `LICENSE` が追加され、commit messageは「using GPL v2, with the consent of superctr」と明示する。追加されたLICENSE本文はGPL Version 2である。現在のGitHubリポジトリ表示もGPL-2.0としている。

したがって、公開履歴からは次を区別する。

1. 2019-05-28の初回RCP実装追加時点では、少なくともrootのLICENSEファイルによる明示的なライセンス表示は確認できない。
2. 2019-11-09には、GPLv2のLICENSEファイルが追加された。
3. S-MU2000のRCP3初回実装は2026-11-06であり、その時点より前にValleyBell/MidiConvertersがGPLv2表示となっていたことは確認できる。
4. 初回公開commit時点で別途どのような許諾・合意があったか、2019-11-09のLICENSE追加が過去の公開コードにどのように適用される意図だったかは、公開履歴だけでは完全には確定できない。commit messageの「with the consent of superctr」は記録するが、許諾の対象範囲や法的効力を推測で補わない。

GitHubの一般説明では、ライセンスが付されていない公開コードはデフォルトの著作権法の対象となり、公開・閲覧可能であること自体は自由な再利用許諾を意味しないとされる。ただし、この一般説明を特定の過去commitの権利関係にそのまま当てはめて結論づけず、後日のLICENSE追加と当事者間の許諾可能性を別途扱う。

### 47.5 暫定評価の更新

- ValleyBellのGPLv2 LICENSE追加は2019-11-09、S-MU2000 RCP3初回実装は2026-11-06であり、S-MU2000の実装時点ではValleyBellリポジトリにGPLv2の明示的LICENSEが存在していた。
- S-MU2000初回コードは、ValleyBellのUser SysEx trim処理と具体的な境界動作が一致する。汎用helperの呼び出しを、特定条件に特化したインライン処理へ置き換えた形である。
- S-MU2000初回コードには「reference converter」への言及があるが、対象はtrack countのlegacy defaultで、converter名は不明。ValleyBellのRCP2MIDと断定できないうえ、ValleyBell実装の該当箇所には0→36という差もある。
- これらを合わせると、開発時に外部converterを参考にした可能性は前回より高く評価する。ただし、User SysEx trim処理をValleyBellから参照したという直接の出典記録、コード複製の証拠、派生物該当性の確定には至らない。
- BSD-3-Clauseを維持できるかどうかは依然未確定。実際の参照元、処理の表現上の選択肢、実装経緯、著作権法上の評価を分けて検討する必要がある。

### 47.6 次の確認事項

1. S-MU2000開発時に「reference converter」と呼んでいた具体的ツールを、既存の開発記録・issue・commit message・調査メモから特定できるか確認する。
2. ValleyBell以外の候補（MDPlayer等）のG36 track_count 0→18処理を、該当時点の履歴で照合する。
3. User SysEx trimの実装経緯について、RCP3 parser作成時の直接資料が残っていないか調べる。
4. ValleyBell LICENSE追加commitの本文・履歴を踏まえ、2019-05-28時点のコードの許諾に関する不確定事項を保持する。commit message以上の合意内容を推測しない。

今回もGit履歴・ソース・ライセンスファイルの静的確認のみ。S-MU2000のソースコード変更、ビルド、テスト実行は行っていない。


### 47.7 ValleyBell/MidiPlayerのRCPLoader.cppとの補足照合

追加でValleyBell/MidiPlayerの `RCPLoader.cpp`（commit `f878ba19cbf0a7bf332822c53f023a1c657873ea`、blob `deddcb1dd3475f1d6026ed81a3ed6c8fd67ea963`）を確認した。

同ファイルのtrack count処理コメントは `MDPlayer/RCP.cs` を明示的に参照し、RCPでは0を36 trackとして扱うこと、G36のinvalid値は18 trackへfallbackすることを説明する。一方、実コードは `rcpInf.trkCnt == 0` の場合に無条件で36を設定するため、コメントが説明するG36 fallback 18とは一致しない。

この実装も、S-MU2000の `reference converter` コメントにある0→18という値と完全一致する根拠にはならない。むしろ、ValleyBell側の複数ファイルで「コメント上のG36 fallback 18」と「コード上の0→36」が並存することを示す。S-MU2000のreference converterの名称は未特定のままとする。

この比較はtrack countの挙動に限定され、User SysEx末尾F7処理の出典を示すものではない。


## 48. 「reference converter」の候補としてのMDPlayer照合

### 48.1 MDPlayerがRCP3.0を処理すること

対象: kuma4649/MDPlayer（default branch: stable）。

- MDPlayer/MDPlayerx64/Driver/RCP/RCP.cs はRCP2 header RCM-PC98V2.0(C)COME ON MUSIC とRCP3 header COME ON MUSIC RECOMPOSER RCP3.0 の両方を認識する。
- RCP3 headerの場合、CheckHeadStringがtrueを返し、getInformationHeaderはHeader_G36()を呼ぶ。
- Header_G36()は、header開始からoffset 0x208の1 byteを「トラック数」として読む。
- 読み取った値が18でも36でもない場合、18にfallbackする。
- 同じHeader_G36()内の処理で、G36/RCP3共通headerを読み進めている。従って、この18 fallbackはRCP3にも適用される。

現行stableで確認したファイルblob SHA: deddcb1dd3475f1d6026ed81a3ed6c8fd67ea963。
x64一本化commit 7f30ea607019df87ddd17203f788d2b6e48673ac は、旧パス MDPlayer/MDPlayer/Driver/RCP/RCP.cs を現行パスへrenameしたことをGitHub commit metadataで確認。親commit 599ed83c99183e088b0e3aef6d4039970bb45019 の旧パスでも同じ18 fallbackを確認した。従って、現行パスへの移動によって初めて追加された処理ではない。

### 48.2 S-MU2000との対応

S-MU2000の初回RCP3 parser（commit 9f90290347b96f7b5c02b96127b2fd6b12ffc436）は、header offset 0x208からtrack countを読み、値0の場合に18へfallbackする。

MDPlayerはoffset 0x208の1 byteを読み、値が18/36以外なら18へfallbackする。従って、両実装は少なくとも次の点で対応する。

- 対象形式: RCP3.0
- track count field: header offset 0x208
- 0値に対する結果: 18 tracks

ただし、実装全体の挙動は同一ではない。

- MDPlayer: 18または36以外の全値を18へfallback。
- S-MU2000: 0だけを18へfallbackし、36超をエラーとする。1〜17および19〜36は受け入れる。
- MDPlayer: 1 byte読込。
- S-MU2000: le16による2 byte読込。

よって、S-MU2000のコメント「legacy default used by the reference converter」がMDPlayerのRCP3 header処理を指すという仮説は、今回の比較により具体的な根拠を得た。特にRCP3 header認識、offset 0x208、0→18の組み合わせは有力な対応関係である。

ただし、コメントはMDPlayerという名前を明記していない。作者の意図を直接確認できる開発記録も未発見であるため、現段階では「最有力候補」とし、確定した参照元とは記載しない。

### 48.3 MDPlayerのライセンスとBSD-3-Clauseへの影響

MDPlayer rootのLICENSE.txtはGNU GPL Version 3であり、READMEもMDPlayerをGPLv3に準ずるものとしている。

従って、reference converterがMDPlayerを指す可能性が高まったことは、ValleyBellだけでなくGPLv3プロジェクトもRCP3実装時に参照された可能性があることを意味する。

ただし、現時点で確認した一致は、短いheader field処理（特定offsetのtrack countを読み、0/invalid時に18とする）の機能的対応である。MDPlayerの関数本体、コメント、変数名、制御構造をS-MU2000が複製したという証拠は確認していない。したがって、この比較のみでGPLv3コードの取り込みや派生物該当性を結論づけない。

ValleyBellのRCPFormat.txtがMDPlayerをコマンド一覧の参考として明示している事実は、ValleyBell→MDPlayerの参照関係を示すが、S-MU2000→MDPlayerの参照を直接証明しない。

### 48.4 調査結果と残る確認事項

- 「reference converter」の候補は、従来の不特定な状態からMDPlayerが最有力候補へ進んだ。
- 理由は、MDPlayerがRCP3 headerを認識し、同じoffset 0x208のtrack countを読み、0/invalid時に18へfallbackする具体的実装を持つため。
- S-MU2000の処理はMDPlayerより狭いfallback条件であり、1〜17 / 19〜36の扱いも異なる。完全な処理一致ではない。
- MDPlayerはGPLv3。ValleyBell/MidiConvertersはGPLv2 LICENSEを後日追加。両者のソースコードがS-MU2000へ取り込まれた証拠は、今回も確認されていない。
- コメントの参照先がMDPlayerであると作者が確認できる開発メモ、issue、PR、commit message等は未発見。
- 次は、S-MU2000-private-dataおよびRCP2 researchの履歴・メモでMDPlayerへの言及がないか、また初回RCP3実装commit前後の作業記録がないかを確認する。既存記録に見つからない場合は、コメントと実装対応に基づく推定として保持する。

今回も公開ソース・Git履歴・ライセンスファイルの静的確認のみ。S-MU2000ソースコード変更、ビルド、テスト実行は行っていない。


## 49. 「reference converter」のプロジェクト内用法とValleyBell/MDPlayerの関係を再評価

### 49.1 S-MU2000の既存開発記録での呼称

S-MU2000-private-dataの既存引き継ぎ文書を確認した。

- 2026-10-29のRCP2開発引き継ぎは、ValleyBell/MidiConvertersを明示的に「参照コンバーター」と呼び、E7処理を比較対象としている。
- 2026-10-30の引き継ぎは、ValleyBell/MidiConvertersとrcm2smf.jsを並べて独立実装の比較対象としている。
- 2026-10-31の引き継ぎは「参照コンバーターは比較・調査対象であり、実装コードをそのままコピーしない」と記録している。
- RCP2 researchのREADME/PROGRESSも、既存ツールは挙動比較の参考とし、既存コードをコピーする前提にせず、利用する場合はライセンスを確認して独立実装するという当初方針を記録している。

従って、S-MU2000プロジェクト内の既存用法に照らすと、コードコメントの「reference converter」はValleyBell/MidiConvertersを指す可能性が相応にある。ただし、これらの記録は主にRCP2調査の文脈であり、RCP3 parserのコメントが同じ対象を指すことを直接確定するものではない。

### 49.2 ValleyBell初回rcp2mid.cのtrack count処理

ValleyBell初回RCP実装commit（2019-05-28）のrcp2mid.cでは、RCP3 branchでtrack countをoffset 0x0208からReadLE16で取得する。S-MU2000初回RCP3 parserもoffset 0x0208からle16で取得する。

ValleyBellコードはMDPlayer/RCP.csを明示的に参照し、コメントで次の仕様理解を記録する。

- allowed values for trkCnt are 18 and 36
- RCP filesでは0も許され、36 tracksと仮定する
- G36 filesではinvalid valuesは18 tracksへfallbackする

ただし、同じValleyBellソースの直後の実コードは、fileVerによる分岐なしに if (rcpInf.trkCnt == 0) rcpInf.trkCnt = 36; を実行する。従って、G36/RCP3のtrack countが0の場合、コメントの「G36 invalid values fall back to 18」と実コードの0→36には食い違いがある。これはソース内のコメントと実装の不一致として記録し、どちらかを実行結果と断定しない。

### 49.3 参照元の推定を修正

前section 48では、MDPlayerを「reference converter」の最有力候補と評価した。しかし、プロジェクト内の過去文書がValleyBellを明示的に「参照コンバーター」と呼んでいること、およびValleyBell自身がMDPlayerのRCP.csをtrack countの根拠として記載していることから、MDPlayerを単独で最有力とするのは強すぎる。

現時点での整理は次のとおり。

1. プロジェクト内の呼称としての候補: ValleyBell/MidiConvertersが有力。過去のS-MU2000引き継ぎ文書で「参照コンバーター」と明記されている。
2. 18-track fallbackの実装候補: MDPlayerのRCP.csはRCP3 headerのoffset 0x208を読み、0/invalidを18へfallbackする。S-MU2000の0→18と機能的に一致する。
3. ValleyBellを介した間接関係: ValleyBell初回rcp2mid.cはMDPlayer/RCP.csをtrack countの参考として明示する。S-MU2000がValleyBellを参照した場合、18というlegacy defaultの理解にMDPlayerの知見が間接的に反映されている可能性もある。
4. 直接の出典記録: S-MU2000のRCP3 parserコメントがどの実装を指すか、User SysEx trimをどこから参照したかを直接示す開発記録は、今回確認した範囲では見つかっていない。

したがって、コメントの参照先はValleyBell、MDPlayer、または両者を含む調査知見のいずれもあり得る。MDPlayerが唯一の参照元とする根拠はない。ValleyBellのtrack countコメントと実コードの不一致も、由来判断を難しくする要素である。

### 49.4 既存メモの確認範囲と限界

今回、private-dataのREADME、RCP2開発引き継ぎ（2026-10-27〜11-01）、RCPCV/history.txt、RCP2 researchのREADME、PROGRESS、調査報告書#11、既存実装調査報告書、途中経過引き継ぎ報告書を確認した。

この範囲では、MDPlayerをS-MU2000が直接参照したと明記する記録は見つからなかった。一方、ValleyBellをRCP2の参照コンバーターと呼ぶ記録、既存ツールを挙動比較用に扱いコードコピーを前提としない方針は確認できた。

これは確認対象文書内での検索結果であり、過去チャット、未確認のissue/PR、未取得ファイル、開発者の記憶を含む完全な不存在証明ではない。

### 49.5 BSD-3-Clause評価への影響

- MDPlayerはGPLv3、ValleyBell/MidiConvertersはGPLv2 LICENSEを公開履歴上2019-11-09に追加している。
- 現時点で確認できたのは、RCP header fieldの読み取りとfallbackに関する短い機能的対応、および既存実装を比較対象としていた記録である。
- 既存文書の「コードをコピーしない方針」は開発意図を示すが、実装全体の独立性を証明しない。
- 反対に、挙動の一致や参照コンバーターという呼称だけでGPLコードの取り込み・派生物を証明することもできない。
- User SysEx末尾F7処理の具体的な境界動作一致は別の論点として残す。track countの参照元が特定されても、User SysEx trimの由来が自動的に決まるわけではない。

今回の追加確認も静的な文書・ソース・Git履歴の確認のみ。S-MU2000のソースコード変更、ビルド、テスト実行は行っていない。


## 50. RCPCVのG36 SysEx修正履歴とRCP3初回実装前の利用可能性

### 50.1 RCPCV資料から確認できた事実

S-MU2000-private-dataの `RCPCV/` に、RCPCV 1.12の配布資料、API説明、ヘッダ、C++ wrapper source、DLL/実行ファイル、および `history.txt` が保存されている。

- `rcpcv.txt` はRCPCVをRCP/R36/G36からSMFへの変換プログラムと説明し、著作権者を「ふみぃ」と明記する。文書末尾の日付は1998-06-09。
- 同資料はAPIの利用を自由とする一方、ソフトウェア本体の再配布はオリジナルアーカイブのまま、ソフトへの添付は原則不可、非営利転載は可、営利利用には許可が必要と記載する。
- `rcpcvdll.txt` はDLL単独での配布を許可しないと記載する。
- `history.txt` はversion 1.7および1.9で「SysExに余計なデータ F7 がくっつく」問題を修正したと記録し、version 1.9ではG36の場合と明記する。
- 保存されているのはDLLバイナリとAPI/wrapper資料であり、RCPCV変換本体のソースコードは今回確認できていない。wrapper sourceはDLL APIを呼び出す薄いラッパーであり、変換アルゴリズム本体とは区別する。

### 50.2 時系列について（section 51で訂正済み）

本節の旧記述はRCP3 parser初回commitを2026-11-06と誤認していたため撤回する。正確な履歴はsection 51を参照。RCP3 parser初回追加は2026-10-31、User SysEx F7 trim追加は2026-11-01 04:41:53 UTC、RCPCV資料追加は同日12:39:43 UTC、RCPCV MIDI出力追加は同日12:54:41 UTCである。したがってGit履歴上、RCPCV資料・出力はF7 trim実装後である。

### 50.3 ライセンス・由来評価への影響

- User SysEx末尾F7 trimの候補由来は、従来のValleyBell/MidiConvertersだけでなく、RCPCVのG36 SysEx余分F7修正履歴も含めて検討する必要がある。
- RCPCVのhistoryは「余分なF7を修正した」という機能上の問題を示すが、修正アルゴリズム、末尾F7を何個残すか、0x18-byte slotのtrim順序までは説明しない。
- RCPCVの出力MIDIが保存されていることは挙動比較の可能性を示すが、変換ログやRCP3実装時のメモがないため、S-MU2000がRCPCVを直接のreference converterとして扱ったとは確定できない。
- RCPCV資料の「API利用自由」はAPI利用に関する記述であり、変換DLLのコード・内部アルゴリズム・バイナリの自由な複製や再配布を許す一般的なオープンソースライセンスではない。BSD-3-Clauseでのコード再利用許諾と同一視しない。
- RCPCV本体のコード取り込み・翻訳・逆コンパイルを示す証拠は今回得ていない。バイナリを実行・解析したり、コードを逆アセンブルしたりはしていない。

### 50.4 現時点の結論（section 51で更新）

RCPCVはG36 SysExの余分なF7を修正した履歴を持つため、機能上の先行例としては関連する。ただしprivate-dataへの資料・出力追加はS-MU2000のF7 trim実装後であり、Git記録上は実装前の参照可能性を示さない。ローカルでの先行入手は未確認。ValleyBellとのアルゴリズム一致についてはsection 51を参照。


## 51. RCP3 parser・User SysEx F7 trim・RCPCV資料の正確なコミット時系列（section 50訂正）

section 50の「RCPCV資料・変換結果はRCP3 parser初回実装より前に存在」という記述は、RCP3 parserのファイル履歴と各コミット時刻を区別していなかったため不正確。以下の通り訂正する。

### 51.1 S-MU2000側の段階的な追加

- 2026-10-31 07:12:31 UTC — `1f42eecc1d65ed5b222f5da5530f034182e981d5` `Add RCP3.0 structural parser`。RCP3構造パーサとtrack count 0→18 fallbackを追加。User SysEx slotの解析・F7 trimはこの初回差分には含まれない。
- 2026-10-31 07:13:09 UTC — `cc50c1e26ec74ffa8b82c46724dff20e6745f5e2` track length boundaryを修正。
- 2026-11-01 04:41:53 UTC — `e160c5e43aa73b4ecd261ac8e18ce67729aa0d5f` `Parse G36 user SysEx header slots`。8つの0x30-byte slotを解析し、各0x18-byte payload末尾のF7を削り、条件付きで1つ戻す処理を追加。
- 2026-11-01 04:42:30 UTC — `60e0652d2ed568f22975983b559a253fd59c0755` 空payload（全バイトF7）の場合にも1つ残すよう条件を修正。
- 2026-11-06 05:09:21 UTC — `9f90290347b96f7b5c02b96127b2fd6b12ffc436` は別の後続追加コミットであり、RCP3 parserの最初の導入ではない。

### 51.2 RCPCV資料・変換結果のGit記録

- 2026-10-30 11:36:12 UTC — G36入力 `85SO018A.G36` を追加。
- 2026-11-01 12:39:43 UTC — `5915fb764ec7a7bf650c22fa3b8e0666e2f3f1e9` でRCPCVのhistory、説明書、DLL、EXE、header等を追加。
- 2026-11-01 12:54:41 UTC — `e3dcfce74dceffa2b7035517628dbcb725f7fa95` でRCPCV出力MIDIを追加。

したがって、GitHubに記録されたRCPCV資料の追加はS-MU2000のF7 trim追加より約7時間58分後、RCPCV出力MIDIの追加は約8時間13分後である。RCPCVのhistoryと出力MIDIをS-MU2000のF7 trim実装前にGit上で参照した、という説明は成立しない。ローカルに先行して存在した可能性は論理的には残るが、今回確認したGit履歴からは裏付けられない。

### 51.3 ValleyBellとのアルゴリズム比較

ValleyBell `rcp2mid.c` の `GetTrimmedLength(dataLen, data, trimChar, leaveLast)` は、末尾からtrimCharが連続する範囲を取り除き、`leaveLast` が有効で取り除いた範囲がある場合に1 byteを戻す。User SysEx slotでは `GetTrimmedLength(0x18, ..., 0xF7, 0x01)` を使用する。

S-MU2000の2026-11-01の実装も、0x18-byte payload末尾のF7を反復して除き、trimが発生した場合は1つ戻す。空payload時の境界条件は次のコミットで修正された。したがって、両者の処理はアルゴリズム上よく一致する。

この類似性と、10月末の開発記録でValleyBell/MidiConvertersが「参照コンバーター」と呼ばれていたことは、S-MU2000のUser SysEx処理がValleyBellの挙動を参考にした可能性を高める。ただし、短いアルゴリズムの一致と参照コンバーターという呼称だけでは、実際の参照、コード複製、翻訳、派生著作物性を証明しない。現時点でValleyBellコードの文字列・関数本体がコピーされた証拠はない。

### 51.4 結論の修正

- track count 0→18 fallbackは、10月31日のRCP3 parser初回コミット時点ですでに存在し、User SysEx trimやRCPCV資料追加より前である。既存開発記録で「参照コンバーター」と呼ばれていたValleyBellが、引き続き有力な参照候補。
- User SysEx F7 trimは11月1日04:41 UTCに別途追加。ValleyBell実装とのアルゴリズム一致がある。
- RCPCV資料と出力MIDIは同日12:39/12:54 UTCにGitへ追加されており、Git記録上はS-MU2000のtrim追加後。RCPCVを当該実装の直接参照元とする根拠は弱まる。
- ただしGitへのアップロード日時は、ローカルでの入手・参照日時を完全には証明しない。RCPCVを参照していないと断定もしない。
- BSD-3-Clause維持の可否については引き続き未確定。ライセンス結論はコード由来の追加証拠なしに変更しない。

## 2026-12-19 追加調査 — RCP2 parser不一致報告書とFC/FD修正履歴

### 参照した既存報告書
private-data リポジトリの `報告書/RCP2 パーサー不一致調査報告書.md`（ファイル名は結合文字を含むUnicode表現）を確認した。報告書はS-MU2000 RCP2 parserとValleyBellを参照実装とするMIDIイベント比較を記録している。

報告書記載の集計:
- sample-01 / BUTTFLY.RCP: parser側27,974、参照側27,974、完全一致。
- sample-02 / FC.RCP: 両側20,299、4件の不一致。
- sample-03 / WINGS_55.RCP: parser側74,366、参照側23,745。parser側が約3.13倍。
- sample-03の差分数67,870件という記載があるが、比較プログラムが個別イベント不一致をどう数えたかは別途確認が必要。
- sample-03ではトラックごとにイベント数の増減方向が異なる。

### 報告書の主要診断
報告書は `expand_fc_repeats()` において、FC参照先の展開中にFDをリピート終了・復帰位置として扱わず通常レコードとして通過させる点を有力原因として挙げていた。WINGS_55.RCPのトラック0では、FC参照先の後にあるFDを越えて次のFCまで進むため、参照側より長い範囲を展開する可能性が示された。

報告書にある「約8,193レコード」と「約4,492レコード」は診断シミュレーション値であり、MIDIイベント数4,505とは単位が異なる。これらを同一指標として比較しないこと。また、FC/FDだけでsample-03全体の不一致を説明できるかは報告書自身も未確定としている。

### Git履歴との照合で確認した重要事項
- 不一致調査報告書の追加commit: `ed52fdbb6fce3de2ad9728efb8222badf23b150a`、2026-10-26 08:00:19 UTC。
- FC/FD修正commit: `b7e3e5aacda81102c4c2ac8f10b433027a4a6c3d`、2026-10-26 08:33:13 UTC、message `Fix RCP2 FC reference return at FD`。
- 修正diffは `in_repeat && raw.code == 0xfd` の分岐を追加し、FDを出力後、repeat状態を解除し、`pc = return_pc` で開始FC直後へ復帰する処理を導入している。
- 追加コメントは「reference converter」がFC参照範囲内のFDを復帰点として扱うと明記している。
- 現行 `src/rcp.cpp` にもこのFD分岐が存在することを確認した（現行取得blob: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）。

したがって、この報告書は少なくともFC/FD修正前の不一致状態を記録した資料であり、その直後にValleyBell参照動作へ合わせる修正がGit履歴に残っている。現在のソースに同じ未修正状態が残っていると説明してはならない。

### ライセンス・独立性評価への意味
- 数値上のイベント列不一致は、修正前のS-MU2000と参照出力が同一でなかったことを示す実測記録として有用。
- しかし、不一致だけでコードの独立性や非複製を証明することはできない。
- むしろFC/FDの特定挙動については、修正commitが参照コンバーターの挙動を明示的に根拠として追加している。ここは「仕様・挙動を参考にした」ことの証拠であり、コード本文をコピーした証拠とは別である。
- 修正diffは短い条件分岐であり、現時点でValleyBellの具体的コード本体を複製したことを示すものではない。構造的・逐語的な由来は引き続き別途比較する。
- 報告書はイベント列比較であり、PCM波形や音声サンプル値の比較を示す資料ではない。聴感上同じ・PCM数値が異なるという論点の直接証拠として引用しない。

### 未解決・次の確認
1. 比較対象の「参照MIDI」が実際にどのValleyBellバージョン・設定で生成されたかを確認する。
2. sample-01/02/03のイベント比較ファイルと比較スクリプトを確認し、67,870件の数え方、イベント同一性のキー、差分の種類を確定する。
3. FC/FD修正commit後の各サンプル比較結果があるか探す。今回、修正後の再比較結果は確認していない。
4. FC/FD修正以外の差分が残るか、sample-02の4件の不一致の原因を特定する。
5. 数値差がイベント列、MIDIファイルbyte列、またはPCM波形のどれを指すか、各報告書の測定対象ごとに区別する。

今回の確認は既存文書・Git差分・現行ソースの静的確認のみ。ソースコード変更、ビルド、テスト実行は行っていない。

## 2026-12-19 追加照合 — MIDIイベント値の不一致と後続修正

### 比較ファイル本体で確認したsample-02の4件
private-dataの `sample-02/event-compare.txt`（blob `ef97316c31f59036fbe5cea0c8ccbe2d77e642fa`）を取得した。4件はいずれもtrack 6、tick 5135および5263の同時刻イベント2組である。

- tick 5135: parser `86 3C 00` → `B6 0B 7F`; reference `B6 0B 7F` → `96 3C 00`
- tick 5263: parser `86 3C 00` → `B6 0B 17`; reference `B6 0B 17` → `96 3C 00`

ここで `86 3C 00` はchannel 6のNote Off、`96 3C 00` はchannel 6のNote On velocity 0、`B6 0B xx` はchannel 6のExpression (CC11)。従って差は、ノート終了表現（Note Off status対Note On velocity 0）と、同tickのCC11/ノート終了イベントの順序にある。Note On velocity 0はMIDIでNote Off相当として扱われるため、音楽的な結果が近くてもイベントバイト列は異なる。これはユーザーが指摘した「聴感上は同じでも数値上は異なる」事例に合致する。ただし、音源実装やCC11の適用タイミングによって完全な聴感同一を一般化しない。

### 後続commitとの照合
- `744a181bcff222c2ca813dd9dcda0b0b0422fff8`（2026-10-26 23:02:02 UTC、`Match reference RCP2 note-off encoding`）は、出力を `0x80 | channel` から `0x90 | channel` に変更し、Note On velocity 0を使うようにした。diffコメントもreference converterとの一致を明記。
- `3bfb37c655c416763bb195959116644da09aa53d`（2026-10-27 02:50:05 UTC）は同tickのcontroller/noteイベント順を参照動作に合わせるpriority処理を追加。
- `c513cd491633192d2f406f96cd76c22efbeeac6c`（2026-10-27 03:36:01 UTC）は順序処理を限定し、無関係な同tickイベントの並べ替えを避ける形へ調整した。
- これらはsample-02比較ファイルが記録する不一致より後のcommitである。修正後にsample-02を再比較した結果は今回確認していない。

### sample-03 per-track表の訂正
報告書本文のsample-03 per-track表は、track 0/1以外の数値が、別のsample-01のイベント数と一致している。一方、sample-03の `event-compare.txt`（blob `db40d87015fadcd5b4aa7e57e93a5531bd438c11`）の実値は次のとおり:
- track 0..8: 8755, 11465, 4705, 7051, 10260, 3475, 2423, 22654, 3578
- track 9..17: 0
- 合計: 74,366対23,745、mismatch_count 67,870

したがって、sample-03の合計値は比較ファイルと整合するが、報告書本文のtrack 2以降のper-track表は採用しない。今後は比較ファイル本体の値を一次の集計として扱う。

### sample-01再確認
`sample-01/event-compare.txt`（blob `7fd3c56f51808aff791370ae249e3d99d5f8c115`）は27,974イベント、mismatch_count 0、exact_match true。

### 独立性・ライセンス評価
- sample-02は、音楽的に同等になり得るイベントを異なるMIDI表現・順序で出力していた実例であり、実装の出力が当初からbyte-for-byte同一ではなかったことを示す。
- その後のcommitは、当該差分を参照コンバーターの表現・順序へ寄せたことを示す。したがって、差異は独立性の補助材料である一方、参照動作を意識して修正した履歴でもある。
- これらの出力差だけでは、コードの複製・翻訳・派生の有無は決まらない。
- この比較はMIDIイベントバイト列とtickの比較であり、PCM波形のサンプル値比較ではない。

未確認: sample-02/03の比較に使われたreference.midの生成ツール・正確なバージョン・設定、後続修正後の再比較結果、比較スクリプトのイベント同一性定義。静的確認のみでbuild/testは行っていない。

## 2026-12-19 追加照合 — 比較に使われたValleyBell版の特定

sample-03の `info.txt` に、参照コンバーターcommitが `a73c748960d57bd194fb64931ce07d2c1fa1bd01` と記録されている。ValleyBell/MidiConvertersの当該commitは2026-01-23 15:23:22 UTC、message `update cdmd2mid`。当該commitの `rcp2mid.c` を取得し、blob SHA `09f84edd986cbb9765230d63e54af1906a79ade7` を確認した。

このバージョンの `rcp2mid.c` にも以下が存在する:
- User SysExの0x18-byte領域に `GetTrimmedLength(..., 0xF7, 0x01)` を適用（line 698）。
- RCP2 FC/FD処理で `parentPos` を使用し、FC/FDの制御フローを管理（lines 1296–1378）。
- RCP3側にも別のイベントループでFC/FD処理がある（lines 1574–1629）。

sample-03の `reference-conversion.txt` はRCP file version 2の変換完了を記録。従って少なくともsample-03比較の参照対象は、上記2026-01-23のValleyBell commitと特定できる。sample-01/02の `info.txt` は今回未取得のため、同一参照commitかは未確認。

比較元MIDIの版が特定できたことで、修正後の比較を行う場合の基準版が明確になった。ただし修正後のMIDI再生成・再比較は実行していない。

## 2026-12-19 追加照合 — 3サンプルの参照版統一と同tick順序の再調整

sample-01/info.txt（blob `68e33936b4dd687dd5fde9bddc6c9210a688f68e`）およびsample-02/info.txt（blob `91dbd2853a5dbf29ebba72a05f0a0d84b5422bb2`）も取得した。両方ともsample-03と同じValleyBell reference commit `a73c748960d57bd194fb64931ce07d2c1fa1bd01` を明記している。したがって3サンプルは同一の参照converter commitで比較されている。

同tick順序の後続履歴:
- `caae7f0835fbb355f8b13665c2887509f9d5f880`（2026-10-29 10:32:38 UTC）は、同tickのNote Offをcontrollerより先にする優先順位を導入。
- `478360780f8a6cb411cfb465cbb070ceefcfa226`（2026-10-29 11:32:58 UTC）はその固定優先順位を削除し、source timelineの安定順序を保持するよう変更。コメントは、固定のNote Off-before-controller順序はreference converterと一致せず、delay処理中にcontrollerがgate Note Offより先に出る場合があると説明。
- 現行 `src/rcp.cpp` でも同tickはtick順のstable_sort後、追加のイベント種別priority sortを行わず、source timeline順序を保持する実装を確認した。
- 現行Note Off encoderはNote On velocity 0を出力する（現行src/rcp.cppの該当箇所）。ただしsample-02の後続版で完全一致するかは、再比較を行っていないため未確認。

この履歴は、同tickイベント順序が単純な固定優先順位ではなく、reference converterのdelay処理順を踏まえて調整されたことを示す。修正commitのコメントは参照動作の調査・適合を示すが、ValleyBellコードの複製を示すものではない。



## 2026-12-21 追加調査 — Note Gateの実装来歴と過去記録の訂正

### 1. 現行feature branchのGit履歴を訂正

2026-12-19節で8ac4292をRCP2実装の初出として扱ったが、これは現行feature/rcp2-parser-skeletonの履歴ではなかった。

- 現行feature branchのsrc/rcp.cpp path historyを確認すると、最初の導入は2286dca655dcebaceddbc8f1562adbfa14d9c833（2026-10-14 12:11:25 UTC、feat: add RCP2 header inspection scaffold）。
- Note Gateの初回導入は0a4d13239484e9e95ceb767aed7c86c78947e527（2026-10-22 11:46:46 UTC）。親9b4769d099083b871aaed1f24114f4bbac330774のsrc/rcp.cppにはexpand_note_gates()がなく、当該diffで初めて追加されている。
- 0a4d132は3ed9ef3の祖先であり、3ed9ef3は現行feature branch HEAD（確認時6345798c67348f326fe97200a8dd11cbdf9ccaf3）の祖先である。
- 8ac4292698338f29a6629f4d4c9a8e1480eaf56fは親d474b279dd750dbf5ca4377dadbfa4400ea15205を持つ別履歴のコミット。現行feature branchとは分岐しており、現行branchの初出として扱わない。

従って、現行feature branchのNote Gate来歴は0a4d132を基準に評価する。以前の8ac4292を「root commit」「現行branchの初回RCP実装」とした記述は訂正する。

### 2. GPLソースの会話提示とNote Gate実装の会話記録

private-dataの会話アーカイブanalysis/recomposer95-disasm/ChatGPTの履歴/conversations-000-RCP-only.txtで次を確認した。

ValleyBellコードの提示:
- 会話title: RCP対応コミット調査
- conversation ID: 6ac2fc8e-c784-83ee-8633-2e278cedd88e
- ChatGPTが/tmp/rcp2mid.cの900–940行を含む範囲の表示を依頼し、ユーザーが出力を貼り付けた。
- 貼り付け範囲にはCheckRunningNotes()、移調後pitchの検索、同pitchの場合のremLen更新、cmdDurat=0による新規Note On抑止、duration 0の抑止が含まれる。

Note Gate実装の会話記録:
- 会話title: s-mu2000 rcp対応
- conversation ID: 6ad04633-ee08-83ee-8528-971955bbea08
- ChatGPTはValleyBell参照実装に合わせるとして、duration 0抑止、Note Off生成、同トラック・同音高の再指定時に既存Note Offを延長する動作を説明。
- 続けて「実装をfeatureブランチに反映しました」と述べ、commit 0a4d132を提示した。

会話アーカイブはキーワード抽出テキストで、完全な元JSON、tool trace、生成patch全文を保持していない。このため、実際のGitHub書き込み操作や生成過程の全詳細は復元できない。また、GPLコード提示会話とNote Gate実装会話は別会話であり、同一のモデルコンテキスト内で生コードを直接参照していたかは未確認。

### 3. Note Gateコードの具体的比較

ValleyBell rcp2mid.c:
- CheckRunningNotes()でremaining durationを進める。
- running-note配列をpitchで検索する。
- 同pitchなら既存remLenを現在delay + 新durationに更新し、新しいNote Onを抑止する。
- 新規ノートはMIDIへ書き出し、running-note管理へ登録する。

S-MU2000 0a4d132:
- running_note { pitch, note_off_index, end_tick }のvectorを使う。
- 次のノート時点で期限切れentryをabsolute tickで削除する。
- 同pitchがあれば、生成済みイベントvectorのNote Off tickを新しい終了tickへ更新する。
- 同pitchがなければNote On timeline eventとNote Off eventを追加する。
- 後段でabsolute tickによりstable sortする。

一致: 同pitchの進行中ノートを延長し、新規Note Onを抑止する主要動作、duration 0の扱い。

相違: ValleyBellはremaining-duration countdown、helper呼び出し、即時MIDI出力。S-MUはabsolute tick、vector、Note Off event index更新、後段timeline sort。長い逐語的一致や同一helper本体は確認していない。

### 4. 評価の更新

この証拠は、単に「仕様が同じ」というだけではなく、GPLコードの具体的なノート処理がChatGPT会話に提示され、その後ChatGPTがreference-compatibleなNote Gate実装をfeature branchへ反映したと報告していることを示す。Note Gateについては、これまでの評価より来歴上の懸念が強い。

ただし、機能的・アルゴリズム的対応だけで著作権上保護される具体的表現の複製・翻案を確定することはできない。コード構造は異なり、生成patch全文もアーカイブに残っていない。

結論: Note Gateは「GPL由来の来歴懸念が高い箇所」。GPL派生物と法的に確定はできないが、BSD-3-Clauseでの配布についてクリアランス済みとは扱えない。2026-12-19のLOGにある「BSD-3-Clause maintenance remains reasonable」という実務評価は、この追加来歴証拠を踏まえて撤回し、独立性の追加確認または法的レビューが必要とする。

### 5. 次の確認

1. 0a4d132前後の元ChatGPT conversation JSON、tool trace、生成patchを取得できるか確認する。
2. 0a4d132以前のローカルファイル、別ブランチ、stash、エディター履歴を確認する。
3. 必要なら、既存のGPLコードや生成コードを見ていない担当者が、形式要件とテストだけを用いて独立に再実装するclean-room reviewを検討する。単なる書き換えはclean-roomとは扱わない。
4. 配布判断には、比較表・会話記録・Git履歴をそろえてOSSライセンスに詳しい弁護士の確認を検討する。


## 2026-12-21 追加調査 — F8/F9・FCのGPT支援実装来歴

private ChatGPT transcriptの会話「s-mu2000 rcp対応2」（ID: 6ad9fca1-76bc-83ec-a79f-9c567bda9b9a）で、assistantは参照資料・設計調査を使って次の実装をfeature branchへ追加したと報告している。

- F8/F9有限ループ: commit 5ed603c220a131ad0fa2e39db308e668ec3a55ec（2026-10-24 00:15:04 UTC）。assistantは1〜126回を対象とし、0および0x7f以上は未確定として拒否すると説明。
- FC参照展開: commit 3ed9ef3ab1657f2923b4219ee93257d94e6fbed1（2026-10-24 02:51:30 UTC）。assistantはJMPlayerのRCP調査ノートとValleyBell参照コンバーターを出典として挙げ、実装・合成テストを追加したと説明。

先行するGPLコード貼り付け会話では、rcp2mid.cの1390–1455行も貼られているが、この範囲は主にFE track-endとWOLFTEAM_LOOP処理である。今回確認したValleyBellのFC handler（1280–1390行）とF8/F9 handler本体は、記録された貼り付け範囲には含まれていない。従って、F8/F9・FCについてはGPTが参照資料を用いて実装したとの会話記録はあるが、対応するGPL handler本文が直接貼られたとは確認できない。

コード構造:
- ValleyBell F8/F9は固定配列と入力位置の巻き戻しを使う。S-MU2000はcounted_loop_frame stackと解析済みsequence vectorの別パス展開を使い、無限ループ形式を拒否する。
- ValleyBell FCはbyte cursor、parentPos、measurePosを使う。S-MU2000はrecord index、pc、return_pc、target_index、visited_fc vectorを使う。
- 比較範囲で長い逐語的一致、同一helper本体、同一の制御構造は確認していない。

評価:
- Note Gateは対応するGPL note-handler本文の貼り付けとGPT実装報告があるため高い来歴懸念。
- F8/F9・FCはGPT支援のreference-derived implementationであることは確認できるが、該当handler本文の直接貼り付けは未確認で、コード構造も異なるため中程度の来歴懸念として区別する。
- これらはGPL派生物と法的に確定する証拠ではないが、BSD-3-Clauseのクリアランスが得られたことを意味しない。


## 2026-12-21 追加調査 — 独立実装方針の事前記録

ユーザーが提示したS-MU2000-RCP2-researchリポジトリのREADME.md、PROGRESS.md、doc/RCP2_FORMAT_NOTES.mdを確認した。3ファイルの初回コミットは共通で、2026-10-14 05:11:10 UTCのcommit 63f40ef3e5bdbfe4b17a8c33899f4a9108dbf38eである。これはNote Gate実装commit 0a4d132（2026-10-22 11:46:46 UTC）より前に記録されている。

同リポジトリの方針:
- 既存ツールは挙動比較の参考資料として扱う。
- 既存コードをコピーする前提にはしない。
- 利用する場合はライセンスを確認し、実装を独立して行う。
- 挙動を参考にする場合も入力・出力を記録し、未確認の推測を仕様として断定しない。

Discussion #150でユーザーが示した文章にも「コードは写さず、挙動を知るための参考にとどめる」と明記されている。会話「s-mu2000 rcp対応」（ID: 6ad04633-ee08-83ee-8528-971955bbea08）でChatGPTはDiscussion #150と調査リポジトリを確認したと述べ、独立実装方針を認識している。

これはNote Gate実装より前に存在した明確な緩和材料である。また、S-MU2000のNote Gateはabsolute tick・vector・Note Off event indexを用い、ValleyBellのremaining-duration処理とは構造が異なる。

ただし、方針の存在は最終コードの独立性を証明しない。完全な生成patch・tool traceがないため、実際の生成過程は未確定である。現時点の評価は、Note Gateの来歴懸念は高いが事前方針と構造的差異が緩和材料、F8/F9・FCはNote Gateより低い懸念、いずれも複製・翻案の法的確定には至らない、というもの。BSD-3-Clause clearanceも未確定のままとする。


## 2026-12-21 追記 — Note Gate実装会話におけるno-copy方針

Note Gate実装を報告した会話（s-mu2000 rcp対応、ID 6ad04633-ee08-83ee-8528-971955bbea08）の冒頭で、ユーザーはDiscussion #150と調査リポジトリを提示し、ValleyBellは挙動確認の参考に限定し、コードを写さず独立実装するよう明示している。同じ会話内でChatGPTはDiscussion #150とREADME/PROGRESS/RCP2_FORMAT_NOTESを確認したと応答し、その後F-015のノートduration/gate挙動を整理してNote Gate実装commit 0a4d132を報告している。

GPLコードの具体的な貼り付けが記録された会話（RCP対応コミット調査、ID 6ac2fc8e-c784-83ee-8633-2e278cedd88e）は別会話である。Note Gate実装会話の確認範囲には、その生コード本文は再掲されていない。元の全conversation JSONやmemory/context状態は残っていないため、実装時に別会話の生コードが参照可能だったかは確定できない。

これは重要な緩和材料である。no-copy方針は実装前から存在し、同じ実装会話内で共有され、S-MU実装のデータ構造・時間管理もValleyBellとは異なる。従って「高い来歴懸念」は優先的に確認すべきという意味であり、侵害可能性が高いとの断定ではない。現時点で逐語コピーや著作権上の翻案を示す直接証拠は確認されていない。BSD-3-Clauseの法的クリアランスも取得済みとは言えないが、これはGPL違反の証拠があるという意味ではない。

## 2026-12-21 追加比較 — Note Gateの型名と状態管理

固定commit af54e53696698c2f49f205fc9ed9068f1a82306d のValleyBell midi_utils.hは typedef struct running_note を定義する。S-MU2000のNote Gate導入commit 0a4d132も関数内ローカル型を struct running_note と命名している。この型タグ名の一致は具体的なコード上の類似点として記録する。

ただし、フィールド構成は異なる。ValleyBellは midChn/note/velOff/remLen、S-MU2000は pitch/note_off_index/end_tick。ValleyBellは CheckRunningNotes と AddRunningNote でremaining-durationを逐次処理し、S-MU2000はabsolute tickとNote Off event indexをvectorで管理して最後にstable sortする。helper名・シグネチャ・長い逐語的一致は確認していない。

共通するのはactive pitchの検索、既存Note Off時刻の更新、新規Note Onの抑止という状態遷移である。running_noteは一般的な機能説明名であり、単独では保護表現の複製を示す強い根拠ではないが、単なる挙動一致より具体的な類似として来歴記録に残す。現時点でGPLコードの複製・派生物とは断定しない。

未確認点: 実装前のS-MU全履歴・他ファイルに同じ型名が存在したか、生成時に別会話のhelper名が参照可能だったかは確定していない。また、ValleyBellのrunning-note要素が保持するchannelに対し、初回S-MU構造体はchannel/portを保持しない。この点は互換性の別課題として調査する。


## 28.7 2026-12-22 — 13件のRCP2実サンプルにおける0x98分布とL_WING88検証

13件の公開RCP2サンプルをraw binaryから走査した。header track count（offset 0x1E6、0は18 track扱い）、track data開始0x586、RCP2 track length拡張、0x2C-byte track header、4-byte record境界、FE terminatorを使い、track境界を越えない形で0x98とF7 continuation recordsを数えた。全13ファイルで宣言track数のtrackを走査し、全trackでFEを確認した。12ファイルはtrack列がfile末尾に一致し、L_WING88のみtrack列後に34-byte trailer（ASCII "RCFW Ver1.2-000 Serial:81-702634" + NUL×2）が残る。

0x98が存在したのはDINA.RCP（1件）とL_WING88.RCP（122件）の2ファイルで、残り11ファイルでは未検出。L_WING88の122件はすべてTrack 0にあり、F7 continuationは合計779 records / 1,558 payload bytes。chain長は3、4、5、7、47、133 recordsで、分布はそれぞれ1、1、117、1、1、1件。全chainに末尾F7があり、117件は1個、5件は2個。内部F7はなく、0x80..0x84 tokenもない。0xFFは3 byteあり、未知high-bit tokenとしてValleyBell/S-MU双方でskipされる。

固定ValleyBell sourceでは0x98 callerがF7 recordのp1/p2を収集し、ProcessRcpSysExが最初のF7で終了する。S-MUでは末尾F7列をtrimしF7を1つ再付加する。L_WING88の122 chainをこの2処理で静的比較すると、F0を含む出力byte列は122/122で一致した。二重F7の5 chainでも、最初のF7以降を捨てるValleyBellと、末尾F7列を一旦除去して1個戻すS-MUは同じ論理列となる。実MIDIファイルを生成して比較した結果ではない。

DINAとL_WING88を合わせた実サンプル範囲では、0x98の連続payload収集とF7終端/padding、未知0xFF skipの実例が得られた。一方、0x80..0x84の置換/checksum tokenは13ファイルの0x98 continuation payloadでは未検出だった（User SysEx header slotは未走査だった）。User SysEx header slotの追加走査結果はsection 28.8に記録する。出力挙動の一致はコード表現の複製を示さない。既存の実装前caller exposureは来歴懸念として維持するが、GPLコードの直接コピー/翻案は未立証、BSD-3-Clause clearanceは未解決。

対象L_WING88.RCP: private-data blob SHA c32e1ad8eeddd308d0da028d991586ce0d660f9b（64,676 bytes、track count 36、track列終端offset 64642）。対象13ファイルとblob SHAはSOURCES.mdに記録。


## 28.8 2026-12-22 — RCP2 User SysEx header templateにおける0x80..0x84実データ確認（28.7のスコープ訂正）

**重要な訂正:** section 28.7の「13 sampleで0x80..0x84 token未検出」は、0x98 commandのF7 continuation payloadに限った結果である。RCP2固定ヘッダーのUser SysEx slot（0x406 + slot×0x30、name 0x18 bytes、data 0x18 bytes）を同時に走査していなかった。したがって、13ファイル全体にtokenが存在しないという意味ではない。0x98 continuation payload内では引き続き未検出。

13件のRCP2 sampleの8 User SysEx slotを走査した結果、token-bearing templateは3ファイルで確認された。すべてslot index 1（command 0x91）、24-byte data fieldの末尾にF7 padding 14 bytesを持つ。

| Sample | slot 1 template（F7 paddingを省略） | token |
|---|---|---|
| RFANKAMX | 41 10 42 12 83 40 80 16 81 84 F7 | 0x80, 0x81, 0x83, 0x84 |
| SOLID_GS | 41 10 42 12 83 40 00 04 81 84 F7 | 0x81, 0x83, 0x84 |
| WINGS_55 | SOLID_GSと同じ | 0x81, 0x83, 0x84 |

13ファイル全体で0x80、0x81、0x83、0x84を実データから確認した。0x82（current MIDI channel placeholder）は未検出。

slot 1を呼び出す0x91 eventはRFANKAMXで8件（track 4/5/8/11/12、channel 1/2/5/8/11、p1=18/19/22/25/27、p2=52/64）、SOLID_GSで1件（track 1、channel 0、p1=0、p2=100）、WINGS_55で213件（track 1/4、channel 0/3、p1=0、p2は0..100の一部値）。RFANKAMXはp1/p2置換を実データで使い、SOLID_GS/WINGS_55はp2置換を使う。

WINGS_55 templateは F0 41 10 42 12 40 00 04 p2 checksum F7 に展開され、checksumは (0x100 - (0x44 + p2)) & 0x7F。保存済みValleyBell output WINGS_55.mid（blob daafd84ad2d3674876144d92e5afed44795debfc）とrcm2smf output WINGS_55.mid（blob c578f799b9167d43f1698db3c37cc6b458cf636f）をSMF解析し、RCP側213呼び出しから導いたSysEx列をtrack対応で照合したところ、両方で213/213件が一致した。conversion logsは各converterの実行を記録するが、exact build commitは記録していない。S-MU binaryのruntime比較ではない。

ValleyBell固定 RCPFormat.txt lines 62–66、119–131はUser SysEx slot layout、0x90..0x97が0x98と同じ前処理を使うこと、p1/p2および0x80..0x84 special byteの意味を明記する。ただしこの文書はメーカー一次仕様書とは確認できず、ValleyBell/MidiConverters repository metadataはGPL-2.0、root LICENSEもGPLv2で、RCPFormat.txt個別のlicense statementは確認できなかった。意味論が公開文書に記載されている事実と、コード表現の複製・派生物判断は分ける。

S-MU初回実装commit 67258717の0x90..0x97処理では、0x80/81/82の置換値と0x84 checksum byteをchecksum accumulatorに加算していなかった。d6e63feがappend_dataを導入してこれらをchecksumに含めるよう修正し、9d8b1cadがF0 prefixを追加した。現行sourceでは置換値とchecksum byteもchecksumに含まれる。これは実装履歴上のsemantics修正を示すが、GPL helper本体のコピーを示すものではない。

**評価:** 0x80/0x81/0x83/0x84は実サンプルで確認済み、0x82は未確認。出力挙動は実データと保存済みconverter outputで一致したが、コード表現の複製は未立証。実装前caller exposureと参照動作への明示的なsemantics alignmentはprovenance懸念として維持。GPL直接コピー/翻案未立証、BSD-3-Clause clearance未解決。

## 28.9 2026-12-22 — RCP2 signatureを持つR36 sample 4件の補助走査

.RCP拡張子の13 sampleに加え、R36_DATA配下の4ファイルも確認した。拡張子は.R36だが、全件がRCM-PC98V2.0 signatureを持ち、RCP2と同じ固定header/track layoutで36 tracksを解析できた。4件すべてで36 tracksのFE terminatorとfile boundaryを確認した。

- BLUEOP88.R36: 42,526 bytes、blob 1229a6966b306bd7ffd251abb572f19487695f5f。User SysEx slotに0x80..0x84なし、0x90..0x97 commandなし。
- EVAN88.R36: 60,314 bytes、blob 7c1a6343f7a5287b2bd866411979ce6907289e45。tokenなし、commandなし。
- MIND55.R36: 23,438 bytes、blob 7f47e6d684f1a61445c2760c7565df0f1d8dc7aa。tokenなし、commandなし。
- RUSTY_GS.R36: 25,150 bytes、blob e6252a7fecdcd378c05d7c6ed1f522d5b2cb331c。slot index 1に0x81が1個あるが、sequence内の唯一のUser SysEx commandはTrack 0 record 13の0x92（slot index 2）であり、slot 1は呼び出されない。

従って、この補助4件で0x82は未検出。RUSTY_GSの0x81はheaderに格納された未使用templateの例であり、実際の置換処理の実データ例としては数えない。13件の.RCP corpusで確認したRFANKAMX/SOLID_GS/WINGS_55の実使用例と区別する。