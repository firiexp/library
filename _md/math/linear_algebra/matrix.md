---
title: 動的サイズの行列(Matrix)
documentation_of: //math/linear_algebra/matrix.cpp
---

## 説明
半環を指定して、行数と列数が実行時に決まる行列の和、積、累乗を求める。

## できること
- `Matrix<H> A(n, m)`
  `n × m` 行列を加法単位元で初期化する。$O(nm)$
- `Matrix<H> A(n)`
  `n × n` 行列を加法単位元で初期化する。$O(n^2)$
- `A.height()` / `A.width()`
  行数・列数を返す。$O(1)$
- `Matrix<H>::I(n)`
  `n × n` 単位行列を返す。$O(n^2)$
- `A += B`
  同じサイズの行列を加算する。$n$ 行 $m$ 列に対して $O(nm)$
- `A -= B`
  同じサイズの行列を減算する。$n$ 行 $m$ 列に対して $O(nm)$
- `A *= B`
  `A` を行列積に置き換える。`A` が $n$ 行 $p$ 列、`B` が $p$ 行 $m$ 列なら $O(npm)$。固定 mod の `modint` を通常の加算・乗算で使う場合は、右辺の転置に $O(pm)$ の追加領域を使うことがある
- `A.pow(k)`
  $n$ 次正方行列の非負整数 $k$ 乗を返す。$O(n^3 \log k)$
- `A.pow_sum(k)`
  正方行列と非負整数 `k` に対し、$(A^k, I+A+\cdots+A^{k-1})$ の pair を返す。$n$ を行列の次数として、$k \ge 1$ で時間 $O(n^3\log k)$、作業領域 $O(n^2)$
- `A.pow_apply(k, v)`
  正方行列の冪を列ベクトルに適用し、$A^k v$ を `vector<T>` で返す。`k` は非負、`v.size() == A.width()` とする。行列の次数を $n$ として、時間は $O(n^3\log k)$、作業領域は $O(n^2)$

## 使い方
実行時にサイズを決める場合や長方形の行列には `Matrix<H>` を使う。
サイズが固定の正方行列には `SquareMatrix<H, SIZE>` を使う。固定 mod の `mint` で同じ右辺との積を繰り返す場合は、`SquareMatrixMint<SIZE>` で右辺の転置を再利用できる。

通常の加算と乗算を使う行列は、係数型に合わせて `Matrix<SemiRing<long long>>` や `Matrix<SemiRing<mint>>` と書く。
独自の半環を使うには、`H` に係数型 `using T` と、`static` メンバ関数 `mul(a, b)`（積を返す）、`add(a, b)`（`a` に和を代入する）、`one()`（乗法単位元）、`zero()`（加法単位元）を定義する。

体上の行列 `A` から行列式や連立一次方程式の解を求めるときは、`matrix_determinant(A.A)` や `solve_linear_system(A.A, b)` のように係数の二次元配列を渡す。これらの関数は半環 `H` の演算を使わない。

`auto result = A.pow_apply(k, v);` は全状態の遷移を `k` 回進めたいときに使う。
1回の適用は $\mathrm{result}_i=\sum_j A_{ij}v_j$ で、係数の積が非可換でもこの順序を保つ。

## 例
min-plus 半環では加算に最小値、乗算に和を使う。辺の重みを入れた行列の $k$ 乗は、辺をちょうど $k$ 本たどって各頂点間を移動する最小コストを表す。
`zero()` は到達不能を表す値で、計算で扱う有限の経路長より大きく取る。

```cpp
struct MinPlus {
    using T = long long;
    static T zero() { return 1LL << 60; }
    static T one() { return 0; }
    static T mul(T a, T b) { return a == zero() || b == zero() ? zero() : a + b; }
    static void add(T &a, T b) { a = std::min(a, b); }
};
Matrix<MinPlus> a(2);
a[0][1] = 2;
a[1][0] = 3;
auto b = a.pow(2);  // b[0][0] == 5
```

## 実装上の補足
`pow` は最初の単位行列との積をコピーに置き換え、正の指数では行列積を1回省く。
`pow_sum` は $P(2a)=P(a)^2$、$S(2a)=S(a)+P(a)S(a)$ で倍増する。
`pow_apply` は指数の各1ビットでベクトルだけを更新する。
固定幅整数を使う場合は、演算の途中値も含めて係数型の範囲に収める必要がある。
