---
title: 疎行列の行列式と最小多項式
documentation_of: //math/linear_algebra/sparse_matrix_determinant.cpp
---

## 説明
素数 mod $p$ の疎な正方行列に対して、行列式と最小多項式を求める。

## できること
$N$ を行列 `a` の行数、$M$ を格納した要素の総数とする。誤り確率は乱数を独立かつ一様に選ぶ場合の上界。

- `T sparse_matrix_determinant(const SparseMatrix<T>& a, uint64_t seed = random_device{}())`
  行列式を返す。正則行列では多くとも $((N^2+N)/(p-1))^8$ の確率で $0$ を返し、特異行列では必ず $0$ を返す。時間 $O(N(N+M))$、追加領域 $O(N)$
- `vector<T> sparse_matrix_minimal_polynomial(const SparseMatrix<T>& a, uint64_t seed = random_device{}())`
  元の行列のモニック最小多項式を、定数項から次数の昇順に返す。確率 $(2N/p)^2$ 以下で真の約数を返す。時間 $O(N(N+M))$、追加領域 $O(N)$

## 使い方
係数型 `T` には素数 mod の modint など、`T::get_mod()` で法 $p$ を返す型を使う。
`SparseMatrix<T>` の第 `i` 行に、列番号と値の組を入れる。同じ位置の値は足し合わせる。

```cpp
SparseMatrix<mint> a(3);
a[0] = { {0, 2}, {1, 1} };
a[1].emplace_back(1, 3);
a[2].emplace_back(2, 2);
mint det = sparse_matrix_determinant(a);       // 12
auto p = sparse_matrix_minimal_polynomial(a);  // {6, -5, 1} (mod 998244353)
```

## 実装上の補足
最小多項式は $u^\top A^k v$ の $2N$ 項に Berlekamp–Massey 法を適用し、最大2回の射影のうち次数の高い方を採る。
行列式では非零の乱数を対角に持つ行列 $D$ を選び、$DA$ を射影する。定数項が $0$ なら特異と判定でき、次数が $N$ なら定数項から行列式が定まる。どちらも満たさない場合は $D,u,v$ を選び直し、8回とも判定できなければ $0$ を返す。
