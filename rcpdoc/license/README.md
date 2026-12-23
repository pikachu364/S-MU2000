# RCP対応 ライセンス調査

このディレクトリは、S-MU2000 の RCP 対応実装について、参照元・コードの類似性・ライセンス上の論点を記録する専用資料です。

## 調査対象

- リポジトリ: `pikachu364/S-MU2000`
- 対象ブランチ: `feature/rcp2-parser-skeleton`
- RCP実装・関連資料: このブランチのソースコードおよび `rcpdoc/`
- 現在のリポジトリライセンス: ルートの `LICENSE` に記載された BSD 3-Clause License

## 調査の目的

ValleyBell の実装を参考にしたこと自体を、直ちにライセンス違反と決めつけない。一方で「そのままコピーしていない」という説明だけで安全とも判断しない。

実際のソースを比較し、次の点を切り分ける。

1. 公開されたRCP仕様・フォーマット定義に由来する共通点
2. 一般的なアルゴリズムや機能上の要件に由来する共通点
3. ValleyBell等の具体的なコード表現・制御構造・データ構成との類似
4. コメント、定数、例外処理、特殊ケースの一致
5. 別の参照実装に由来する可能性、および独立に実装した根拠

## 重要な経緯

- RCP対応を進める際、実装のしやすさをChatGPTに相談し、ValleyBell/MidiConvertersを技術的な参考先として選択した。
- 開発時点で、GPLコードをそのまま取り込まない方針を意識していた。
- 実装はユーザーとChatGPTで進めたものであり、現時点では「独自実装である」とも「GPL派生物である」とも、コード比較前に断定しない。
- rcm2smfも比較候補とする。ただし、参考先を変更するだけで既存コードの出自やライセンス上の論点が解消するとは扱わない。

## 参照候補

- ValleyBell/MidiConverters:
  - https://github.com/ValleyBell/MidiConverters
  - https://github.com/ValleyBell/MidiConverters/blob/master/rcp2mid.c
  - https://github.com/ValleyBell/MidiConverters/blob/master/RCPFormat.txt
  - https://github.com/ValleyBell/MidiConverters/blob/master/LICENSE
- rcm2smf:
  - https://github.com/shingo45endo/rcm2smf
  - リポジトリ内のLICENSE、NOTICE、依存元・出典記載を確認すること。MITとの紹介情報だけで、全コードの由来を確定しない。
- S-MU2000:
  - 対象ブランチのソースコードとルートLICENSE

## 調査ルール

- 事実・推測・未確認事項を明確に分ける。
- 参照したファイルのURL、ブランチまたはcommit SHA、該当関数・行番号を記録する。
- コードの一致は、単なる仕様上の一致と、具体的表現の一致を区別する。
- 一致箇所だけでなく、不一致箇所や独自設計の根拠も記録する。
- 機械的なdiffや類似度だけで著作権・ライセンス上の結論を出さない。
- 未実行の比較や未確認の出典を、確認済みとして記載しない。
- 元の開発経緯を後から書き換えず、訂正は履歴として残す。
- この調査記録は技術的な整理であり、弁護士による法的意見の代替ではない。

## 調査成果物（予定）

- `SOURCES.md`: 参照元・ライセンス・出典情報
- `COMPARISON.md`: 機能別・コード箇所別の比較結果
- `FINDINGS.md`: 確認済み事実、推測、未解決事項、暫定評価
- `LOG.md`: 調査履歴と判断変更の記録

## 現時点での暫定整理

### 確認済み

- 対象ブランチのルート `LICENSE` は BSD 3-Clause License と記載されている。
- ValleyBell/MidiConverters の `RCPFormat.txt` と `rcp2mid.c` は、RCP仕様・実装比較の候補資料である。
- rcm2smfも比較候補として挙がっている。

### 未確認

- 対象ブランチのRCP関連コードのうち、ValleyBellの具体的なコード表現に由来する箇所があるか。
- rcm2smfの各ファイルのライセンス、コードの出典、他プロジェクトからの派生関係。
- BSD 3-Clauseを維持するために、修正・許諾・ライセンス表示等が必要な箇所があるか。

### まだ結論を出さない事項

- 現在のRCP実装がGPLの派生物に該当するか。
- BSD 3-Clauseをそのまま維持できるか。
- rcm2smfを参考にする、または一部を採用することで問題が解消するか。

最初の作業では、対象ブランチのRCP関連ファイル一覧を確定し、ValleyBellおよびrcm2smfの対応する処理と機能単位で比較する。


## 2026-12-19 追加 — ライセンス関係の暫定整理

- S-MU2000のルートLICENSEはBSD 3-Clause。ValleyBell/MidiConvertersのLICENSEはGNU GPL Version 2（確認したLICENSE本文に「or later」の選択文言なし）。rcm2smfはMIT。
- FSFはModified BSD（3-clause BSD）をGPL互換と説明している。ただし、これはBSDコードをGPL作品へ取り込める方向の互換性であり、GPLコードをBSD単独ライセンスの作品へ取り込んでもBSDのまま配布できるという意味ではない。
- GPLv2コードがS-MU2000の一体的な派生作品に含まれると判断される場合、GPLv2 §2(b)等の条件が問題となり、BSD 3-Clauseのみでの配布を維持できない可能性がある。
- 現時点で、比較したRCP処理にValleyBellのGPLコードを逐語的にコピーしたと確認できる箇所は特定していない。仕様由来の共通性や短い数式・定数の一致だけでコピーとは判定しない。
- したがって、現時点の評価は「GPLコード流用の証拠なし」ではなく「調査した範囲で具体的なコードコピーを立証できていない」。法的クリアランスではない。


## 2026-12-19 追加 — third_partyとRCP参照調査の違い

- feature/rcp2-g36-integrationのthird_partyは、外部ライブラリのソース／ヘッダーをリポジトリ内に取り込み、ビルドや機能で実際に利用するvendoringである。各依存元、固定版・commit、ライセンス、利用範囲をREADME/NOTICE/個別LICENSEで追跡する。
- RCP調査は、フォーマット仕様書を参照したことと、既存コンバーターの実装コードを参照・複製した可能性を分けて調べる作業である。仕様を見て独自に実装したことと、他者のコードを取り込んだことは同じではない。
- 「参考にした」コメントを削除しても、実際の出典・コピー関係・ライセンス義務は変わらない。出典記録を消すことは解決策にならず、透明性を損なう。

## 2026-12-23 追加 — ValleyBell / rcm2smf の一次資料確認

### 確認済み事実

- ValleyBell/MidiConverters の LICENSE は GNU General Public License Version 2 の本文。確認した本文には GPLv2-or-later を選択する追加文言を確認できなかったため、当該リポジトリは現段階では GPL-2.0-only として扱う。
  - https://github.com/ValleyBell/MidiConverters/blob/master/LICENSE
- ValleyBell の rcp2mid.c 冒頭には「based on FMP -> Midi Converter」と記載され、さらに rcm2smf を「more exotic commands」の参考として謝辞に挙げている。
  - https://github.com/ValleyBell/MidiConverters/blob/master/rcp2mid.c
- rcm2smf の LICENSE は MIT License。package.json の license も MIT。
  - https://github.com/shingo45endo/rcm2smf/blob/master/LICENSE
  - https://github.com/shingo45endo/rcm2smf/blob/master/package.json
- rcm2smf の rcm_converter.js には parseRcp、parseG36、parseMcp 等のパーサー実装が存在する。
  - https://github.com/shingo45endo/rcm2smf/blob/master/rcm_converter.js
- S-MU2000 対象ブランチのルート LICENSE は BSD 3-Clause のまま。

### ライセンス上の整理

- ValleyBell が rcm2smf を参考にしたという謝辞は、rcm2smf のMITコードがGPLへ再ライセンスされたことを意味しない。
- rcm2smf のMITコードを直接利用する場合、MITライセンスの著作権表示と許諾表示を保持する必要がある。S-MU2000全体のBSD 3-Clause表示との併存方法は、実際に採用するファイル・コード範囲を確認して決める。
- ValleyBell の GPL-2.0 コードを経由して得た実装を、参照元を rcm2smf に変更したという理由だけでMIT/BSD扱いに変更することはできない。
- 仕様・バイナリ形式の事実や一般的なアルゴリズムを独自に実装することと、具体的なソースコード表現を複製・翻案することは区別する。

### 暫定評価

- GPL-2.0違反：未立証。今回確認した資料だけでは、S-MU2000のRCPコードがValleyBellのGPLコードを複製・翻案したと確定できない。
- GPL-2.0違反疑い：調査継続。既存の開発経緯としてValleyBell/MidiConvertersを参考先に選んだ記録があるため、参照先を変更するだけでは過去のコード出自の疑問は解消しない。
- rcm2smf採用方針：候補として妥当。MITライセンスであることは確認できたが、S-MU2000側の実装とのコード比較、および採用する場合の著作権表示・ライセンス表示の整理は未完了。

### 未解決・次の調査

1. 対象ブランチのRCP関連ソースファイル一覧と、各ファイルの履歴を確定する。
2. S-MU2000のRCP処理と rcm2smf の parseRcp 等を、ヘッダー解析・トラック解析・イベント処理・ループ処理・SMF出力に分けて比較する。
3. ValleyBell由来の具体的表現が疑われる箇所は、rcm2smfとの一致だけでなく、公開仕様・他の参照元・独立実装の根拠も確認する。
4. 実際にコードを採用する場合は、MITの著作権表示・許諾表示をどのファイル／NOTICEに残すか決定する。

### 調査上の注意

今回の確認はライセンス本文と参照実装の存在・出典表示の確認であり、S-MU2000側とのコード比較はまだ完了していない。したがって、違反の有無について最終判断を行わない。

## 2026-12-23 追加 — 対象ブランチ src/rcp.cpp の参照関係確認

### 確認済み事実

- 対象ブランチ `feature/rcp2-parser-skeleton` の `src/rcp.cpp` を確認。取得時 blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`。
  - https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/src/rcp.cpp
- 同ファイルには ValleyBell / RCPFormat.txt / rcp2mid.c / reference converter を参照した旨のコメントが複数ある。確認できた例：17行目（RCPFormat.txtのレイアウト）、348行目（Tempo2Midの整数式）、827行目（GS parameter初期値）、918行目（F7継続レコード）、974行目（未知テンプレート値）、1075行目（E1処理）。
- `rcp.cpp` の冒頭コメントはレイアウトの根拠を ValleyBell の `RCPFormat.txt` と明記している。これは仕様資料を参照した事実であり、それ自体はGPLコードの複製を意味しない。
- `rcp.cpp` の複数コメントは、特定のイベント意味論・変換動作について ValleyBell の参照コンバーターとの一致を意識していることを示す。ただし、コメントの存在だけではコード表現の複製・翻案を立証しない。
- rcm2smf の `rcm_converter.js` にも `parseRcp` があり、RCPヘッダー、ユーザーSysEx領域、トラックヘッダー、4-byteイベント列を解析する。取得時 blob SHA: `66ff9d5f378c52d641ac39d467afcf50762e3d12`。
  - https://github.com/shingo45endo/rcm2smf/blob/master/rcm_converter.js

### 初期比較で確認できた相違・共通点

- 共通点：RCP2シグネチャ、ヘッダー各フィールドのオフセット、User SysEx領域（0x406、0x30 byte stride）、トラック開始位置（0x586）、トラックヘッダー長（0x2c / 44 byte）、4-byteイベントレコードなど、形式上の数値・構造が共通する。
- 相違点：S-MU2000側はC++で `inspect_header` / `parse_header` / `parse_track_header` / `parse_sequence` 等へ分割し、境界検査とエラー処理を明示する。rcm2smf側はJavaScriptの `parseRcp` 内でDataView・配列処理を使って構造化する。今回確認した範囲では、長いコード断片の逐語的一致は確認していない。
- 同じオフセット・固定長・コマンド値はRCP形式の制約に由来し得るため、それだけをコードコピーの証拠とは扱わない。
- ただし、S-MU2000側のコメントはValleyBellの参照コンバーターの具体的な挙動を複数箇所で根拠としている。単にRCP仕様書だけを参照した完全なクリーンルーム実装だった、と現時点で説明することもできない。

### 暫定評価の更新

- **GPL-2.0違反：未立証。** 今回の範囲で逐語的なコードコピーは特定していない。
- **GPL-2.0違反疑い：継続。** ValleyBellの実装挙動を明示的な参照元としている箇所が複数あるため、イベント意味論・アルゴリズム単位の由来確認が必要。
- **rcm2smfへの方針転換：将来の実装方針として妥当。** ただし、現在の `src/rcp.cpp` の過去の出自を、参照先変更やコメント変更だけで置き換えることはできない。
- rcm2smfのMITコードとS-MU2000コードの詳細比較は未完了。今回の初期比較は構造・関数分割の確認にとどまり、関数内部の処理全体を比較したものではない。

### 次に行う比較

1. `parse_header` / `parse_track_header` / `parse_sequence` と rcm2smf `parseRcp` の全処理を比較する。
2. `rcp.cpp` のコメントでValleyBellを明示している各処理（テンポ、キー、Note終了、FC、SysEx、E5、E1/E2、トラックルーティング）を機能単位で抽出する。
3. 同じ機能が rcm2smf に実装されているか、処理構造・例外処理・データ構造・コメント・定数を比較する。
4. rcm2smfに存在しない処理は、RCPFormat.txt等の仕様根拠、独自の実装判断、他の参照元を個別に追跡する。
5. MITコードを直接採用する場合のみ、その採用範囲に応じてMIT著作権表示・許諾表示を保持する。ライセンス文の追加だけでコードの由来は変わらない。

**注意:** この比較は技術的な出典調査であり、著作権侵害・ライセンス違反の法的判断ではない。コードの類似性・由来について確証が得られるまでは、違反とも無違反とも断定しない。


## 修正案

- [RCP実装 修正箇所案（提案・未適用）](PROPOSED_CHANGES.md)：`src/rcp.cpp` の修正候補、コメント文案、MIT表記の追加条件、推奨作業順を整理。


## 2026-12-23 追加 — 方針変更：rcm2smfベースへの置換

従来の「ValleyBellの実装を参考にした独自実装として説明可能かを調査する」方針から、ValleyBellの変換実装の挙動を根拠にしている疑義箇所を、MITライセンスのrcm2smfを基準に実際に置き換える方針へ変更する。

- 対象候補：F5 Music Key、E7テンポ、FC/FDループ、E5 Key Scan、E1/E2 Bank/Program、GS/XG/Roland/Yamaha SysEx、トラック解析。
- rcm2smfの対応機能を確認し、直接移植・翻案した範囲はMIT著作権表示と許諾文を保持する。
- ValleyBellへの参照コメントだけをrcm2smfへ書き換えることはしない。処理実装そのものを置換し、テストで確認する。
- rcm2smfがMITであることは確認済みだが、rcm2smf内の各コードの出自まで自動的に証明するものではないため、採用範囲・履歴・依存元も確認する。
- この方針変更時点では `src/rcp.cpp` は未変更。最初の置換候補はF5 Music KeyとE7テンポとする。

具体的な対応表・移植手順・MIT表記案は [PROPOSED_CHANGES.md](PROPOSED_CHANGES.md) の「方針変更 — ValleyBell参照箇所をrcm2smfベースへ置き換える」を参照。
