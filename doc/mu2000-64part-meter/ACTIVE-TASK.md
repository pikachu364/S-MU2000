# 現在の作業 — 64パートメーター調査

<badge>現在の作業</badge>

最終更新: 2026-12-10  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`

## 現在の焦点

**PART selector `0x0042158F` の動的な入力元を確定する。**

コード上では、`0x0012CFB8` がrecord pointerを受け取り、record `+0xF6` のbyteをR4へ渡して `0x000D0C40` へtail dispatchする。`0x000D0C40` は条件判定後に `0x0042158F` を更新する。一方、+0xF6 byte自体を更新する静的writerは少なくとも4系統ある。さらに+0xF6を基点に+0xF7..+0xFAを更新する別経路 `0x001390BC` も確認した。`0x001396B4` はR4基点の `+0xF6..+0x115` を32 byte更新し、`0x0106AC00` の16-word groupをsourceにする。別の `0x00139800` は `+0xF6/+0xF7` の2 byteを更新し、`0x001385B6` helper／`0x01070884` tableを経由する。さらに `0x00139570` は `+0xF6..+0xFA`、`0x0013932A` は `+0xF6..+0xFC` を更新し、それぞれ `0x0106BE04`、`0x01051A28` 等の別source経路を持つ。前者のtable `0x0106AC00` は `0x001359BA` で0x400 wordを0x0FFF初期化し、`0x0013AA0E`（内部のtable base loadは`0x0013AA14`）が空きentry検索・登録に使う同一RAM領域であるが、tableの論理構造と `+0xDB` の対応は未確定。ただし、そのR4がdispatch入力recordと同一か、PART+／PART-操作からwriter・dispatchへ到達するか、record baseがどこで生成されるかは未確認。snapshot上の値の相関を実行時の因果関係として扱わない。

## 次に行う調査

1. **writer上位caller／R4生成元:** `0x0013A372`（writer `0x001396B4`）、`0x0013A3D2`（writer `0x00139800`）、`0x0013A246`（writer `0x00139570`）、`0x0013A6A2`（writer `0x0013932A`）を別routineとして、それぞれの上位callerとR4生成元を追跡する。`0x0013A32A` はfunctionではなく `0x00D8` constant。
2. **record pointer:** dispatch時にR4へ渡されるrecord baseとrecord indexの生成元を特定する。
3. **入力byte writer／隣接payload updater:** 既知4 writerの追加callerを調べる。加えて `0x001390BC`（record+0xF6基点で+0xF7..+0xFAを更新）のabsolute literal xrefと上位callerを調べる。既知4 writer addressに加え `0x001390BC` も同じ32 chunkでabsolute literal xrefを検索し、`0x0013A138` の1箇所のみ検出。indirect／computed／callback経路は未監査。追加payload updaterのsource global `[0x01070604]` は `0x00138C88` がR12をstoreする。`0x00138C34` の直近callerは `0x001132DE` と判明。次は `0x001132DE` の上位callerと、そこへ入るR12の設定元を追う。既知caller 4 entryおよびdispatch reader `0x0012CFB8` を直接targetとするBSRも検出なし。JSR/JMP indirect、BSRF/BRAF、trampoline、RAM callback registrationは未監査。
4. **操作差分:** PART+／PART-を個別に操作した前後のRAM差分または実行traceを取得し、両操作が共通経路か別経路かを判定する。
5. **別writerの切り分け:** `0x000D3ED4` の `0x0042158F` writerがどのstateで動くかを、PART操作側のwriterと分けて調べる。

## 確認済みの足場

- `0x0012CFB8` → record `+0xF6` read → `0x000D0C40` の静的な命令経路。
- `0x0106AC00` が0x400-wordのsentinel付きslot tableとして初期化・割当され、`0x001396B4` が16-word groupを読み出して `+0xF6..+0x115` の32 byteを書き込む処理、および `0x0013A372` 内の条件付きcall（実際のJSRは `0x0013A3C0`、直前のliteral loadが `0x0013A3BC`）。
- 別writer `0x00139800` が `+0xF6/+0xF7` の2 byteを更新し、helper `0x001385B6`／table `0x01070884` をsource経路に使うこと。直接callsiteは `0x0013A3D2` 内の `0x0013A454`（JSR）。`0x0013A450` はliteral load。
- `0x00139570` が `+0xF6..+0xFA` を更新し、`0x0106BE04` の36-byte entryを参照すること。直接callsiteは `0x0013A246` 内の `0x0013A294`。
- `0x0013932A` が `+0xF6..+0xFC` を初期化・更新すること。直接callsiteは `0x0013A6A2` 内の `0x0013A6CA`。
- ROM listing `0x100000..0x17FFFF` の32 chunkを対象にした既知4 writer addressのabsolute literal xref監査。各writer addressのliteral表記は既知callerの1箇所ずつで、他chunkでは未検出。さらに既知caller 4 entryとdispatch reader `0x0012CFB8` をtargetとする直接BSRを同範囲で調べたが検出なし。relative/computed/indirect/callback経路は未監査。
- `0x0013A372` 内で `(byte[R4+0xD8] & 0xF0) == 0x20` のbranchに入り、`+0xDD` を更新した後、`0x0013A3C0` のJSR delay slotで `[R4+0xC0] = R4+0xF6` を保存してwriterを呼ぶ処理。`0x0013A32A` はoffset constant `0x00D8` でありroutine entryではない。
- `0x001359BA` が `0x0106AC00` から0x400 wordを `0x0FFF` で初期化し、`0x0013AA0E` が同じ0x400 word領域を空き値検索・登録に使う静的処理。
- `0x000D0C40` 内のhelper／入力範囲／state gateと `0x0042158F` store。
- PART+ snapshotで `0x0042158F` が `00 / 10 / 20 / 30 / 40 / 41` と観測されたこと。
- `0x000D3ED4` に別writerが存在し、既存PART+ snapshot値とは一致しないこと。
- 保存済み7 snapshotでは `0x00428D64` 基点の64 recordすべてで `+0xF6=00`。この配列をdispatch入力baseとする仮説は支持されていない。

## 現時点で確定していないこと

- PART+／PART-操作から `0x0012CFB8` へ至る動的caller chain。
- R4のrecord base／record index生成元。`0x0013A372` のR4と `0x0012CFB8` のR4が同一record系かも未確認。
- 4系統の+0xF6 byte writerおよび追加payload updater `0x001390BC` とdispatch readerのrecord base同一性、およびPART操作時の更新有無。
- `0x0042158F` の正式なbit field・製品上の番号体系。
- `0x000D3ED4` とPART操作時のselector更新との関係。
- `0x0004B83C` の製品上の役割、および元のstub groupとの正確な対応。

## 関連する現行資料

- [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) — 現在有効な結論・確度・根拠資料
- [01-display-and-meter-core.md](01-display-and-meter-core.md) — selectorと16／32／64表示処理の全体像
- [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) — dispatch entry／descriptor／callback構造
- [09-132aa8-caller-record-pointer.md](09-132aa8-caller-record-pointer.md) — record pointerと別handler経路
- [21-record-f6-writer-and-base-followup.md](21-record-f6-writer-and-base-followup.md) — `+0xF6` writer候補と未解決caller chain
- [ACTIVE-TASK-history.md](ACTIVE-TASK-history.md) — 完了済みRound 1～67の旧記録をそのまま保存

## 完了済みRoundの扱い

完了済みRoundの詳細説明は上記履歴ファイルへ移管した。現在の作業判断には本書の「現在の焦点」「次に行う調査」「確定していないこと」だけを使用する。過去Roundの「次」「未解決」は当時の記録として読む。


## 追加調査結果 — 0x001132DE上位caller（2026-12-11）

- ROM listing `[0x100000,0x180000)` の32 chunkで `0x001132DE` のabsolute literal xrefを検索したが、routine entry自身以外は検出なし。
- routine entryではR12を変更せず `0x00138C34` をJSRする。従って `[0x01070604]` にstoreされるR12値は `0x001132DE` のentry時点で既に設定されている。
- `0x001132DE` は `0x00138C34` 呼び出し後も `0x0043E23A == 0x54` 条件に応じた処理を続ける。
- 上位caller／R12の設定元は未確定。absolute literal xrefなしはindirect dispatch／callback経路の不存在を意味しない。

**次:** `0x001132DE` へのindirect dispatch／callback registrationと、R12 entry値の生成元を追う。

- 追加監査: `0x001132DE` を直接targetとするrelative `BSR` はROM listing 32 chunk内で検出なし。absolute literal xrefもentry自身以外はなし。
- これらは上位caller不存在の証明ではない。register-indirect／BSRF・BRAF／trampoline／callback tableは未監査。

**次:** `0x001132DE` へのindirect dispatch／callback registrationを探し、entry時R12の設定元を特定する。
- 追加: adjacent halfword pair `0x0011, 0x32DE`（32-bit absolute pointer候補）も対象32 chunkで検出なし。relative-offset／encoded pointer／RAM callback registrationは未監査。


## 追加調査 — global [0x01070604] の複数store path

- `0x00138C88` 以外に、`0x00136892`（初期値 `0x01000000`）、`0x001377EE`（`0x0106BE04 + index*36 + 0x10` のword）、`0x001390B2`（record +0xF6..+0xFAをpackした値に `0x01000000` を加えた値）も `[0x01070604]` へstoreする。
- `0x001368E2`／`0x001368F2`／`0x00136900` は隣接global `[0x01070608]` と組み合わせてrange/current-end風の演算を行う。
- `0x001390BC` はglobal値から `0x01000000` tag/baseを戻してpayload byteへunpackする。
- globalは複数経路で使われるため、単一のsource pointerとは断定しない。各store pathのcaller／実行条件、`0x001132DE`との接続は未確定。

**次:** `[0x01070604]` の各store pathのcallerと状態条件を分離し、`0x001132DE`へのindirect dispatch／R12入力との接続を調べる。
- xref監査をROM listing `[0x000000,0x1F6000)` の126 chunkへ拡張。absolute literal `001132DE` はroutine entry行以外に検出なし、直接targetとなるrelative `BSR` も検出なし。
- register-indirect／BSRF・BRAF／computed address／callback tableは未監査。上位caller未特定。
