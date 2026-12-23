---
title: オイラーのφ関数とメビウス関数の総和
documentation_of: //math/multiplicative/totient_mobius_sum.cpp
---

## 説明
オイラーの $\varphi$ 関数とメビウス関数 $\mu$ の累積和を求める。
固定した $N$ で一度構築すると、$N$ 自身と各商 $\lfloor N/i \rfloor$ までの総和を取り出せる。

## できること
$B$ を篩の上限とする。クエリは $x$ までの総和を $(\sum_{k=1}^{x}\varphi(k), \sum_{k=1}^{x}\mu(k))$ の組で返す。
$x$ には $0 \le x \le B$ の整数、または正の整数 $i$ に対する商 $\lfloor N/i \rfloor$ を指定する。

- `TotientMobiusSum(long long n)`
  $N = n$ の総和を前計算する。篩の上限 $B$ は自動で選ぶ（$N^{2/3}$ を目安とし、既定上限 $10^6$、ただし $\lfloor\sqrt{N}\rfloor$ 以上）。時間 $O(B + N/\sqrt{B})$、領域 $O(B + N/B)$
- `TotientMobiusSum(long long n, int limit)`
  篩の上限 $B = \text{limit}$（$\lfloor\sqrt{N}\rfloor \le B \le N$）を指定して前計算する。時間 $O(B + N/\sqrt{B})$、領域 $O(B + N/B)$
- `pair<long long, long long> get(long long x) const`
  両方の総和を `long long` で返す。$\varphi$ の総和が `long long` に収まる場合に使う。$O(1)$
- `pair<__int128, long long> get_big(long long x) const`
  $\varphi$ の総和を `__int128`、$\mu$ の総和を `long long` で返す。$O(1)$

## 使い方
```cpp
long long n = 10000000000LL;
TotientMobiusSum sums(n);
auto [phi, mu] = sums.get(10);
auto [phi_n, mu_n] = sums.get_big(n);
```

`sums.get(10)` は `{32, -1}`、`sums.get_big(n)` は `{30396355092886216366, -33722}` を返す。

## 実装上の補足
まず奇数だけを対象に、$B$ 以下の累積和を線形篩で求め、$B$ を超える商までの総和をディリクレの双曲線法で求める。
次に $\varphi(2k)$ と $\mu(2k)$ の値を $k$ の偶奇で場合分けし、偶数の寄与を加える。
