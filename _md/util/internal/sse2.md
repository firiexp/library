---
title: SSE2 の有効化判定
documentation_of: //util/internal/sse2.cpp
---

## 説明
区間集合と文字列処理で SSE2 を使えるかどうかをコンパイル時に判定する内部部品。

## 使い方
- `FIRIEXP_HAS_SSE2`
  x86-64 向けの GCC・Clang で `__SSE2__` が定義されていれば `1`、それ以外では `0` になる。
  このファイルを読み込む前に `FIRIEXP_DISABLE_SIMD` を定義すると、常に `0` になる。

`FIRIEXP_HAS_SSE2` が `1` の場合は `<immintrin.h>` を読み込む。実行時の CPU 判定は行わない。
