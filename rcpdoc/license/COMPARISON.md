# RCP実装の比較記録

最終確認日: 2026-12-19

## 比較対象

- S-MU2000: `src/rcp.cpp`, `src/rcp.h`, `src/rcp3.cpp`, `src/rcp3.h`
- ValleyBell: `rcp2mid.c`, `RCPFormat.txt`
- rcm2smf: `rcm_converter.js`

## 現時点で確認できた明示的な参照コメント

S-MU2000 `src/rcp.cpp`（blob SHA `eefbb927f86cbfecabaeb4edd7e6aa30fae90dce`）:

| 行 | コメント・処理 | 初期評価 |
|---:|---|---|
| 17 | RCP2レイアウトはValleyBellの`RCPFormat.txt`を参考 | 仕様資料への参照を明示 |
| 80 | Header v2のオフセット表に基づく | 仕様資料への参照を明示 |
| 97 | F7 paddingの扱い | 仕様資料に記載された形式規則への参照 |
| 237–248 | F5 key signature mapping、p0をkey dataとして扱う | 参照コンバーターの処理・解釈を明示的に参照 |
| 348–357 | `Tempo2Mid`と同じ整数式 | 具体的な計算式・結果を一致させる意図を明示 |
| 512 | Note Off相当をNote On velocity 0で出力 | 参照コンバーターとの出力動作一致を明示 |
| 619以降 | FC参照範囲内のFDをreturn pointとして扱う | 参照コンバーターの制御動作を参照 |
| 827 | GS parameter bytesの初期値 | `rcp2mid.c`の初期化動作を参照 |
| 850以降 | 所有コマンドのないF7 continuationをskip | 参照コンバーターの例外処理を参照 |
| 855以降 | GS parameter state commands | 参照コンバーターとの動作一致を明示 |
| 918以降 | F7継続レコードをコマンドテキストとして収集 | 参照コンバーターの処理を参照 |
| 1062以降 | E5 Key Scanの扱い | 参照コンバーターの処理を参照 |
| 1075 | E1/E2 instrument mapping | `rcp2mid.c`を明示的に参照 |
| 1578以降 | dummy channelの扱い | 参照コンバーターの動作を参照 |

S-MU2000 `src/rcp.h`にも、F6 comment-data collector、末尾空白trim、F5 decoder、E7 decoder、tempo式、track/document transposition、dummy/unrouted trackについて、ValleyBellまたは参照コンバーターに基づく旨のコメントがある。

## 対応するValleyBell側の確認箇所

- `rcp2mid.c` 1198–1202行: F5 key signatureを出力し、`cmdP0Delay = 0`としてp0をdelayから除外。
- `rcp2mid.c` 1203行以降: F6 commentの複数レコード収集とtrim。
- `rcp2mid.c` 1781行付近: `60000000U * 64U / div` の整数式。
- `RCPFormat.txt` 189行以降: F5/F6/F7、FC/FD等のRCPコマンド定義。

この時点で、S-MU2000のコメントが示す参照意図とValleyBell側の対応処理が存在することは確認できた。これはコードの逐語コピーや著作権法上の派生物該当性を確定するものではない。

## rcm2smf側の初期確認

`rcm_converter.js` 410–555行では、RCP2ヘッダー、時間分解能、テンポ、拍子、キー、User SysEx、トラックヘッダー、4-byteイベントを解析している。

S-MU2000とrcm2smfには、RCP仕様上共通となる固定オフセット・レコード長・フィールドがある。これらは仕様に従えば一致し得るため、値やオフセットの一致だけでコード流用とは判断しない。

この範囲ではValleyBellへの明示的な出典コメントを確認していない。ただし、それだけでrcm2smfが独立実装であるとは結論しない。今後、イベント意味論、ループ展開、SysEx、テンポ、Note Off、例外処理を比較する。

## 次に比較する優先項目

1. F5/F6/F7のイベント解釈と継続レコード処理
2. E7テンポ式とテンポ補間
3. FC/FDの小節リピート展開と戻り位置
4. F8/F9のループ入れ子・回数処理
5. Note On/Off、duration、running noteの扱い
6. SysExテンプレート、GS/XG/Roland/Yamahaコマンド
7. チャンネル・ポート・mute/dummy trackの処理
8. 不正データ・未知コマンド・overflow時の処理

## 判定上の注意

- 仕様上必然の一致、一般的なアルゴリズム、具体的なコード表現の一致を分ける。
- 構造・処理順・例外処理が似ている場合は、仕様上の必要性や独自の設計判断も併せて確認する。
- コードの行数や文字列類似度だけで法的結論を出さない。
