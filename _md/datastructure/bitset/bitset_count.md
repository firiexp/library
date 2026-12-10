---
title: bitsetの共通集計処理
documentation_of: //datastructure/bitset/bitset_count.cpp
---

## 説明
`DynamicBitset` と `StaticBitset` が共有する内部の集計処理。
利用側では各 bitset の `count()`、`count_and()`、`count_xor()`、`intersects()` を使う。

## 実装上の補足
対応 CPU では 64 word 以上で AVX-512 VPOPCNTDQ、または 128 word 以上で AVX2 を使う。SIMD の条件を満たさない場合は 8 word 以上で POPCNT を使う。
共通 bit の個数は読み込んだ word の AND、Hamming 距離は XOR の結果を数える。どちらも一時配列を作らない。
交差判定は 8 word 以上で AVX2 を使い、共通 bit を見つけた時点で返る。
短い配列や非対応環境では各 bitset の scalar 経路を使う。
bitset の長さを $N$ とすると、集計時間は $O(\lceil N/64 \rceil)$、追加領域は $O(1)$。
