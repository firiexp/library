---
layout: page
title: Monge DP の解き方
---

# Monge DP の解き方

## 遷移元の値がそろっているとき
$k$ 回に分割したときの最小費用を $D_k(j)$ とする。$D_{k-1}$ が計算済みなら、
$$
D_k(j)=\min_{i<j}\bigl(D_{k-1}(i)+w(i,j)\bigr)
$$
の候補はすべて評価できる。$j$ を行、$i$ を列に取り、各行の最左の最小値を取る列番号が単調に増えるなら [Monotone Minima](../dp/monotone_minima.cpp.html) が使える。前の段で到達できる最小の $i$ に合わせて列の開始位置を決める。

次の例では、長さ 5 の列を二つの空でない区間に分ける。区間長の二乗の和を最小にする分割を、各末尾 `j` について求める。列番号に 1、行番号に 2 を足すと、遷移元 `i` と遷移先 `j` になる。比較関数では `i >= j` の候補を除いてから費用を計算する。

```cpp
int n = 5;
auto cost = [](int i, int j) { return i * i + (j - i) * (j - i); };
auto split = monotone_minima(n - 1, n - 1, [&](int row, int best, int candidate) {
    int j = row + 2;
    if (candidate + 1 >= j) return false;
    return cost(candidate + 1, j) < cost(best + 1, j);
});
int cut = split.back() + 1;
int answer = cost(cut, n);
```

最小費用は 13 で、区間長が 2 と 3 になる位置で分ける。

## 遷移元の値を同じ DP で求めるとき
$$
dp[j]=\min_{0\le i<j}\bigl(dp[i]+w(i,j)\bigr)
$$
では、$dp[j]$ が確定した後に列 $j$ が使えるようになる。[LARSCH](../dp/larsch.cpp.html) には行 $j-1$、列 $i$ の値として $dp[i]+w(i,j)$ を渡す。列ごとに定数 $dp[i]$ を足しても Monge 条件は保たれる。

たとえば、空でない区間に分け、区間ごとに固定費 4 と区間長の二乗を払う。長さ 5 の列の最小費用は 21。

```cpp
int n = 5;
vector<long long> dp(n + 1);
auto value = [&](int row, int col) {
    long long length = row + 1 - col;
    return dp[col] + 4 + length * length;
};
Larsch search(n, value);
for (int j = 1; j <= n; ++j) {
    int i = search.next();
    dp[j] = value(j - 1, i);
}
long long answer = dp[n];
```
