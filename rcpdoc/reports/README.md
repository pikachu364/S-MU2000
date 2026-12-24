# 過去レポート

このディレクトリには、以前作成した作業レポートを当時の記録として保存します。既存の `doc/` 内のファイルは削除・移動せず、ここには引き継ぎ用コピーを置きます。

- [2026-10-15 — RCP2対応 作業レポート](rcp2-local-progress-2026-10-15.md)
- [2026-10-16 — S-MU2000 RCP2 対応 作業レポート](rcp2-work-log-2026-10-16.md)

現在の作業状態と次のタスクは、親ディレクトリの [README.md](../README.md)、[FACTS.md](../FACTS.md)、[HYPOTHESES.md](../HYPOTHESES.md)、[NEXT_STEPS.md](../NEXT_STEPS.md) を参照してください。


- [2026-11-01 — G36 zero-velocity note / SC-8850 SysEx調査](g36-zero-velocity-sysEx-analysis-2026-11-01.md)

## 2026-12-24 — E7段階的テンポ変更の不具合調査

RCP2のE7 Tempo Modifierについて、p2が0以外の場合に必要なテンポ補間がS-MU2000の時間変換処理に反映されていないことを確認した。ライセンス調査とは分離し、詳細を `2026-12-24-rcp2-e7-gradual-tempo.md` に記録した。現時点では不具合報告のみで、ソース修正・テスト追加は未実施。

- [2026-12-24 — RCP2 F0..FF command p0 delay候補 — 誤検出の訂正記録](2026-12-24-rcp2-command-delay-boundary.md)

- [2026-12-24 — RCP2 Yamaha D0..D3 SysEx command mismatch](2026-12-24-rcp2-yamaha-d0-d3-sysex.md)
