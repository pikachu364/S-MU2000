# Dispatch stub登録・選択元 — 現行要約

## 位置づけ

`0x0012CFB8` などのdispatch entry、descriptor／callback登録、selector、record pointerの経路を整理するテーマ別要約。詳細なRound記録・逆アセンブル根拠・snapshot照合・訂正履歴は [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) に保存している。

## 1. entryの区別

- `0x0012CF98` は `0x0012CF96 RTS` のdelay slotにある命令であり、独立したdispatch entryではない。
- `0x0012CF9A` はrecord baseをR4として扱う別helper。
- 明示的なdispatch siteとして `0x0012CFB8` を確認している。delay slotで `byte[record+0xF6]` をR4へ読み、`0x000D0C40` へtail dispatchする。
- このdispatchから先では、R4→R14、helper、65上限、state gateを経て `0x0042158F` の更新処理へ進む経路が整理されている。mode byte `0x0042158D` とselector state `0x0042158F` は別の制御値である。

## 2. descriptor／callback構造

- work base、descriptor列、B8／BC object、callback array、wrapperなど複数の間接dispatch機構を確認している。
- これらの構造が存在することと、特定stub群への最終接続が確定したことは区別する。
- `0x0004B946` はlongword table `0x00162BBC` を使い、index 0～20を許可してdispatchする。index 3のentry addressは `0x00162BC8`。
- 2026-12-10に追加されたprivate-data listing `0x160000-0x163FFF.txt` で、entry 3のlongwordは `0x0004B83C` と確認できた。対象routineの命令列も `0x048000-0x04BFFF.txt` で確認できる。従って、entry実値未取得というRound 22の結論は解消済み。

## 3. 現在の未解決事項

1. `0x0012CFB8` に至る上位caller／runtime dispatchの全体。
2. dispatch時にR4へ渡されるrecord baseの生成元と、対象record indexの決定方法。
3. record `+0xF6` のwriterと、PART操作時に値が変化する条件。
4. `0x0004B83C` の製品上の役割、およびtype32／33 BC callback経路と元のstub groupとの正確な対応。
5. descriptor／callback tableの実entryと、snapshot上の値が静的構造に対応する条件。


## 4. PART selector経路の図

PART操作から `0x0042158F` 更新までの全体図（実線＝静的に確認済み、破線＝動的caller未確認）は [01-display-and-meter-core.md](01-display-and-meter-core.md) §1.6 を参照する。

この資料で確認しているのは `0x0012CFB8` entry以降の命令経路である。PART+／PART-操作がどのcallback／runtime dispatchを経てentryへ到達するか、R4のrecord baseがどこで生成されるか、record `+0xF6` がどこで書かれるかは未確認であり、図中でも破線として扱う。

## 5. 現行状態の優先順位

最新のdispatch入口・caller境界・PART接続の整理は [ACTIVE-TASK.md](ACTIVE-TASK.md) のRound 62～66、および [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.9～§1.10を参照する。古いRound内の仮説・未解決一覧を現行結論として再利用しない。

## 6. 詳細履歴

全Roundの調査記録、候補dispatcherの除外理由、table境界、dump coverage、訂正は [08-dispatch-stub-registration-followup-history.md](08-dispatch-stub-registration-followup-history.md) に保持している。Round 22のdump未取得結論は、後続archive拡張によって更新された。
