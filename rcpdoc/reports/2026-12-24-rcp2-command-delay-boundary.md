# RCP2 F0..FF command p0 delay境界の不一致候補

## 状態

- 分類：機能不具合候補
- 発見日：2026-12-24
- 修正：未実施
- 再現テスト：未実施
- ライセンス調査：対象外（別管理）

## 根拠

ValleyBell/MidiConvertersの \`RCPFormat.txt\` は、F0..FF系コマンドではp0 delayを無視すると説明している。ただし資料自身が「seems to apply to all commands」と留保しているため、最終的な規則の確度は中程度として扱う。

S-MU2000の \`src/rcp.cpp\` にある \`expand_note_key_signature_tempo_timeline\` では、次の処理でraw.p0をcurrent_tickへ加算している。

- \`0x98\` Channel Exclusive
- \`0x99\` External Command
- \`0xDD\` / \`0xDE\` / \`0xDF\` Roland GS state commands

一方、同じ関数では \`0xF6\` comment、\`0xF7\` continuation、\`0xFD\` measure endはp0を時間進行へ加算せずに処理する。

## 影響の可能性

上記のRCPFormat記述がこれらのコマンドにも適用される場合、S-MU2000は0x98/0x99/DD/DE/DFのp0を余分な時間として扱い、後続イベントのtickをずらす可能性がある。SysExや外部コマンドのbyte列自体ではなく、後続イベントのタイミングに影響する。

## 追加確認が必要な点

1. \`rcp2mid.c\` の該当caseで、各command後にcmdP0Delayが確実に0へ戻るか、呼び出し側の時間処理も含めて確認する。
2. rcm2smfのRCP2抽出・変換で、0x98/0x99/DD/DE/DFのp0をどう扱うかを追跡する。
3. 実RCP corpusにこれらのcommandでnon-zero p0を持つ例があるか走査する。
4. 小さなsynthetic RCP fixtureで、command直後のnote/controllerのtickがp0に影響されないことを期待値としてテストする。
5. \`0x99\` がRCP2のどの種別の外部コマンドを表すか、RCPFormat資料の記述範囲を再確認する。

## 暫定評価

これは仕様記述とS-MU実装の差から導いた候補であり、実ファイルでの再現は未確認。コード変更は行わない。ライセンス調査の証拠として扱わない。
