# 18-mapping-table-1f528c-archive-audit.md — 詳細調査履歴

> このファイルは旧文書の本文・根拠・調査経緯を保存する履歴資料です。本文中の「現時点の結論」「未解決事項」「次の調査」は記録当時の状態であり、現在の結論を示すものではありません。現行のテーマ別整理は [18-mapping-table-1f528c-archive-audit.md](./18-mapping-table-1f528c-archive-audit.md)、調査全体の現行結論は [CURRENT-FINDINGS.md](./CURRENT-FINDINGS.md)、現在の作業は [ACTIVE-TASK.md](./ACTIVE-TASK.md) を参照してください。

---

## 0. Round 57 update — archive extension and mapping data recovered (2026-12-10)

**This audit's original conclusion is superseded.** The private-data branch was extended after Round 56. The new source interval is `[0x160000, 0x1F6000)`, and the new chunk `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1F4000-0x1F5FFF.txt` includes `0x001F528C`. See [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) for the recovered bytes and reader analysis.

The first 64 bytes at `0x001F528C` are a permutation of values `0x00–0x3F`, each exactly once. `0x001291BE` iterates these 64 entries and reads record `+0x131` through the mapped record index. Additional `0x00122900`-family routines use the same table with record `+0xDB` as lookup index and reject mapped values `>=64`.

The old archive inventory below records the state before the range extension; retain it as historical audit context, not as the current archive state. Product source remains unchanged.

# mapping table 0x001F528C — GitHub archive audit

調査日: 2026-12-10  
対象: Firmware 16-mode meter pathが参照する64-entry mapping table  
製品ソース変更: **なし**。固定ソース基準は `4032712f56184d795e8d739036dd6b4915d524ab`。

## 結論

**今回確認できたGitHub上の資料には、`0x001F528C`の64-entry raw dataは含まれていない。**  
不在を確認できた範囲と、まだ検証できていない範囲を分ける。

- private-dataのROM disassembly chunk群は、元ファイル `ram-dumps/0x00000000-0x160000.txt` のアドレス範囲 `[0x000000, 0x160000)` のみを分割したもの。対象 `0x001F528C` はこの範囲外。
- private-dataに存在する `0x001Fxxxx` の個別listingは、`0x001F4100`、`0x001F41A0`、`0x001F41C0`、`0x001F4728`、`0x001F4B00`、`0x001F4BB8` 周辺まで。確認できた最も後ろのlisting `0x001F4BB8-0x001F4FB7` は、対象アドレス `0x001F528C` に届かない。
- private-dataの全6 branch tree（main、analysis/recomposer95-disasm、data/split-rom-dump-0x4000、docs/ram-dump-index、pikachu364-patch-1、safety-check-workaround）で、対象アドレスを含む追加listingや4MB firmware imageは確認できなかった。
- source repositoryのdefault branch code search、private-data repositoryのcode search、および両repositoryのcommit searchで `1F528C` はヒットしなかった。GitHub code searchはdefault branch対象のため、これだけで全52 source branchesの全履歴・全blobを検索済みとは扱わない。
- source側の `tools/dump/build_firmware.py` はローカル入力 `roms/mu2000_flash.bin`（4MB）を前提にするが、その純正firmware image自体は今回確認したrepository treeに存在しない。生成用scriptはraw firmware dataの代わりにはならない。

したがって、現時点で確定できるのは「今回のGitHub archiveで確認できるlisting範囲には実データがない」こと。64値、各値のpart対応、A/B/C/D分類、16-part表示用の並べ替えは未確定のまま。

## 1. 既知の参照側

既存解析では `0x001291BE` が `0x001F528C` をmapping tableとして参照し、64件を走査してrecord配列 `0x00428D64 + map*0x134` の `+0x131` byteをlocal bufferへ展開する経路を確認している。

- 64件record base: `0x00428D64`
- record stride: `0x0134`
- source byte offset: `+0x131`
- table address: `0x001F528C`
- table entry数: 呼び出し側の64回走査から64件と判断。entry幅・値の符号・index基準はraw dataと命令列の再照合が必要。

これは参照側の処理構造であり、tableの実値やentryの製品上の意味を示すものではない。

## 2. archiveの範囲監査

### 2.1 split-ROM listing

private-data branch `data/split-rom-dump-0x4000` の `ram-dumps/chunks-0x4000/README.md` と `manifest.json` を確認。

- source: `ram-dumps/0x00000000-0x160000.txt`
- address interval: `[0x000000, 0x160000)`
- chunk size: `0x4000`
- input lines: 720,896
- classified: 720,896
- unclassified: 0
- out-of-range: 0

splitter `tools/split_disasm_chunks.py` のdefault endも `0x160000`。したがって、chunk分割の欠落ではなく、元listingの収録終端自体が対象アドレスより手前にある。

### 2.2 1Fxxxx個別listing

確認できたファイルは以下。

| file | 収録範囲（ファイル名の表記） |
|---|---|
| `0x001F4100-0x200.txt` | 0x001F4100付近 |
| `0x001F41A0-0x20.txt` | 0x001F41A0付近 |
| `0x001F41C0-0xA00.txt` | 0x001F41C0～0x001F4BBF |
| `0x001F4728-0x20.txt` | 0x001F4728付近 |
| `0x001F4B00-0x200.txt` | 0x001F4B00付近 |
| `0x001F4BB8-0x400.txt` | 0x001F4BB8～0x001F4FB7 |

最後のlistingの終端から `0x001F528C` までは未収録。周辺listingを延長したとみなせる根拠はない。

### 2.3 firmware imageと生成script

`tools/dump/build_firmware.py` は `roms/mu2000_flash.bin` をdefault base imageとして読み込み、長さ4MBを期待する。今回確認したsource repository treeにはこのファイルが見当たらず、private-dataのbranch treeにも4MBの純正firmware imageは確認できなかった。

private-dataには256KiBのRAM snapshot系binaryが複数あるが、ファイル名・サイズだけでは `0x001F528C` に対応するaddress mappingを確定できない。これらをtable本体とみなしていない。

## 3. 今回の未確定事項

- `0x001F528C` のraw bytesとentry幅
- 64 entryそれぞれの値
- table値からrecord indexへの変換規則（identity、offset、permutation等）
- entry 0～63とFirmware内部part 0～63の対応
- GUIのA/B/C/Dパート範囲との対応
- 16-part表示時のselector／slot順序およびlookup tableとの関係

## 4. 次に必要な資料と調査

1. `0x001F528C` を含むaddress rangeの純正Firmware listingまたはraw image。最低でもtable全体と前後の参照元コードが読める範囲。
2. raw imageが得られた場合、`0x001F528C` のentry幅を参照命令（byte/word/long load）と照合し、64 entryを抽出する。
3. `0x001291BE` のindex計算・record pointer計算を再確認し、各entryをrecord indexへ対応付ける。
4. 16-modeの `0x000D136A` および関連lookup tableのselector／slot変換と、64件mappingを別々に復元してから接続する。
5. 実行時RAMでmapping先recordの `+0x131` とpart indexを同時観測できる場合、静的table値との対応を照合する。

現段階ではtableを推測で再構成しない。必要資料が得られるまでは、A/B/C/D分類や16-part表示順を確定扱いにしない。

## 5. 参照先

- [CURRENT-FINDINGS.md](CURRENT-FINDINGS.md) §1.5.9
- [TECHNICAL-INDEX.md](TECHNICAL-INDEX.md) §6
- private-data: `ram-dumps/chunks-0x4000/README.md`、`ram-dumps/chunks-0x4000/manifest.json`
- private-data: `ram-dumps/0x001F41C0-0xA00.txt`、`ram-dumps/0x001F4BB8-0x400.txt`
- source: `tools/dump/build_firmware.py`、`tools/dump/split_disasm_chunks.py`
