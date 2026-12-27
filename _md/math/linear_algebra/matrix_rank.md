---
title: 行列の階数
documentation_of: //math/linear_algebra/matrix_rank.cpp
---

## 説明
体 `T` 上の行列の階数を前進消去で求める。`modint` を使う場合は素数を mod とする。

## できること
- `int matrix_rank(vector<vector<T>> A)`
  行列の階数を返す。空行列・0列の行列では `0`。$H$ 行 $W$ 列に対し $O(HW\min(H,W))$

## 使い方
各行の長さが等しい行列を渡す。
元の行列が不要なら `matrix_rank(std::move(A))` でコピーを省ける。
簡約行基本形も必要な場合は `gauss_jordan.cpp` の `gauss_jordan` を使う。

```cpp
vector<vector<mint>> A = { {1, 2, 3}, {2, 4, 6}, {0, 1, 1} };
int r = matrix_rank(A);  // 2
```

## 実装上の補足
pivot 行を正規化せず、下側の未確定行だけを消去する。
消去済みの列は以降参照せず、上側の行も更新しない。
