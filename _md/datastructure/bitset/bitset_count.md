---
title: bitsetの共通集計処理
documentation_of: //datastructure/bitset/bitset_count.cpp
---

## 説明
`DynamicBitset` と `StaticBitset` が共有する内部の集計処理。
利用側では各 bitset の `count()`、`count_and()`、`count_xor()`、`intersects()` を使う。

## 実装上の補足
1 ワードを $64$ bit とする。ワード数が $8$ 以上で POPCNT を使える場合、次の順で集計方法を選ぶ。

- AVX-512F と AVX-512 VPOPCNTDQ が使える場合は $8$ ワードずつ数える。
- AVX2 が使え、ワード数が $128$ 以上なら、各バイトの bit 数を表引きで求める。
- それ以外は POPCNT で数える。

SIMD で処理した後の端数も POPCNT で数える。短い配列や POPCNT が使えない環境では、各 bitset のスカラ処理を使う。
共通 bit の個数は読み込んだワードの AND、Hamming 距離は XOR の結果を数える。どちらも一時配列を作らない。
交差判定では $8$ ワード以上で AVX2 が使える場合に SIMD を使い、共通 bit を見つけた時点で返す。
ワード数を $W$ とすると、集計時間は $O(W)$、追加領域は $O(1)$。
