# 12-record-d7-counter-lifecycle.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [12-record-d7-counter-lifecycle.md](./12-record-d7-counter-lifecycle.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# 64件part recordの+0xD7 counter lifecycle

調査日: 2026-12-10  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
製品ソース変更: **なし**

## 結論

`0x0012924A` が `+0x131` writerのgateとして読むrecord `+0xD7` は、別のFirmware routineでincrement/decrementされるbyte counterであることを命令列で確認した。

- `0x0012F634` はnode `+0x20` が指すpart recordの `+0xD6` と `+0xD7` をそれぞれ1増やし、node `+0x07` と `+0x06` に1を設定する。
- `0x0012F61C` はnode `+0x06` がnonzeroの場合、node `+0x20` が指すrecordの `+0xD7` を1減らし、node `+0x06` をzeroにする。
- 対応する `0x0012F5FC` はnode `+0x07` を条件にrecord `+0xD6` を1減らし、node `+0x07` をzeroにする。
- 従って `+0xD7` は単なる設定flagではなく、node lifecycleに対応したcount/reference-count-like fieldと判断できる。ただし、何を数えているかという製品上の意味は未確定。
- `0x0012924A` は `+0xD7 == 0` のとき `+0x131` をzeroにし、nonzero時だけ計算・更新する。これにより、`+0x131` は少なくともこのwriterでは `+0xD7` のactive-count-like状態に連動する。
- 6 PART+ snapshotでは128 nodeの`+0x06/+0x07` flagsと64 recordの`+0xD7`がすべてzero。保存時点ではこのnode counter lifecycleのactive状態は観測されていない。

## 1. nodeからpart recordへの参照

対象node poolはRAM `0x00424364`、128 entry、stride `0x0094`。node `+0x20` longwordがpart record pointerとして使われる。routine `0x0012F634`／`0x0012F5FC`／`0x0012F61C` はこのpointerを通じてrecord fieldを更新する。

part recordは `0x00428D64` base、64 entry、stride `0x0134`。従ってnode `+0x20` のpointerは `0x00428D64 + part_index*0x0134` の形式でrecordを指す。

## 2. counter increment: 0x0012F634

対象listing: `ram-dumps/chunks-0x4000/0x12C000-0x12FFFF.txt`  
Git blob SHA-1: `209f785aa6fe64c91ae5ccff1924d43594358e2f`

命令列の要点:

1. R13にnode pointer（入口R4）を保持する。
2. `long[node + 0x20]` をR14へ読み、part record pointerとして使う。
3. `byte[record + 0xD6]` を検査する。zeroの場合はhelper `0x000539E4` を呼び、そのdelay slotで `byte[record + 0xEC]` をR4へ渡す。
4. `0x0042DBC4` のword counterを1増やす。
5. `byte[record + 0xD6]` を1増やす。
6. `byte[record + 0xD7]` を1増やす。
7. `node + 0x07` と `node + 0x06` に1をstoreする。

この処理はrecord `+0xD7` のincrementを直接確認できるwriterである。routineの全callerとhelper `0x000539E4` の製品上の意味は未確定。

## 3. counter decrement: 0x0012F61C

同じlistingの `0x0012F61C` は次の順で処理する。

1. `node + 0x06` を読む。zeroならreturn。
2. `long[node + 0x20]` からpart record pointerを取得する。
3. `byte[record + 0xD7]` を1減らしてstoreする。
4. `node + 0x06` をzeroにする。

対応する `0x0012F5FC` はnode `+0x07` を検査し、record `+0xD6` を1減らしてnode `+0x07` をzeroにする。両者は `0x0012F634` が設定する2つのnode flagと対応する。

このincrement/decrement対から、`+0xD7` はnodeごとの参照状態を集約するcounter-like fieldと解釈するのが自然。ただし、counterがvoice数・note数・slot数・その他のlifecycle数のどれを数えるかはまだ確定できない。

## 4. +0x131 writer gateとの関係

`0x0012924A` は `byte[record + 0xD7]` を読み、zeroなら `byte[record + 0x131] = 0` として終了する。nonzeroの場合だけ、helper戻り値、record `+0x12E`、`0x004226BE)、record `+0xF0` pointer先を使う計算へ進む。

従って、Firmwareの `+0x131` sourceは `+0xD7` がzeroの間はclearされ、nonzeroの間に限り再計算される構造である。これは命令列の条件関係であり、`+0x131` の製品上の値の意味や物理音声レベルとの対応は依然未確定。

詳細な`+0x131`計算・clear・snapshot値：[11-record-meter-writer-and-snapshot.md](11-record-meter-writer-and-snapshot.md)。

## 5. 6 PART+ snapshotとの照合

各snapshotはRAM base `0x00400000`、size `0x40000`。各nodeについて `0x00424364 + i*0x94 + 6/7`、各recordについて `0x00428D64 + p*0x134 + 0xD7` を検査した。

| Snapshot | node +0x06 nonzero / 128 | node +0x07 nonzero / 128 | record +0xD7 nonzero / 64 |
|---|---:|---:|---:|
| `baseline-before-part-00.bin` | 0 | 0 | 0 |
| `after-part-plus-16.bin` | 0 | 0 | 0 |
| `after-part-plus-32.bin` | 0 | 0 | 0 |
| `after-part-plus-48.bin` | 0 | 0 | 0 |
| `after-part-plus-64.bin` | 0 | 0 | 0 |
| `after-part-plus-65.bin` | 0 | 0 | 0 |

この結果はPART+操作後の保存snapshotにおける観測であり、演奏中・note on/off処理中の状態ではない。counterが一時的に増える瞬間を否定しない。

## 6. 次の調査

1. `0x0012F634`、`0x0012F5FC`、`0x0012F61C` の全callerまたはcallback登録先を特定し、node生成／破棄の条件を追う。
2. `0x0042DBC4` global counterの意味と、`0x000539E4` helperの処理を確認する。
3. 実演奏中のRAM snapshot／traceでnode flags、record `+0xD7)、record `+0x131` の時系列を照合する。
4. `0x001F528C` mapping table raw bytesの取得を継続する。

製品ソースは変更しない。
