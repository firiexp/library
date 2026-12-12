---
title: bitsetの共通シフト処理
documentation_of: //datastructure/bitset/internal/bitset_shift.cpp
---

## 説明
`StaticBitset` と `DynamicBitset` のシフト代入と、シフト結果を OR または XOR で反映する操作が使う内部処理。

## 実装上の補足
AVX2 対応 CPU では、シフト量が 64 bit の倍数以外で、更新範囲が 128 word 以上のときに 4 word ずつ処理する。左シフトは上位側から、右シフトは下位側から更新するため、シフト元のコピーがいらない。
