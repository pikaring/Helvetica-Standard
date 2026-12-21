# Helvetica Standard

駅の時計のような、シンプルなアナログのウォッチフェイスです。2015年に Pebble Time 用に作ったものを、いまの SDK と新しい機種に合わせて作り直しました。

![Pebble Round 2 での表示](docs/preview-gabbro.png) ![Pebble Time 2 での表示](docs/preview-emery.png)

## 表示

- 白い文字盤に、時と分の目盛り、黒い時針と分針、赤い秒針を描きます。
- 文字盤の上に「Helvetica」のロゴと、赤い帯の「STANDARD」を表示します。
- 文字盤の下に日付（例：`MON 21 DEC`）と電池の残量を表示します。残量が20%以下になると、電池のマークが赤くなります。
- スマホとの接続が切れると振動して、`NO BT` を赤で表示します。

## 対応機種

画面の大きさから位置や大きさを計算して描くので、すべての機種で動きます。

| 機種 | プラットフォーム | 文字の大きさ（ロゴ／帯／日付） |
|---|---|---|
| Pebble Round 2 | gabbro | 28 / 13 / 18 px |
| Pebble Time 2 | emery | 22 / 11 / 16 px |
| Pebble Time Round | chalk | 22 / 11 / 16 px |
| Pebble / Pebble Time / Pebble 2 / Pebble 2 Duo | aplite, basalt, diorite, flint | 18 / 10 / 14 px |

白黒の機種では、赤の部分を黒で描きます。

## フォント

Helvetica は無料では使えないため、同じ形で作られた無料のフォント TeX Gyre Heros を使っています。ウォッチフェイスで使う文字だけを残して TrueType に変換し、ライセンス（GUST Font License）の求めに従って名前を「HS Heros」に変えました。詳しくは `resources/fonts/HSHeros-LICENSE.txt` にあります。

## 2015年版からの変更

- `appinfo.json` を `package.json` に、`src/watch.c` を `src/c/watch.c` に移し、いまの SDK でビルドできるようにしました。
- 文字盤、電池、Bluetooth の画像をやめて、すべてコードで描くようにしました。
- 日付のフォントを Arial から HS Heros に替えました。
- ロゴを「PEBBLE TIME」から「Helvetica」に替えました。

## ビルド

```
pebble build
pebble install --emulator gabbro
```

SDK 4.44 で確認しました。
