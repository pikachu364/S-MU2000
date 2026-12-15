# Round 98 — 0x00402DD8 full-ROM literal xref audit

調査日: 2026-12-15  
対象: private-data ROM disassembly listing branch `data/split-rom-dump-0x4000`  
対象RAM address: `0x00402DD8`（source code上のoffset `0x2DD8`）  
関連pipeline: `0x0043E240`、`0x0043E282`  
製品ソース／ROM／RAM dumpの変更: **なし**

## 1. 目的

Round 97で残っていた `0x00402DD8` のROM reader／writer／clear xrefについて、従来の `[0x0C0000, 0x100000)` 限定走査を、private-data branchに存在するdisassembly listing全体へ拡張する。あわせて、meter計算結果を格納するE240と平滑化先E282の命令列を確認する。

## 2. 対象listingと範囲

private-data branch `pikachu364/S-MU2000-private-data:data/split-rom-dump-0x4000` の `ram-dumps/chunks-0x4000-*` を使用した。chunk README／manifestのaddress conventionに従い、chunkは0x4000-byte単位のaddress windowで、disassembly source linesを保持する。

今回追加で取得・検索した範囲:
- `0x000000–0x07FFFF`: 32 chunks
- `0x080000–0x0BFFFF`: 16 chunks
- `0x100000–0x1F5FFF`: 62 chunks（`0x100000–0x17FFFF` 32 chunksと、`0x180000–0x1F5FFF` 30 chunks）

Round 97で先に検索した範囲:
- `0x0C0000–0x0FFFFF`: 16 chunks

したがって、listingが提供されている全体区間 `[0x000000, 0x1F6000)` の126 chunksについて、`0x00402DD8`／`0x00002DD8` の完全な直接literal表記を検索した。

## 3. 0x00402DD8 direct literal xref

検索語:
- `00402DD8`
- `00002DD8`

全126 chunksで一致行は検出されなかった。

この結果は、提供されたROM listingにおける完全な直接literal表記の不検出に限る。RAM base pointerをregisterに保持しoffset `0x2DD8` を加える方式、分割immediate、register-indirect、table dispatch、runtime patch、ROM外codeなどは未監査である。したがってFirmware reader／writer／clear経路の不存在を意味しない。

## 4. E240／E282 pipelineの直接参照を確認

**重要な監査訂正:** 初回の全範囲走査ではE240／E282を全126 chunksで検索したと記載していたが、Round 97で先に取得済みの `0x0C0000–0x0FFFFF` 範囲では `0x00402DD8`／`0x00002DD8` のみを検索していた。従って、E240／E282の全範囲不検出という前回記述は誤りであり撤回する。

今回 `0x0D0000–0x0D3FFF` chunkを追加確認し、E240／E282の直接literal loadとread/write命令列を確認した。

### 4.1 E240 writer

- `0x0D140C` はPC-relative literal poolから `0x0043E240` をR13へロードする。
- `0x0D1490–0x0D1494` はindex R14をR13へ加算し、destination pointer `E240 + index` をstackへ保存する。
- `0x0D1498–0x0D149A` は `0x000C0C18` を呼び、delay slotでR4へindex-related inputを加える。
- return後、`0x0D14A0` がR0を保存済みdestinationへbyte storeする。別branchにも `0x0D14AE–0x0D14B6` の同型storeがある。
- 同じwriter patternは `0x0D1768`、`0x0D17DE–0x0D17E6`／`0x0D17F4–0x0D17FC`、および他のcaller blockでも確認できる。

これにより、E240をbase pointerとして計算結果byteを書き込む命令経路は静的に確認できた。全callerの到達条件や実行時の更新頻度は別途監査が必要。

### 4.2 E282 smoothing

- `0x0D1768` はR13へ `0x0043E240`、`0x0D1770` はR9へ `0x0043E282` をロードする。
- `0x0D1870–0x0D1884` はE240[index]とE282[index]をbyte readし、加算後に右シフト1回を行い、平均値をE282[index]へstoreする。
- 同型の平均化処理は `0x0D1A52–0x0D1A68`、`0x0D1C22–0x0D1C38`、`0x0D1DFE–0x0D1E14` にも存在する。
- `0x0D1A14` 等は `0x0043E00C` をbaseとしてindex別byteを参照し、更新判定に使う。

したがってE282をE240と前回値の平均化先として扱う既存説明は、少なくとも上記の命令列によって支持される。E240/E282のbyteが製品上どの単位・表示量を表すか、波形peakと同じかは依然未確定。

### 4.3 計算routineとの接続

`0x000C0C18` は3候補slotを走査し、indexに対応する最大word値を選ぶ。その後 `0x001294E8` を呼ぶ。`0x001294E8` はmapping table `0x001F528C` とrecord base `0x00428D64`、stride `0x0134)、record field等を使って計算し、結果をR0で返す。E240へのstore自体は、上記0x0D側callerが戻り値R0をdestination pointerへ書く箇所である。

## 5. 現時点の結論

1. `0x00402DD8`／`0x00002DD8` の完全な直接literal xrefは、listing全126 chunksで未検出。
2. E240への計算結果byte store、およびE240[index]とE282[index]の平均化storeは、`0x0D0000–0x0D3FFF` の具体的な命令列で確認できた。
3. したがって、C++ `METER_SRC=0x2DD8` source commentが説明するsourceとFirmware E240/E282 pipelineは、関連の可能性は残るものの、両者を直接接続するROM命令列はまだ確認できていない。
4. E240/E282の64件すべてが動作中に更新されること、実機での値の意味、表示値と波形peakの同一性はruntime captureで検証する必要がある。

## 6. 次の作業

- `0x00402DD8` に対するbase+offset／computed／indirect accessを、SH系命令列のRAM base pointer生成・保持から追跡する。
- `0x0D140C`、`0x0D1768`等でE240/E282 base pointerを設定するcallerの上位経路とindex domainを確認する。
- `0x000C0C18` のslot選択条件、`0x001294E8` の計算入力、E240 store、E282 smoothing、E00C gateの対応をcaller単位で整理する。
- 実機またはemulatorからNote On／Note Off時系列RAM captureを取得し、0～63の実際の更新範囲を確定する。

## 7. 参照

- Round 97: [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md)
- Mapping table: [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)
- private-data listing README: `ram-dumps/chunks-0x4000-README.md`
- Fixed source commit: `4032712f56184d795e8d739036dd6b4915d524ab`
