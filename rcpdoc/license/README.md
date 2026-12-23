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
