---
title: 動的サイズの行列(Matrix)
documentation_of: //math/linear_algebra/matrix.cpp
---

## 説明
半環を指定して、行数と列数が実行時に決まる行列の和、積、累乗を求める。

## できること
`A` を $n$ 行 $m$ 列の行列、`T` を係数の型とする。累乗では $n$ 次正方行列と非負整数 $k$ を使う。

- `Matrix<H> A(n, m)`
  各要素を加法単位元で初期化する。$O(nm)$
- `Matrix<H> A(n)`
  $n$ 次正方行列を加法単位元で初期化する。$O(n^2)$
- `A.height()` / `A.width()`
  行数・列数を返す。$O(1)$
- `A[i][j]`
  $0$ 始まりで $i$ 行 $j$ 列の要素を読み書きする。$O(1)$
- `A.begin()` / `A.end()`
  全要素を行ごとに左から右へたどるイテレータを返す。$O(1)$
- `A.to_vector()`
  各行を `vector<T>` にコピーした二次元配列を返す。$O(nm)$
- `Matrix<H>::I(n)`
  $n$ 次単位行列を返す。$O(n^2)$
- `A == B`
  行数、列数、全要素が一致するかを返す。$O(nm)$
- `A += B`
  同じ大きさの行列 `B` を加える。$O(nm)$
- `A -= B`
  同じ大きさの行列 `B` を引く。独自の半環では係数の符号反転を使う。$O(nm)$
- `A *= B`
  $m$ 行 $p$ 列の行列 `B` を右から掛ける。積の格納先を除く作業領域は $O(m+p)$、時間は $O(nmp)$
- `A.pow(k)`
  $A^k$ を返す。$k=0$ なら単位行列。$O(n^3\log k)$
- `A.pow_sum(k)`
  $(A^k,I+A+\cdots+A^{k-1})$ を返す。$k=0$ なら単位行列と零行列。$O(n^3\log k)$
- `A.pow_apply(k, v)`
  長さ $n$ の列ベクトル `v` に対して $A^k v$ を返す。$O(n^3\log k)$

## 使い方
通常の加算と乗算を使うなら `Matrix<SemiRing<long long>>` や `Matrix<SemiRing<mint>>` と書く。
`dynamic_modint` を使うときは行列を作る前に mod を設定し、計算中は変更しない。
`SemiRing` の係数が `modint` または `dynamic_modint` なら、mod が $2^{31}$ を超えても行列の加減算、積、累乗を計算できる。
サイズが固定の正方行列には `SquareMatrix` を使える。`mint` で同じ行列を右から何度も掛ける場合は、`SquareMatrixMint` で右辺の準備を 1 回にまとめられる。
独自の半環 `H` には係数型 `T` と、積を返す `mul(a, b)`、`a` に和を代入する `add(a, b)`、乗法単位元を返す `one()`、加法単位元を返す `zero()` を定義する。各関数は `static` とする。

`A + B`、`A - B`、`A * B` で計算結果を新しい行列として受け取れる。
行列式や連立一次方程式の解を求めるときは、体上の行列を `matrix_determinant(A.to_vector())` や `solve_linear_system(A.to_vector(), b)` のように渡す。
列ベクトルに $k$ 回作用させるだけなら `A.pow_apply(k, v)` を使う。1 回の作用で得る第 $i$ 成分は $\sum_j A_{ij}v_j$ で、積が非可換でもこの順序を保つ。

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
auto b = a.pow(2);  // b[0][0] = 5
```

## 実装上の補足
要素を行優先で並べ、`A[i]` は第 $i$ 行を参照する。行列を代入し直した後は、行の参照やイテレータを取り直す。
`modint` や `dynamic_modint` を `SemiRing` で使うときは、右辺の列を区切って複数の内積をまとめて求める。
