# Round 98 — 0x00402DD8 full-ROM literal xref audit

調査日: 2026-12-15  
対象: private-data ROM disassembly listing branch `data/split-rom-dump-0x4000`  
対象RAM address: `0x00402DD8`（source code上のoffset `0x2DD8`）  
関連候補: `0x0043E240`、`0x0043E282`  
製品ソース／ROM／RAM dumpの変更: **なし**

## 1. 目的

Round 97で残っていた `0x00402DD8` のROM reader／writer／clear xrefについて、従来の `[0x0C0000, 0x100000)` 限定走査を、private-data branchに存在するdisassembly listing全体へ拡張する。ここではlistingの文字列として現れる直接アドレス参照を調べる。命令列の全意味解析やcomputed/indirect accessの不存在を証明する監査ではない。

## 2. 対象listingと範囲

private-data branch `pikachu364/S-MU2000-private-data:data/split-rom-dump-0x4000` の `ram-dumps/chunks-0x4000-*` を使用した。chunk README／manifestのaddress conventionに従い、chunkは0x4000-byte単位のaddress windowで、disassembly source linesを保持する。

今回追加で取得・検索した範囲:
- `0x000000–0x07FFFF`: 32 chunks
- `0x080000–0x0BFFFF`: 16 chunks
- `0x100000–0x1F5FFF`: 62 chunks（`0x100000–0x17FFFF` 32 chunksと、`0x180000–0x1F5FFF` 30 chunks）

Round 97で先に検索した範囲:
- `0x0C0000–0x0FFFFF`: 16 chunks

したがって、listingが提供されている全体区間 `[0x000000, 0x1F6000)` の126 chunksを検索対象に含めた。

## 3. 検索語と結果

各chunkのdisassembly textを取得し、少なくとも次の直接literal表記を検索した。

- `00402DD8`
- `00002DD8`
- `0043E240`
- `0003E240`
- `0043E282`
- `0003E282`

今回追加走査した範囲では、上記表記の一致行は得られなかった。Round 97の `0x0C0000–0x0FFFFF` 走査でも `00402DD8`／`00002DD8` は未検出だった。よって、現時点で確認できる全ROM listing区間において、これらの完全な直接literal表記を持つreader／writer／clear xrefは検出されていない。

参考として `0x100000–0x103FFF` の先頭には、SH系disassemblyでPC-relative literal poolを介して `0x0042158F`、`0x00421F08`、`0x0043E0DC` をロードするコードがある。これはlistingがliteral poolの実効値をコメント表示できることの確認であり、`0x00402DD8` の参照を示すものではない。

## 4. この結果から言えること

- 既存ROM listingの全提供範囲で、検索した完全な直接literal表記による `0x00402DD8`／E240／E282参照は検出されなかった。
- Round 97で確認した `src/xg/ram.h` の `METER_SRC=0x2DD8` とsource commentはC++側の定義・説明として残るが、今回のROM listing監査では、そのRAM領域をFirmwareが直接読む／書く命令列を結び付けられていない。
- したがって、C++ source commentにある「Firmwareが25msごとにE240へコピーし、E282へ平滑化」という説明を、今回のROM listingから独立に実証したとは言えない。

## 5. 未監査・未確定事項

今回の検索はlisting textに対する完全literal表記の検索であり、次を網羅しない。

1. RAM base pointerをregisterに保持し、`0x2DD8` 等のoffsetを加算するbase+offset access。
2. 上位／下位wordやbyteに分割されたaddress生成、複数命令によるimmediate合成。
3. register-indirect、table dispatch、callback、runtime patch、RAM-resident code。
4. alias address、DMA／hardware-side transfer、Firmware外部の更新経路。
5. listingの未分類領域、ROM外のcode、実行時に展開されるcode。

また、今回の検索語はfull addressおよび特定のword表記に限定される。offset `0x2DD8` 単独や一般的なRAM base生成パターンを、全126 chunksについて命令意味に基づいて分類したものではない。

## 6. 現時点の結論

**直接literal xrefは全listing範囲で未検出。Firmware reader／writerの不存在は未証明。**  
次は、ROM listingのSH系命令列でRAM base pointerの生成・保持を調べ、base+offset形式のアクセス候補を探す。特に、既知のRAM base／global pointer候補が確定しているroutineから追跡し、`0x2DD8`、E240、E282へのoffset accessを検証する。実行時RAM captureがない状態でmeter値の動的挙動を確定しない。

## 7. 参照

- Round 97: [44-round97-64part-meter-runtime-capture-plan.md](44-round97-64part-meter-runtime-capture-plan.md)
- C++ mapping/source: [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md)
- private-data listing README: `ram-dumps/chunks-0x4000-README.md`
- Fixed source commit: `4032712f56184d795e8d739036dd6b4915d524ab`
