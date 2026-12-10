# record counter resetとfirst-registration helper — 現行要約

## 位置づけ

D6／D7、global counter、first-registration helper、initializerの関係を整理する。詳細は [14-counter-reset-and-first-registration-history.md](14-counter-reset-and-first-registration-history.md)。

## 1. 確認済みの処理

- `0x0012F634` はregistration時にglobal word `0x0042DBC4`、record `+0xD6)、record `+0xD7` をincrementする。
- `0x0012F5FC` はnode `+0x07` がsetされている場合にglobal wordとrecord `+0xD6` をdecrementする。
- この対から `0x0042DBC4` はrecord `+0xD6` の全part合計と整合するglobal countと判断できる。ただし実行時traceでの一致は未検証。
- `0x0012F634` はrecord `+0xD6` がzeroの場合に限り `0x000539E4` を呼ぶ。これはper-record D6のzero→nonzero transition時の処理である。
- `0x000539E4` は `0x00048974` を呼び、`0x00048094` へ続くhelper chainを持つ。副作用の製品上の意味は未確定。
- `0x00132950` は64件recordと128 slot node poolを初期化し、global wordをzeroにする。

## 2. snapshotの観測

6件のPART+ snapshotではglobal word、64件recordのD6／D7、128 slot nodeのflagsがすべてzero。これは保存時点の状態であり、実演奏中の一時的な値を否定しない。

## 3. 現在の未解決事項

1. `0x000539E4` helper chainの副作用とfirst-registrationの製品上の意味。
2. D6／D7の全writer／readerとglobal countの実行時整合性。
3. initializer `0x001319EC` 系と間接helperによるrecord counter初期化の有無。
4. 実演奏中のglobal count、D6／D7、node flagsの同時観測。

## 4. 詳細履歴

helper chain、initializer、snapshot表、当時の調査案は [14-counter-reset-and-first-registration-history.md](14-counter-reset-and-first-registration-history.md) を参照。
