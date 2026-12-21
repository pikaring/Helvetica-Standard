# Helvetica Standard

駅の時計のような、シンプルなアナログのウォッチフェイスです。2015年に Pebble Time 用に作ったものを、いまの SDK と新しい機種に合わせて作り直しました。

![Pebble Round 2 での表示](docs/preview-gabbro.png)

## 表示

- 白い文字盤に、時と分の目盛り、黒い時針と分針、先が矢印になった細い赤の秒針を描きます。時針は分針より太くし、分針には白い縁取りを付けて、重なっても見分けられるようにしています。
- 12時の下に、字間を広げた「HELVETICA」のロゴを置きます。その下に、赤い枠の日の丸と「Standard」を並べます。
- 3時の位置に、曜日と日付の窓（例：`MON | 21`）を表示します。
- 電池の残量が20%以下になると、6時の上に赤い電池のマークを表示します。
- スマホとの接続が切れると振動して、`NO BT` を赤で表示します。

## 対応機種

画面の大きさから位置や大きさを計算して描くので、すべての機種で動きます。

| 機種 | プラットフォーム | 文字の大きさ（ロゴ／Standard／曜日と日付） |
|---|---|---|
| Pebble Round 2 | gabbro | 15 / 11 / 13 px |
| Pebble Time 2 | emery | 13 / 10 / 12 px |
| Pebble Time Round | chalk | 13 / 10 / 12 px |
| Pebble / Pebble Time / Pebble 2 / Pebble 2 Duo | aplite, basalt, diorite, flint | 11 / 9 / 11 px |

白黒の機種では、赤の部分を黒で描きます。

## フォント

Helvetica は無料では使えないため、同じ形で作られた無料のフォント TeX Gyre Heros を使っています。ウォッチフェイスで使う文字だけを残して TrueType に変換し、ライセンス（GUST Font License）の求めに従って名前を「HS Heros」に変えました。詳しくは `resources/fonts/HSHeros-LICENSE.txt` にあります。

## 2015年版からの変更

- `appinfo.json` を `package.json` に、`src/watch.c` を `src/c/watch.c` に移し、いまの SDK でビルドできるようにしました。
- 文字盤、電池、Bluetooth の画像をやめて、すべてコードで描くようにしました。
- 日付のフォントを Arial から HS Heros に替えました。
- ロゴを「PEBBLE TIME」から「HELVETICA」と「Standard」に替えました。
- 日付を、文字盤の下の帯から3時の位置の窓に移しました。
- 電池と Bluetooth の表示は、電池が少ないときと接続が切れたときだけにしました。

## ビルド

```
pebble build
pebble install --emulator gabbro
```

SDK 4.44 で確認しました。
