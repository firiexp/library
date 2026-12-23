---
title: SIMD 判定と無効化ガード
documentation_of: //util/internal/simd.cpp
---

## 説明
ライブラリ内の x86-64 SIMD 実装で共通に使う判定ガードと CPU 機能チェックマクロ。`FIRIEXP_DISABLE_SIMD` を定義すると、`<immintrin.h>` の読み込みと SIMD 経路をすべて無効化してスカラー実装のみをコンパイルする。

## 利用先
- bitset の集計とシフト、Wavelet Matrix の順位計算
- Floyd–Warshall 法、ビット列を使う LCS
- OR・AND 畳み込み、部分集合畳み込み、集合冪級数の指数と対数、XOR 畳み込み、NTT
- 倍数の総和変換と GCD 畳み込み
- 固定 mod の行列積と内積

## 実装上の補足
各判定マクロ（`FIRIEXP_SIMD_HAS_AVX2()` など）は初回の呼び出し結果をキャッシュして返す。`FIRIEXP_DISABLE_SIMD` 定義時および非 x86-64 環境では `FIRIEXP_HAS_X86_SIMD` が `0` になり、すべての判定マクロが `false` になる。
