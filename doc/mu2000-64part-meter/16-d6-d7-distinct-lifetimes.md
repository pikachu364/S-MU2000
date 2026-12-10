# record +0xD6/+0xD7の異なるlifecycle — 現行要約

## 位置づけ

D6／D7のregistration、partial cleanup、full cleanupの差を整理する。詳細は [16-d6-d7-distinct-lifetimes-history.md](16-d6-d7-distinct-lifetimes-history.md)。

## 1. 確認済みの相対的なlifecycle差

- registration `0x0012F634` はrecord `+0xD6/+0xD7` を両方incrementし、node `+0x07/+0x06` を両方setする。
- partial cleanup `0x00132150` は `0x0012F5FC` によりD6とnode `+0x07` を解除するが、見えている経路では `0x0012F61C` を呼ばず、D7とnode `+0x06` が残る。
- full cleanup `0x0012ED88` は `0x0012F5FC` と `0x0012F61C` を順に呼び、残るcounter／flagを解除してからnodeをunlinkする。
- meter source writer `0x0012924A` はD7がnonzeroの場合に `+0x131` を再計算する。

## 2. 解釈上の留保

コード上でD6とD7のlifecycleが異なることは確認済み。ただし、製品上のkey-down／voice／release-tail／node allocation等のどれに対応するかは未確定。中立的に「短いphase counter」「node lifetime counter」と呼び、実演奏中traceなしに意味を断定しない。

## 3. 現在の未解決事項

- `0x000539E4` first-registration helperの効果。
- D6がzeroへ戻る際の対になる処理の有無。
- `0x0012F452` 等の間接helperがnode `+0x06` を変更する可能性。
- D7のzero/nonzero境界と `+0x131` 更新の時系列。
- 実演奏中のnode list、flags、D6／D7、global counter、`+0x131` の同時観測。

## 4. 詳細履歴

partial／full cleanupの命令列と当時の解釈・訂正は [16-d6-d7-distinct-lifetimes-history.md](16-d6-d7-distinct-lifetimes-history.md) を参照。
