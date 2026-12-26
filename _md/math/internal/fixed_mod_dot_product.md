---
title: mod を指定した内積
documentation_of: //math/internal/fixed_mod_dot_product.cpp
---

## 説明
`Matrix`、`SquareMatrix`、`SquareMatrixMint` が行列積に使う内部実装。指定した mod で左辺の行と右辺の列の内積を求める。

## できること
正の整数 $M$ を mod とし、`using Dot = FixedModDotProduct<M>;` とする。
右辺は $n$ 行 $m$ 列の行列で、各列を配列 `b` の `j * stride` 番目から順に $n$ 要素ずつ格納する。`j` は $0$ 始まりの列番号で、`stride` は $n$ 以上とする。

- `void Dot::transpose_raw(rows, b, n, m, stride)`
  行列 `rows` の各要素から `value()` で整数値を取り出し、列ごとに `b` に書き込む。$O(nm)$
- `void Dot::row(a, b, stride, n, m, out)`
  長さ $n$ の行ベクトル `a` と右辺の第 $j$ 列の内積を、各 `j` について `out[j].value()` に書き込む。$O(nm)$

## 使い方
`a` と `b` には $0$ 以上 $M$ 未満の `unsigned` 型の値を並べる。`out` には `modint<M>` などの長さ $m$ の配列を渡す。
通常は `Matrix<SemiRing<mint>>` などの行列型を使う。
固定 mod の `mint` で同じ右辺を繰り返し使うときは、`SquareMatrixMint` で右辺を準備しておける。

## 実装上の補足
mod に応じて積をまとめて足す項数を決め、符号なし 64 ビット整数で計算する。
AVX2 を使える x86-64 環境では、`row` で複数の積を並列に計算できる。
