# 64件part recordの+0x131 writerとsnapshot — 現行要約

## 位置づけ

64件recordのmeter source `+0x131` のwriter／clearとRAM snapshot照合を整理する。詳細根拠は [11-record-meter-writer-and-snapshot-history.md](11-record-meter-writer-and-snapshot-history.md)。

## 1. 確認済みの処理

- part record配列は `0x00428D64` 基点、64件、stride `0x0134`。
- `0x001291BE` はmapping table `0x001F528C` を介して64件のrecord `+0x131` を読む。
- `0x0012924A` はrecord `+0xD7` をgateとして読む。D7がzeroなら `+0x131` をzero化し、nonzeroなら複数のfield／pointer先を使って値を再計算する。
- `0x001292D4` は64件recordを走査し、全recordの `+0x131` をclearする。
- 6件のPART+ snapshotでは、保存時点の全64 recordで `+0xD7` と `+0x131` がzero。これは静止snapshotの観測であり、演奏中も常にzeroとはいえない。

## 2. 後続調査による更新

当初の文書ではmapping tableのraw bytesを未取得としていたが、後続のarchive拡張で取得済み。64-byte permutationの実値とreaderは [19-mapping-table-1f528c-data-and-readers.md](19-mapping-table-1f528c-data-and-readers.md) を参照する。旧「未取得」記述は履歴として保持し、現行状態には適用しない。

## 3. 現在の未解決事項

1. record `+0x131` の製品上の意味・単位と、音声波形ピークとの関係。
2. `0x0012924A`／`0x001292D4` の全caller・実行条件。
3. `+0xD7` writer／reader全体と、発音・イベント中の時系列。
4. record `+0xF0` pointerの設定元とwriter計算への寄与。

## 4. 詳細履歴

元のmapping table未取得時点の記録、snapshot表、命令列、次の調査案は [11-record-meter-writer-and-snapshot-history.md](11-record-meter-writer-and-snapshot-history.md) を参照。
