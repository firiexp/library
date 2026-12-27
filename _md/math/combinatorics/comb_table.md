---
title: 二項係数テーブル(Pascalの三角形)
documentation_of: //math/combinatorics/comb_table.cpp
---

## 説明
パスカルの三角形で二項係数表を作る。
`0 <= i <= n`, `0 <= j <= min(i, m)` の範囲で `res[i][j] = C(i, j)` を持つ。

## できること
- `vector<vector<mint>> comb_table(int n, int m)`
  添字 `0..n`, `0..m` の二項係数表を返す。`j > i` の要素は `0`。時間・領域 $O(nm)$

## 使い方
`mint` を四則演算可能な modint として用意してから呼ぶ。
`res[i][j]` をそのまま参照すれば `C(i, j)` が取れる。

```cpp
auto c = comb_table(5, 5);
mint ans = c[5][2];  // 10
```

## 実装上の補足
`res[i][0] = 1` を起点に
`res[i][j] = res[i - 1][j - 1] + res[i - 1][j]`
で埋める。
