# `0x00132AA8` handler・record pointer・meter入力 — 現行要約

## 位置づけ

`0x00132AA8` handlerの引数、64件part record配列、node pool、meter入力、上位dispatch候補の調査要約。詳細なRound 21～40の記録、命令列、snapshot照合、訂正履歴は [09-132aa8-caller-record-pointer-history.md](09-132aa8-caller-record-pointer-history.md) に保存している。

## 1. 確認済みのhandler動作

- `0x00132AA8` は入口引数R4をrecord base、R5をrecord内の範囲検査対象、R6をbyte値として保持する。
- record field条件を検査し、R6がzeroの場合は `0x00132A34` 側の別event処理へ進む。
- 条件を満たすnonzero R6の経路では、record `+0xEC` のbyteをassignment値として扱い、descriptor `+0x132` がnonzeroの場合に `0x000C0B96` へ値を渡す。
- `0x000C0B96` はR5のbyte値を2倍にし、PartAssignが一致する有効slotのrecord `+0x0C` wordへ書く。
- R5=note number、R6=note velocityという解釈は命令条件と整合する強い推定だが、上位callerでの引数生成を確定するまでは製品上の定義として扱わない。

## 2. record配列とnode pool

- part record配列はRAM `0x00428D64` 基点、64件、stride `0x0134`。
- record `+0xEC` はmapping byte、`+0xED` はrecord indexとして使われる構造が確認されている。
- node poolはRAM `0x00424364` 基点、128 slot、stride `0x0094`。
- node `+0x20` はpart recordへのowner pointerとして使われる。7 snapshotでnode owner fieldと64件record baseの一致を照合している。
- record配列がmeter pathのscale処理で参照されることは確認済み。ただし、各handlerのR4へ具体的なrecord indexを設定する上位dispatchは別途追跡が必要。

## 3. selector／callback経路との区別

`0x00130ADC` のcallback dispatcher、`0x001F5584` 等のtable候補、object `+0x24`、receive queue／buffer parserの経路を追跡している。ただし、addressの重複やsnapshot上のpointer値だけでtable alias・callback entryの意味を確定しない。

現在のPART selector dispatchの入口・record `+0xF6` 経路は [08-dispatch-stub-registration-followup.md](08-dispatch-stub-registration-followup.md) と [01-display-and-meter-core.md](01-display-and-meter-core.md) §1.6の図を参照する。AA8 handlerのR4 record pointer経路と、CFB8 dispatchのrecord `+0xF6` 入力を同一の経路と決めつけない。

## 4. 現在の未解決事項

1. AA8 wrapperを選ぶ最上位caller／登録tableと、AA8入口R4の具体的なrecord index生成。
2. R5／R6の厳密な引数契約と、note/event handlerの上位caller。
3. descriptor `+0x132` の全writerと設定条件。
4. `0x001F5584` callback tableの実entry、selector生成元、address重複のmemory mapping上の説明。
5. object `+0x24` に保持されるpointerの具体的なrecord種別・用途。
6. 7 snapshotでrecord `+0xF6` がzeroである理由と、PART操作によるwriter実行の有無。

## 5. 詳細履歴

Round 21～40の全調査経緯、候補callerの検証、訂正、snapshot比較、ROM coverageの限界は [09-132aa8-caller-record-pointer-history.md](09-132aa8-caller-record-pointer-history.md) を参照。現行のselector dispatch結論は [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) と [ACTIVE-TASK.md](ACTIVE-TASK.md) を優先する。
