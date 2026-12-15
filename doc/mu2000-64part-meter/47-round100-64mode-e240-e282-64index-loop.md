# Round 100 — 64-mode E240/E282 64-index loop

調査日: 2026-12-15  
対象: private-data ROM disassembly listing `data/split-rom-dump-0x4000`  
対象chunk: `0x0D0000–0x0D3FFF`  
固定source commit: `4032712f56184d795e8d739036dd6b4915d524ab`  
製品ソース／ROM／RAM snapshotの変更: **なし**

## 1. 目的

Round 99で確認したE240 writer loopのcaller依存boundに続き、64-mode entry `0x0D1F04` がE240/E282を何index処理するかをloop終端まで追跡する。

## 2. 64-mode dispatch

`0x0D10B6`はRAM `0x0042158D` のmode byteを読み分岐する。mode value 2のbranchは`0x0D10E8`のBSR `0x0D1F04`へ進む。別経路として`0x0D12CC`からも`0x0D1F04`がcallされる。

したがって、`0x0D1F04`は既存解析の64-mode表示経路に対応するentryであり、以下のE240/E282処理はこの64-mode path内で確認したもの。

## 3. E240/E282 baseとindex初期化

`0x0D1F84–0x0D1F90`で次を設定する。

- `0x0D1F86`: R13 = 16（bank／slot rangeの比較値として使用）。
- `0x0D1F88`: R14 = `0x0043E240`（E240 base）。
- `0x0D1F8A`: R12 = 0（part index）。
- `0x0D1F90`: R9 = `0x0043E282`（E282 base）。
- `0x0D1F94`以降のloopでR12をindexとして使う。

## 4. 1 indexごとの処理

### 4.1 PartAssign／meter source

`0x0D1F96`は`0x000C0BDA`をcallし、delay slotでR4へR12（current index）を渡す。return valueとrecord／local-buffer conditionに応じて分岐する。

- `0x0D1FF2`／`0x0D2006`は`0x000C0C18`をcallし、戻り値R0をE240 base R14 + current index R12へbyte storeする（`0x0D1FFA`／`0x0D200E`）。
- 別branchではlocal work bufferのbyteをE240[index]へcopyする（`0x0D201E`／`0x0D202E`）。
- `0x0D2030–0x0D206C`は`0x0043E00C[index]` gateを確認し、条件成立時E240[index]へ16を加算、127を上限としてclampする。
- `0x0D2076–0x0D2088`はE240[index]とE282[index]をbyte readし、加算後に1 bit arithmetic shiftし、その平均値をE282[index]へstoreする。

### 4.2 index incrementとloop終端

制御分岐に応じて、次の複数tailがR12をincrementする。

- `0x0D239A`
- `0x0D258E`
- `0x0D2766`

各pathは`0x0D2768–0x0D2770`へ合流する。そこでR12をunsigned byteとしてR3へ取り出し、`0x0D276A`のimmediate 64と比較する。

- R12 >= 64なら`0x0D2774`へ進みroutineを終了。
- R12 < 64なら`0x0D2770`から`0x0D1F94`へ戻り、次indexを処理する。

したがって、64-mode routineはindex 0から63までをloop domainとして持つ。E240/E282の両方について、同じcurrent indexを用いた64-entry processing pathを静的に確認できた。

## 5. Round 99のcaller-boundとの区別

`0x0D136A`は別routineであり、caller R4下位byteをboundとして16または32の呼出例が確認された。64-mode entryは`0x0D1F04`で、R12のloop終端を明示的に64と比較する。両routineを混同しない。

## 6. 66-byte clearとの関係

`0x0D1348`のE282 clear helperは66 bytesをzero clearするが、今回の64-mode loopはindex 0～63を処理する。clear範囲の66 bytesと64-mode part countは別の数値であり、helperのextra 2 bytesを2 MIDI partsと解釈しない。extra positionsの用途は未確定。

## 7. 現時点の結論

- 64-mode dispatchから`0x0D1F04`へのentryを確認。
- `0x0D1F04`はE240 base／E282 baseを設定し、R12=0から始まるloopを64で終了する。
- loop内にE240への計算値store、local buffer copy、E00C gateに応じたstep update（+16、max 127）、E240/E282平均値のE282 storeが存在する。
- これにより64-modeでE240/E282を64 index処理する静的経路は確認済み。
- 各indexの実行時branch、E00C gateの製品上の意味、meter値の単位、波形peakとの関係、`0x00402DD8`との接続は未確定。static loopの存在は全indexが毎回nonzeroになることを意味しない。

## 8. 次の作業

1. `0x0D1F04`内の全分岐について、indexごとにE240へstoreされるsource（0C0C18 result／local buffer／step update）と条件を整理する。
2. `0x0043E00C`の64-byte gate生成元・更新元を追う。
3. `0x0D1348` clear callerの条件と、E282 clearと64-mode updateの呼出順を確認する。
4. `0x00402DD8`へのbase+offset／indirect accessをROM全体で追跡する。
5. 実機またはemulatorのNote On/Off RAM captureで、E240/E282の64 indexが動的に変化するか確認する。

## 9. 参照

- [Round 98 — full-ROM literal xref audit](45-round98-00402dd8-full-rom-literal-xref-audit.md)
- [Round 99 — E240 index bound and E282 clear](46-round99-e240-index-bound-and-e282-clear.md)
- [Current findings](CURRENT-FINDINGS.md)
- [Technical index](TECHNICAL-INDEX.md)
