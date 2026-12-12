# Round 70 継続再開監査 — 既存callback解析の重複確認

調査日: 2026-12-12
対象docs branch: `docs/ai-readable-meter-docs`
ソース解析基準コミット: `4032712f56184d795e8d739036dd6b4915d524ab`
対象private-data branch: `data/split-rom-dump-0x4000`

## 1. 今回の確認目的

Round 70の依頼内容を、既存資料と照合し、未完了項目を再実施せずに切り分ける。対象は次の4群。

- setter `0x0015251C`、trampoline `0x00153AEA`、store site `0x001540BA/0x001540BE`
- slot clear／reader／invoker `0x00152848`、`0x001540F0)、`0x00154108`
- 代替object callback `0x001486EC)、`0x00148724`
- C4B0 `0x0010C4B0` への実行経路

## 2. 既存記録の再照合結果

以下の資料を読み直した。

- `AI-START-HERE.md`
- `ACTIVE-TASK.md`
- `CURRENT-FINDINGS.md`
- `23-round69-10c4b0-caller-recheck.md`
- `24-round69-120000-127fff-indirect-callback-audit.md`
- `25-round70-callback-registration-and-object-path.md`
- `TECHNICAL-INDEX.md`

### 2.1 setter chain

既存記録の命令列は次のとおりで、今回の再照合でも変更すべき根拠は見つからなかった。

```
0x0015251C -> JMP @R3 -> 0x00153AEA
0x00153AEA -> JMP @R3 -> 0x001540BA
0x001540BA: R2 = 0x01079CF0
0x001540BE: MOV.L R4,@R2
```

従ってslotに保存される値はsetter entry時のR4そのもの。setter callerとentry R4の生成元・実値は未確定であり、C4B0が登録されるという結論は出せない。

既存Round 69/70資料にはROM listing全126 chunkを対象としたabsolute literal／隣接halfword pair／direct branch監査が記録されている。今回、同じ全域検索を重ねて実施したとは扱わない。未発見という結果は、computed target、register-indirect dispatch、RAM-resident code、external entryを否定しない。

### 2.2 slot lifecycle

既存記録で確認済みの順序要素:

- clear writer: `0x00152848` がzeroを `0x01079CF0` にstore
- register writer: `0x001540BE` がentry R4をstore
- reader/null check: `0x001540F0` 付近
- indirect callback call: `0x00154108`

clear pathの上位chain `0x0014F414 -> 0x001514B4 -> 0x001526D0 -> 0x00152836` は確認済み。ただしclearとsetterの実行順序、setterが呼ばれる条件、clear以外のde-registration writerは未確認。

既存RAM snapshotのcapture windowは `0x00420000–0x0045FFFF` で、slot `0x01079CF0` は含まれない。既存snapshotからslot実値を推定しない。

### 2.3 callback input byteと登録targetの分離

`0x0015405A` はcallbackへ渡すbyte bufferのappend/reset側であり、setter R4を作る処理ではない。既存資料ではappend候補byte 0–6、record table `0x010787FE`、46-byte stride、`word[record+0x2C] == 3` によるbyte選択が整理済み。

このinput-byte経路をcallback function pointerの登録値と混同しない。

### 2.4 代替object path

`0x001486EC` はR6をobject baseとして扱い、`0x00148724` はobject+0x0Cのpointerを間接call targetとして読む。R4はinput byte、R5はobject+4由来pointer。

+4/+8の局所writerは確認済みだが、+0x0C writerとR6 object creatorは未確認。既知の `0x0043E604` descriptor familyはlayout/type mismatchとして除外済みであり、再調査しない。

### 2.5 C4B0接続

C4B0のR4 byte処理、gate、`0x0043E1D0` Store、および `0x00113244` readerへの静的data dependencyは既存資料にある。一方、slotまたはobjectにC4B0が登録される証拠、同一実行pathでのcaller、E195 selectorとの実行順序はない。

VBR+0xFC経路についても、標準reset後のVBR=0、vector #63 target `0x00040B18`、wrapperがR0を `0xFFFFFEF1` に置換する点、table[14]から `0x000418A0` に進む点まで既存Round 70資料に記録済み。5つのR4=20 callsiteをC4B0 callerと扱わない。

## 3. 今回の再開監査で新たに確定したこと

**新しいfirmware caller、callback登録値、RAM slot値は今回の資料照合だけでは追加確定していない。**

今回の成果は、ユーザー指定の調査対象が既存Round 70資料に既に詳細記録されていること、また既存資料内で次の未解決事項が明確に残っていることを再確認した点である。

1. `0x0015251C` のcallerとsetter entry R4の生成元。
2. `0x01079CF0` の非zero runtime値、登録条件、clearとの実行順序。
3. `0x001486EC` に渡るR6 objectの生成元と、同layoutの+0x0C writer。
4. callback targetがC4B0と判明した場合のR4生成・gate・E1D0 Store・13244 reader・E195 selectorの同一path実証。

## 4. 次の調査手順（重複回避）

1. setter callerについては、既存の全ROM literal/direct-branch監査を再実行しない。次は `0x0015251C` が登録される可能性のあるRAM-resident code、external/API境界、またはcomputed dispatchを示す一次資料を探す。根拠がないAPI名は付けない。
2. runtime captureが可能な場合は `0x01079CF0` を含むmemory windowを取得し、clear後・setter後・invoker直前を比較する。現存snapshotは対象外。
3. 代替object pathは `0x001486EC` のR6 reaching definitionを優先し、object creatorが見つかった場合に限って+0x0C writerを追う。既知descriptor familyは対象外。
4. callback targetがC4B0と確定するまでは、C4B0側のgateやE195とのruntime orderingを新たな確定事項として記載しない。
5. 各negative resultには検索したaddress range、命令形式、未対象のtransfer形式を必ず併記する。

## 5. 変更範囲

- firmware source code: 変更なし
- feature branch: 変更なし
- PR／merge: 実施なし
- この記録はdocs branch内の調査継続メモとして追加する。
