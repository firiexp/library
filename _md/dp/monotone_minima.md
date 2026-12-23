---
title: Monotone Minima
documentation_of: //dp/monotone_minima.cpp
---

## 説明
最小値を取る列番号が行に沿って単調に並ぶ行列を、分割統治で探索する。

## できること
行数を $H$、列数を $W$ とする。

- `vector<int> monotone_minima(int h, int w, F select)`
  各行で最小値を取る最左の列番号を返す。列がなければ各行の結果は `-1`。
  `select(row, best, candidate)` は行 `row` で列 `candidate` の値が列 `best` の値より小さければ `true` を返す。
  `select` の判定を除き $O(H+W\log H)$（`select` の呼び出しは $O(W\log H)$ 回）。
  全行で返す列番号が同じなら、`select` の判定を除き $O(H+W)$（`select` の呼び出しは $O(W)$ 回）

## 使い方
各行の最左の最小値を取る列番号が、行番号の昇順に広義単調増加となる行列に使う。

```cpp
vector<vector<int>> a = { {0, 1, 4}, {1, 0, 1}, {4, 1, 0}};
auto argmin = monotone_minima(3, 3, [&](int row, int best, int candidate) {
    return a[row][candidate] < a[row][best];
});
```

下三角の候補を扱う例は [Monge DP の解き方](../guides/monge_dp.html) を参照。
