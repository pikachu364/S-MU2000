# RCP2 F0..FF command p0 delay候補 — 誤検出の訂正記録

## 状態

- 分類：前回の不具合候補を撤回
- 発見日：2026-12-24
- 訂正日：2026-12-24
- ソース修正：不要（この候補に関しては変更なし）
- 実ファイル再現テスト：未実施
- ライセンス調査：対象外

## 誤りの内容

前回はValleyBell/MidiConvertersの RCPFormat.txt にある「F0..FF commandではp0 delayを無視する」という記述を、0x98/0x99/0xDD/0xDE/0xDFにも適用されるものとして扱った。

しかし「F0..FF」はコマンド値0xF0から0xFFの範囲であり、0x98/0x99/0xDD/0xDE/0xDFはいずれも0xF0未満である。したがって、これらのコマンドに対するp0加算を同例外規則に反する実装とは判定できない。

## ソース照合

### S-MU2000

src/rcp.cpp の expand_note_key_signature_tempo_timeline では次のように処理している。

- 0x98 Channel Exclusive：SysExイベントをcurrent_tickに配置し、raw.p0をcurrent_tickへ加算。
- 0x99 External Command：直後のF7 continuationを取り込み、raw.p0をcurrent_tickへ加算。
- 0xDD/0xDE/0xDF Roland state：状態更新またはSysEx生成後、raw.p0をcurrent_tickへ加算。

### ValleyBell rcp2mid.c

RCP track parserはレコードのp0をcmdP0Delayへ読み込む。0x98、0xDD、0xDE、0xDFの各caseではcmdP0Delayをゼロに戻さず、switch後の共通処理 MTS->curDly += cmdP0Delay に到達する。0x99の専用caseはコメントアウトされているが、通常のswitch defaultを通過して同じ共通加算が行われる。

このため、上記コマンドのp0加算はS-MUとValleyBellで一致する。

## F0..FF側の境界

- F5 Key Signature Change：p0をkey signature値として使い、cmdP0Delayをゼロにする。
- F6 comment：後続F7をテキストとして読み、cmdP0Delayをゼロにする。
- F8/F9 loop：p0をloop count等として扱う箇所があり、通常のdelayとして加算しない。
- FC/FD/FE：measure reference / measure end / track endの処理でcmdP0Delayをゼロにする。
- F7 continuation：RCPFormat.txtの「F0..FF p0 ignored」によりF7自身のp0は時間進行に使わない。所有コマンドに連結されたF7はValleyBellもGetMultiCmdDataSize/ReadMultiCmdDataでp1/p2だけを取り込み、外側loopのp0加算へ進まない。孤立F7だけはValleyBellがwarning後にcmdP0Delayを残して共通加算する一方、S-MUは孤立F7をdrop、rcm2smfはwrong eventとしてthrow/ignoreする。これはmalformed-input時のValleyBell固有edge behaviorで、S-MUの不具合とは判定しない。

## 結論

0x98/0x99/0xDD/0xDE/0xDFのp0加算は仕様の例外範囲外で、ValleyBell実装とも一致する。前回の不具合候補は分類誤りによる誤検出として撤回する。

F7 continuationのp0は未解決の境界事項として残すが、現段階で不具合とは断定しない。コード変更は行わない。
