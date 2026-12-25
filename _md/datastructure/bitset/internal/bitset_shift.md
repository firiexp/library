---
title: bitsetの共通シフト処理
documentation_of: //datastructure/bitset/internal/bitset_shift.cpp
---

## 説明
`StaticBitset` と `DynamicBitset` のシフト代入と、シフト結果を OR または XOR で反映する操作が使う内部処理。

## 実装上の補足
AVX2 対応 CPU では、シフト量が 64 bit の倍数でないとき、更新範囲の長さに応じて SIMD を使う。
シフト代入では 128 ワード以上、シフト結果を OR または XOR で反映する操作では 16 ワード以上が対象となる。
AVX2 で一度に 4 ワード、AVX-512F も使える場合は 8 ワードを処理する。
左シフトは上位側から、右シフトは下位側から更新し、シフト元のコピーを省く。
