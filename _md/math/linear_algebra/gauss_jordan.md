---
title: 体上の掃き出し法(Gauss-Jordan法)
documentation_of: //math/linear_algebra/gauss_jordan.cpp
---

## 説明
体上の行列に掃き出し法を適用する。`modint` を使う場合は法を素数とする。

## できること
- `int gauss_jordan(vector<vector<T>>& A, bool is_extended = false)`
  `A` を簡約行基本形に変形し、階数を返す。`is_extended = true` なら最終列を右辺とし、係数行列だけを簡約する。$H$ 行 $W$ 列に対し、時間 $O(HW\min(H,W))$、作業領域 $O(W)$

## 使い方
`A` を `vector<vector<T>>` で渡す。
連立一次方程式 $Ax=b$ を扱うときは、拡大行列 `[A | b]` を作って `is_extended = true` を指定する。

係数がすべて 0 で右辺が 0 でない行があれば、解は存在しない。
特殊解と零空間の基底を直接得る場合は `math/linear_algebra/solve_linear_system.cpp` の `solve_linear_system(A, b)` を使う。

```cpp
vector<vector<mint>> A = { {1, 2, 5}, {3, 4, 11} };
int rank = gauss_jordan(A, true);  // rank == 2, A[0][2] == 1, A[1][2] == 2
```

## 実装上の補足
前進消去でピボット列を決める。後退代入では自由変数の列と右辺をまとめて更新し、最後に元の列順に戻す。

`modint` で法 $p$ が $2$ なら、行の加減算に XOR を使う。
$p>2$ なら、同じ行への複数の操作をまとめ、符号なし 64 ビット整数で積和を計算する。
AVX2 が使える環境では、長い行の積和を 4 要素ずつ計算する。
1 回にまとめる操作数 $b$ は $(p-1)+b(p-1)^2 \le 2^{64}-1$ を満たす範囲に収める。
