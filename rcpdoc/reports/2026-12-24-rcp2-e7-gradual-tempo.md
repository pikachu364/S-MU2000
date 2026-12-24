# RCP2 E7 段階的テンポ変更の未実装

- 調査日: 2026-12-24
- 対象ブランチ: `feature/rcp2-parser-skeleton`
- 対象ファイル: `src/rcp.cpp`
- 分類: 機能不具合候補（ライセンス調査とは独立）
- 状態: 原因箇所を特定。修正・テストは未実施。

## 概要

RCP2のE7 Tempo Modifierは、p1でテンポ倍率を指定し、p2でテンポ変更の補間時間を指定する。p2が0なら即時変更、1..255なら指定時間をかけて目標テンポへ段階的に移行する。

S-MU2000ではp2を `tempo_event.gradual` に格納しているが、確認した `src/rcp.cpp` では後段処理から参照されていない。秒変換処理はE7の目標テンポをイベントtickから即時適用している。そのため、p2が非0のE7イベントで、元のRCP再生と異なるテンポ推移・イベント時刻になる可能性が高い。

## 根拠

### RCP形式定義

ValleyBell/MidiConvertersの公開資料 `RCPFormat.txt` はE7を次のように定義している。

- p1: multiplicator。0x20 = 50%、0x40 = 100%、0x80 = 200%。
- p2: 0なら即時テンポ変更、1..0xFFならp2 ticksにわたる補間。

参照: https://github.com/ValleyBell/MidiConverters/blob/master/RCPFormat.txt

### S-MU2000

`src/rcp.cpp` の確認箇所：

- `decode_tempo_event`: `out.gradual = raw.p2;` として保存。
- `convert_timeline_to_seconds`: 現在の `tempo_us` を使ってtick差を秒へ変換し、tempoイベントを受け取ると `tempo_us = source.event.tempo.microseconds_per_quarter;` と即時更新する。
- `src/rcp.cpp` 全体を検索した範囲では `gradual` の参照は代入箇所のみ。

確認時の `src/rcp.cpp` blob SHA: `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`

参照: https://github.com/pikachu364/S-MU2000/blob/feature/rcp2-parser-skeleton/src/rcp.cpp

### rcm2smf

`rcm_converter.js` のテンポ出力処理では、E7のp2（vel）が0なら即時変更し、非0なら `gradSteps` に基づく複数のテンポ値を計算してTempo Meta Eventを生成している。

参照: https://github.com/shingo45endo/rcm2smf/blob/master/rcm_converter.js

## 再現条件・影響

- E7イベントのp2が0: 現行実装の即時変更と整合する可能性がある。
- E7イベントのp2が非0: 現行実装は補間を行わず、目標テンポをイベント位置で即時適用する。
- 影響: そのE7イベント以降の実時間、後続イベントの秒位置、SMFテンポイベント列が正しい補間結果と異なる可能性がある。

## 修正方針案

1. rcm2smfの `gradSteps` 算出・補間規則を確認し、RCP2のp2の意味と単位を明確化する。
2. 補間中のテンポをtick単位または適切な離散単位で生成する。
3. 補間終了時に目標テンポへ正確に到達させる。
4. 補間中に次のE7イベントが来た場合、即時変更・補間の再開始・キャンセルの規則を確認する。
5. 初期BPM、倍率境界、p2=0、p2=1、最大p2、途中で再度E7が来るケースをテストする。
6. 秒変換とSMF Tempo Meta Event出力が同じテンポ曲線を参照する設計にする。

## 未確認事項

- `gradSteps` の正確な定義・刻み幅と、RCP2プレイヤー互換の詳細。
- p2が表す補間時間の実際の再生機器上の丸め規則。
- 補間中に次のE7が発生した場合の公式動作。
- S-MU2000の既存テストでE7 p2非0を扱っているか。

## 注意

これはコード上の未使用フィールドと変換ロジックの差から特定した機能不具合候補であり、実ファイルによる再現テストはまだ行っていない。ライセンス違反の証拠として扱わない。
