---
title: Gauss-Jordan消去(modint)
documentation_of: //math/linear_algebra/gauss_jordan_mint.cpp
---

## 説明
Gauss-Jordan 消去を行う。modint を使う場合は素数を mod とする。
行列を簡約行基本形に変形し、階数を返す。

## できること
- `int gauss_jordan(vector<vector<T>>& A, bool is_extended = false)`
  行列 `A` を破壊的に簡約行基本形へ変形し、rank を返す。`is_extended = true` なら最後の列を拡大係数列として pivot 候補から除く。$H$ 行 $W$ 列に対して $O(HW\min(H,W))$

## 使い方
`A` を `vector<vector<T>>` で渡す。
連立一次方程式 `Ax = b` を扱うときは、拡大行列 `[A | b]` を作って `is_extended = true` を指定する。

返り値の rank と、変形後の末尾行を見れば解の有無を判定できる。
特殊解と零空間の基底を直接得る場合は `math/linear_algebra/solve_linear_system.cpp` の `solve_linear_system(A, b)` を使う。
