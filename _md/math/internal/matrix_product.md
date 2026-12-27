---
title: 半環と mod 付き行列積
documentation_of: //math/internal/matrix_product.cpp
---

## 説明
`Matrix` と `SquareMatrix` は `SemiRing<T>` を指定すると係数型 `T` の加算と乗算を使う。
`T` が `modint` または `dynamic_modint` のときは、行列積で複数の積を足してから剰余を取る。

## できること
- `T SemiRing<T>::zero()`
  加法単位元 `T(0)` を返す。$O(1)$
- `T SemiRing<T>::one()`
  乗法単位元 `T(1)` を返す。$O(1)$
- `void SemiRing<T>::add(T& x, T y)`
  `x` に `y` を加える。`modint` と `dynamic_modint` でこの関数を直接呼ぶときは、mod を $2^{31}$ 以下とする。$O(1)$
- `T SemiRing<T>::mul(T x, T y)`
  `x * y` を返す。$O(1)$

## 使い方
`Matrix<SemiRing<mint>>` のように行列のテンプレート引数に指定する。
`dynamic_modint` では行列を作る前に `set_mod` で mod を設定し、計算中は変更しない。

## 実装上の補足
行列の大きさと mod に応じて、積をまとめて足す項数と一度に処理する行数・列数を決める。
AVX2 または AVX-512F を使える x86-64 環境では、mod が $2^{31}$ 以下なら複数の内積を並列に計算できる。
