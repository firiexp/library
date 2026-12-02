---
title: 固定 mod の行列積に使う内積
documentation_of: //math/internal/fixed_mod_dot_product.cpp
---

## 説明
`matrix<SemiRing<modint<M>>>` と `SquareMatrixMint` が行列積に使う内部実装。左辺の行と転置した右辺の行から内積を求める。
利用側では通常 `matrix` または `SquareMatrixMint` を使う。

## 実装上の補足
積をまとめて符号なし64ビット整数に加算し、$M$ で割った余りを次の区間に引き継ぐ。あふれない範囲でまとめて加算する項数（最大64）を決める。AVX2 を使える x86-64 環境では、8項以上をまとめられる場合に積を並列に計算する。
