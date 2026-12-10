# 11-record-meter-writer-and-snapshot.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [11-record-meter-writer-and-snapshot.md](./11-record-meter-writer-and-snapshot.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

# 64件part recordの+0x131 writerとRAM snapshot照合

調査日: 2026-12-10  
ソース解析基準: `4032712f56184d795e8d739036dd6b4915d524ab`（変更なし）  
ROM/RAM資料branch: `data/split-rom-dump-0x4000`  
製品ソース変更: **なし**

## 結論

64件recordの `+0x131` byteは、16-mode表示処理 `0x001291BE` が `0x001F528C` mappingを介して読み出すsourceである。今回、同byteを更新するFirmware routineの一つとして `0x0012924A` を確認した。

- record baseは `0x00428D64`、strideは `0x0134`。
- `0x0012924A` はrecord `+0xD7` をgateとして確認し、zeroなら同recordの `+0x131` をzeroにする。
- gateがnonzeroの場合は `0x0012C7FC` 等の計算結果、record `+0x12E`、RAM word `0x004226BE`、record `+0xF0` が指すobjectを使って値を算出し、最終的に `+0x131` へbyteを書き込む。
- `0x001292D4` は64 recordをstride `0x134` で走査し、全recordの `+0x131` をzero clearする。
- 現行6 RAM snapshotでは、64 recordすべての `+0xD7` と `+0x131` が全点zero。従ってこの保存状態ではwriterのnonzero gate branchとnonzero meter sourceを観測していない。
- mapping table `0x001F528C` のraw bytesは、現行dump archiveに含まれず、実値は未確定。

この結果はwriter処理の存在とsnapshot時点の値を示す。 `+0x131` の製品上の意味（音声ピーク、イベント活動量、その他のscale済み指標か）は、まだ断定しない。

## 1. record +0x131 readerとの接続

`0x001291BE` は `0x001F528C` を64 byte分走査する。各map byteが64未満なら、

```
record = 0x00428D64 + map * 0x0134
source = byte[record + 0x0131]
```

を読み、local 64-byte bufferへ格納する。map byteが64以上の場合はlocal bufferへzeroを格納する。16-mode caller `0x000D13AE` はこのlocal bufferをstack+28に用意し、後段 `0x000D151C` が選択indexのsource byteを `0x0043E240` へ供給する。

従って `+0x131` は64件recordから16-mode work bufferへ値を渡すFirmware側source fieldである。ただしmapping tableの並びと各map値がどのpartを指すかは未確認。

## 2. +0x131 writer: 0x0012924A

対象listing: `ram-dumps/chunks-0x4000/0x128000-0x12BFFF.txt`  
Git blob SHA-1: `209f785aa6fe64c91ae5ccff1924d43594358e2f`

命令列の要点:

1. `0x0012924A` でrecord pointerをR13へ保持する。入力indexから `0x00428D64 + index * 0x0134` を作る。
2. `byte[record + 0xD7]` を読む。
3. zeroの場合は `byte[record + 0x131] = 0` として終了する（storeは `0x0012926E`）。
4. nonzeroの場合は `0x0011569C` を呼んだ後、`0x0012C7FC` にrecord pointerを渡す。
5. helper戻り値に `byte[record + 0x12E]` を加え、`word[0x004226BE]` を差し引く。符号付き結果は0～128へclampされる。
6. `0x001292F4` のhelperを通じてrecord `+0xF0` が指すobjectを参照し、係数計算を行う。
7. 計算結果を8bit値へ変換し、`byte[record + 0x131]` へstoreする（`0x001292B0`）。

ここで確定しているのは命令列上のデータ依存とstore先であり、各fieldの製品上の意味ではない。`0x0011569C`／`0x001156B4` は同routineの前後で呼ばれる状態制御helperとして扱い、meter値の意味とは切り離す。

## 3. +0x131全件clear: 0x001292D4

同じlistingの `0x001292D4` はrecord baseを `0x00428D64` に設定し、64件分を走査する。1 loopで2 recordずつ処理し、各recordの `+0x131` にzeroをstoreする。stride `0x0134` を2回進め、64件すべてをclearする構造である。

これは `+0x131` が初期化・状態遷移でzero化される経路があることを示す。ただしclear routineの全callerと実行条件は未確定。

## 4. 6 RAM snapshotの再検証

snapshotはすべて256 KiB、RAM base `0x00400000`。record base `0x00428D64` はsnapshot内offset `0x28D64` に対応する。各part `p=0..63` について次を読み取った。

```
snapshot_offset(p, field) = 0x28D64 + p * 0x0134 + field
```

| Snapshot | Git blob SHA-1 | 64件の+0xD7 nonzero数 | 64件の+0x131 nonzero数 |
|---|---|---:|---:|
| `baseline-before-part-00.bin` | `6b0e50c2e57d3c2ec8f7e5a2587ed7b12b17d12a` | 0 | 0 |
| `after-part-plus-16.bin` | `c73b91d17c9164749698651400c56e6627e077e3` | 0 | 0 |
| `after-part-plus-32.bin` | `aed3fbf81d6ad869580a7cd7ae9faf86c3c43587` | 0 | 0 |
| `after-part-plus-48.bin` | `abdf387ccecfdcc7ef0770199a6de3c352dded14` | 0 | 0 |
| `after-part-plus-64.bin` | `7e1b92704a1e14ca355841ada414acff77ea2dd4` | 0 | 0 |
| `after-part-plus-65.bin` | `6c003a36709c9570a95633a4099fdeb10aa9ea63` | 0 | 0 |

`+0x12E` は6 snapshotすべてで64件ともnonzeroだったが、byte値の製品上の意味は未確定。今回の結果から、`+0xD7` がzeroの保存状態では `0x0012924A` のgateにより `+0x131` がzeroになるというコード条件と、実測snapshotが整合する。

注意: これらはPART+操作系列の保存状態であり、発音中・イベント受信中の連続traceではない。従って「演奏中も常にzero」とは結論しない。

## 5. dump coverageとmapping table

現在参照可能なROM listing chunkは `[0x000000, 0x160000)` で終了する。`0x001F528C` はこの範囲外であり、6 RAM snapshotも `[0x00400000, 0x00440000)` の256 KiB領域であるため、mapping table本体のbytesを含まない。manifestにも同addressを覆う独立extractは見つからなかった。

従って、現在の資料から確定できるのはmapping tableの参照式と範囲であり、64 entryのraw valueではない。値を推測してpart順を決めない。

## 6. 次の調査

1. `0x0012924A` と `0x001292D4` の全caller／dispatch登録元を追い、nonzero gate branchがどのイベント・状態で実行されるか確認する。
2. `0x00428D64 + index*0x134 + 0xD7` のwriterと、`+0xF0` pointerの設定元を追う。
3. `0x001F528C` のraw ROM bytesまたは実行時memory dumpを取得する。取得できるまではmapping順を未解決のまま保持する。
4. 発音中のRAM snapshotまたはtraceを取得し、`+0xD7` gateと`+0x131` sourceが連動するか確認する。
5. `0x0043E00C` gateのwriter／生成元は別課題として継続し、今回の`+0x131` writerと混同しない。

製品ソースは引き続き変更しない。
