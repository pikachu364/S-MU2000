# mapping table 0x001F528C — 現行要約

## 位置づけ

64件part recordの並び替えに使われるmapping tableの実データとreaderを整理する。詳細なbytes、出典、命令列は [19-mapping-table-1f528c-data-and-readers-history.md](19-mapping-table-1f528c-data-and-readers-history.md)。

## 1. 確認済みのtable data

- table base: `0x001F528C`
- readerが使う先頭64 byte: `[0x001F528C, 0x001F52CC)`
- 64 byteは0x00～0x3Fのpermutationで、各値がちょうど1回ずつ現れる。
- 16-byteごとの並びは各bank内で `1,2,...,9,0,A,...,F`。
- この128-byte観測block `[0x001F528C, 0x001F530C)` の後半64 byteには `0x40`、`0x41`、`0x7F` の反復が含まれる。reader側の `<64` 判定で拒否されるが、各sentinel値の意味は未確定。

## 1.1 C++ `part_base(p)` とのrecord ordinal照合（Round 97）

固定source commit `4032712f56184d795e8d739036dd6b4915d524ab` の `src/xg/ram.h` にある `part_base(p)` と、上記ROM tableの先頭64 bytesを照合すると、同じrecord配置順になる。

- logical part `p` に対し `port=p/16`、`k=p%16`、`slot=(k==9 ? 0 : k<9 ? k+1 : k)`。
- physical record ordinalは `port*16+slot`。
- mapping tableの16-byte bankごとの値も `01,02,...,09,00,0A,...,0F` で、このordinal計算と一致する。
- 例: logical part 0→record ordinal 1、logical part 9→ordinal 0、logical part 16→ordinal 17、logical part 25→ordinal 16。

**判定:** この64-entry mapping tableは、少なくとも `0x00428D64` record arrayを読む経路において、logical part indexをRAM上のphysical record ordinalへ変換するものとしてC++側の配置式と一致する。GUI表示ラベルや別record familyへの一般化は別途根拠が必要。

根拠: private-data ROM chunk `ram-dumps/chunks-0x4000-0x00180000-0x00200000/0x1F4000-0x1F5FFF.txt`（blob SHA-1 `88800c884aeded6da1f009313fcc4911a667ab8e`）、`src/xg/ram.h`、[Round 97](44-round97-64part-meter-runtime-capture-plan.md)。

## 2. Reader

- `0x001291BE` は64 entryを走査し、mapping byteをrecord indexとして `0x00428D64 + index*0x134` のrecord `+0x131` を読み、並べ替えた64-entry bufferへ展開する。
- `0x00122900` familyの複数routineも同じtableを参照し、record `+0xDB` をlookup keyとして使う。mapped valueが64以上なら無効として扱う。
- 16-mode consumerは `0x0042158F` からbank offset 0／16／32／48を選び、別段階のLCD lookupへ渡す。


## 2.1 `0x001F528C` readerの入力・処理・出力

```mermaid
flowchart LR
  REC["64件 record array<br/>0x00428D64 + index × 0x134"] --> MAPREAD["0x001291BE<br/>record indexを読む"]
  TABLE["mapping table<br/>0x001F528C: 64-byte permutation"] --> MAPREAD
  MAPREAD --> FIELD["各record + 0x131 byte"]
  FIELD --> BUFFER["64-entry logical-order<br/>local buffer"]
  SEL["selector 0x0042158F"] --> BANK["16-entry bank offset<br/>0 / 16 / 32 / 48"]
  BUFFER --> BANK
  BANK --> CONSUMER["16-mode consumer<br/>0x000D136A"]
```

| 入力 | 処理 | 出力 |
|---|---|---|
| 64件recordとtable `0x001F528C` | `0x001291BE`がmapping byteをrecord indexとして使い、各recordの`+0x131`を読む | logical orderの64-entry local buffer |
| local bufferとselector `0x0042158F` | 16-mode側でbank offset 0／16／32／48を選択 | 16件分を`0x000D136A`へ渡す |

この図はmapping tableの静的reader／consumer関係を示す。bankとGUIのA/B/C/D名称との対応は未確定。

## 3. 他のlookup層との区別

`0x001F528C` は64件recordのindex mapping。LCD lookup tables `0x001D2860`／`0x001D2981` はselector／slotから上段・下段LCD buffer byteを選ぶ別の層である。両者を同一のA/B/C/D表示mappingとみなさない。

## 4. 現在の未解決事項

- 16値bankの製品UI上の表示名、MIDI channel／panel part番号との対応。
- 4つのbankとGUI A/B/C/Dラベルの全modeでの対応。
- `+0x131` の製品上の意味・単位。
- `+0xDB` の元値が127を超える場合の意図された扱い。
- `0x40`、`0x41`、`0x7F` sentinel値の区別。

## 5. 詳細履歴

raw bytes、dump branch／manifest、reader命令列、関連writerの追跡は [19-mapping-table-1f528c-data-and-readers-history.md](19-mapping-table-1f528c-data-and-readers-history.md) を参照。
