# record +0xD7/+0xD6 counter registration caller — 現行要約

## 位置づけ

共通registration routine `0x0012F634` と確認済みcallerを整理する。詳細なcallsite命令列とxref範囲は [13-record-counter-registration-callers-history.md](13-record-counter-registration-callers-history.md)。

## 1. 確認済みのcaller

ROM listing上で次の3つの直接callsiteを確認している。

- `0x00132584`
- `0x00132E0C`
- `0x00133BA8`

いずれもnode fieldを設定した後、node pointerをR4で渡して `0x0012F634` へtail-jumpする。

## 2. counter更新との関係

`0x0012F634` はnode `+0x20` からpart record pointerを取得し、record `+0xD6/+0xD7` とnode `+0x07/+0x06` を対応して更新する。登録時にD6とD7が同時に増加することは確認済み。一方、両counterはcleanup pathで異なる時点に減少するため、同じ意味の重複値とは扱わない。

## 3. xref範囲の限界

確認した直接callerが3箇所であることは、ROM全域のcallerが3箇所だけという証明ではない。未走査範囲、indirect call、function pointer table経由の参照が残る可能性がある。

## 4. 現在の未解決事項

- 3 callerの上位callerとnode種別の製品上の意味。
- D6／D7の役割差と `0x000539E4` helperの副作用。
- 間接call／callbackを含むROM全域のcaller網羅性。
- 実演奏中のregistration／de-registrationとcounter値の対応。

## 5. 詳細履歴

callsiteごとの命令列、検索範囲、snapshot・lifecycleとの照合は [13-record-counter-registration-callers-history.md](13-record-counter-registration-callers-history.md) を参照。
