---
title: 体上の掃き出し法(Gauss-Jordan法)
documentation_of: //math/linear_algebra/gauss_jordan.cpp
---

## 説明
行列を掃き出し法で変形し、階数を求める。`modint` を使う場合は素数を mod とする。

## できること
- `int gauss_jordan(vector<vector<T>>& A, bool is_extended = false)`
  `A` を簡約行基本形に変形し、階数を返す。`is_extended = true` なら最終列を右辺とし、係数行列だけを簡約する。$H$ 行 $W$ 列に対して $O(HW\min(H,W))$

## 使い方
`A` を `vector<vector<T>>` で渡す。
連立一次方程式 `Ax = b` を扱うときは、拡大行列 `[A | b]` を作って `is_extended = true` を指定する。

係数がすべて 0 で右辺が 0 でない行があれば、解は存在しない。
特殊解と零空間の基底を直接得る場合は `math/linear_algebra/solve_linear_system.cpp` の `solve_linear_system(A, b)` を使う。
