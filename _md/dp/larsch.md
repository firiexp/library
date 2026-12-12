---
title: オンライン Monge DP(LARSCH)
documentation_of: //dp/larsch.cpp
---

## 説明
まだ確定していない DP の値を参照せず、下三角行列の行最小値を行番号の順に求める。

## できること
$N$ 行 $N$ 列の下三角行列 $A$ を扱う。添字は 0 始まりとし、$0\le c\le r<N$ の要素 $A_{r,c}$ を定義する。

- `Larsch search(int n, F value)`
  行数 `n` と、$A_{r,c}$ を返す `value(r, c)` を渡す。時間 $O(\log N)$、領域 $O(N)$。
- `int next()`
  次の行の最小値を取る最左の列番号を返す。全行を処理済みなら `-1`。全 $N$ 回の呼び出しを通して、`value` の呼び出し回数と計算量（`value` を除く）は $O(N)$。

## 使い方
下三角の範囲に収まる $c<d\le r<s$ について、$A_{r,c}+A_{s,d}\le A_{r,d}+A_{s,c}$ が成り立つ行列に使う。`next()` で行 `r` を処理するとき、`value` には列 `c <= r` が渡る。行の引数は `r` より先の行になることがある。

次の例では、区間長の二乗を費用として `dp[j] = min(dp[i] + (j - i)^2)` を $0\le i<j$ で求める。

```cpp
int n = 5;
vector<long long> dp(n + 1);
auto value = [&](int row, int col) {
    long long length = row + 1 - col;
    return dp[col] + length * length;
};
Larsch search(n, value);
for (int row = 0; row < n; ++row) {
    dp[row + 1] = value(row, search.next());
}
```

[Monge DP の解き方](../guides/monge_dp.html) に、遷移を行列に対応させる手順を載せている。

## 実装上の補足
Larmore と Schieber のアルゴリズムを使う。行の間引きと列候補の削減は [noshi91 の解説](https://noshi91.github.io/Library/algorithm/larsch.cpp.html) を参照。
