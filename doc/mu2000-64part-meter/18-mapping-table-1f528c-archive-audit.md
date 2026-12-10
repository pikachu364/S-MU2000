# mapping table 0x001F528C archive audit — 履歴要約

## 位置づけ

本書はRound 56時点のarchive収録範囲監査であり、Round 57のprivate-data archive拡張によって当初の結論はsupersedeされている。元の監査記録は [18-mapping-table-1f528c-archive-audit-history.md](18-mapping-table-1f528c-archive-audit-history.md) に保持する。

## 現在有効な結論

- `0x001F528C` の64-byte mapping dataは後続archiveで取得済み。
- 先頭64 byteは0x00～0x3Fを各1回含むpermutation。
- readerとmapping値の詳細は [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) を参照。
- 従って本書の旧結論「raw data未収録」「64値未確定」を現在の状態として引用しない。

## 履歴の読み方

以下の履歴本文は、Round 56当時に確認できたarchiveの範囲・未取得資料・次の調査案を記録したもの。現在のarchive状態やmapping tableの値を示すものではない。
