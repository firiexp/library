---
title: 固定サイズの正方行列(固定 mod の mint 専用)
documentation_of: //math/linear_algebra/squarematrix_mint.cpp
---

## 説明
係数が `mint` の固定サイズの正方行列を扱う。同じ行列を右から何度も掛けるときは、右辺を準備して行列積と行ベクトル積の両方に使える。

## できること
行列の次数 `SIZE` を $S$ とする。$0\le n\le S$ を指定すると、行列は左上の $n$ 行 $n$ 列、行ベクトルは先頭の $n$ 要素を使い、結果の残りの要素を $0$ にする。
累乗の指数 $k$ は非負整数とする。

- `SquareMatrixMint<SIZE> A`
  零行列を作る。$O(S^2)$
- `SquareMatrixMint<SIZE>::I(n = SIZE)`
  左上に $n$ 次単位行列を置いた行列を返す。$O(S^2)$
- `A[i]`
  $0$ 始まりで第 $i$ 行への参照を返す。$O(1)$
- `A += B`
  行列 `B` を加える。$O(S^2)$
- `A -= B`
  行列 `B` を引く。$O(S^2)$
- `A *= B`
  行列 `B` を右から掛ける。$O(S^3)$
- `A.mul_assign(B, n = SIZE)`
  両行列の左上の $n$ 行 $n$ 列を掛け、積を `A` に代入する。$O(S^2+n^3)$
- `A.pow(k, n = SIZE)`
  左上の $n$ 次正方行列を $k$ 乗する。$k=0$ なら `I(n)` を返す。$O(S^2+n^3\log k)$
- `A.pow_sum(k, n = SIZE)`
  左上の $n$ 次正方行列を $X$ として $(X^k,I+X+\cdots+X^{k-1})$ を返す。$k=0$ なら `I(n)` と零行列を返す。$O(S^2+n^3\log k)$
- `x * A`
  長さ $S$ の行ベクトル `x` に右から `A` を掛けて返す。$O(S^2)$
- `A.mul_vec(x, n = SIZE)`
  `x` の先頭の $n$ 要素に `A` の左上の $n$ 次正方行列を右から掛けて返す。$O(S+n^2)$
- `A.mul_vec_assign(x, n = SIZE)`
  `A.mul_vec(x, n)` の結果を `x` に代入する。$O(S+n^2)$
- `B.prepare_mul(p, n = SIZE)` / `B.prepare_vec_mul(p, n = SIZE)`
  `B` の左上の $n$ 行 $n$ 列を右辺として `p` に保存する。$O(n^2)$
- `A.mul_assign_prepared(p, work, n, clear_unused = true)`
  `p` に保存した右辺を `A` に右から掛ける。`false` を指定すると左上の $n$ 行 $n$ 列以外を保つ。`true` なら $O(S^2+n^3)$、`false` なら $O(n^3)$
- `B.mul_vec_prepared(x, p, vec, n)`
  `p` に保存した右辺を `x` に右から掛けて返す。$O(S+n^2)$
- `B.mul_vec_assign_prepared(x, p, vec, n)`
  `B.mul_vec_prepared(x, p, vec, n)` の結果を `x` に代入する。$O(S+n^2)$

## 使い方
`using Mat = SquareMatrixMint<100>;` のように次数を指定する。行ベクトルには `Mat::ar` を使う。係数の演算を自分で定義する場合は `SquareMatrix` を使う。

右辺は `Mat::PreparedMul` 型の `p` に保存する。`p` はコピーでき、準備後に `B` を書き換えても `p` には準備した時点の値が残る。積を求めるときの $n$ は準備したときの次数以下にする。
行列積には `Mat::MatrixMulScratch` 型の `work`、行ベクトル積には `Mat::VecMulScratch` 型の `vec` を作業領域として渡す。
`p` の代わりに `work` や `vec` に右辺を保存した場合は、積を求めるときに `p` を省略する。

## 例
### 行列の累乗と累積和
```cpp
SquareMatrixMint<2> A;
A[0][0] = 1; A[0][1] = 1;
A[1][0] = 1; A[1][1] = 0;
auto Ak = A.pow(5);                // A^5
auto [power, sum] = A.pow_sum(5);  // A^5 と I + A + ... + A^4
```

### 同じ行列を右から繰り返し掛ける場合
```cpp
using Mat = SquareMatrixMint<100>;
Mat a = Mat::I(), b = Mat::I();
b[0][1] = 2;
Mat::PreparedMul p;
Mat::MatrixMulScratch work;
Mat::VecMulScratch vec;
b.prepare_mul(p, 50);
a.mul_assign_prepared(p, work, 50);
Mat::ar x{};
x[0] = 1;
auto y = b.mul_vec_prepared(x, p, vec, 50);  // y[0] = 1, y[1] = 2
```

## 実装上の補足
`pow` は行列積の回数を比べ、二分累乗法と幅 3 のスライディングウィンドウ法から選ぶ。
`pow_sum` は逆元を使わないので、$X-I$ が特異でも計算できる。
