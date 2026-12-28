---
title: k乗テーブル(1からnまでのi^k)
documentation_of: //math/modular/powk_all.cpp
---

## 説明
固定した指数 $k$ に対し、$i=1,\ldots,n$ の $i^k$ をまとめて求める。

## できること
$n\ge 0$、$k\ge 0$ とする。$\pi(n)$ は $n$ 以下の素数の個数とする。

- `vector<mint> powk_all(int n, ll k)`
  長さ $n+1$ の配列を返す。添字 $i\ge 1$ の値は $i^k$ を `mint` の法で割った余りで、添字 0 の値は常に 0。時間 $O(n+\pi(n)\log k)$（$k=0$ なら $O(n)$）、領域 $O(n)$

## 使い方
`mint` の法は `MOD` で指定する。合成数も使える。

```cpp
auto p = powk_all(5, 3);  // MOD = 998244353 なら {0, 1, 8, 27, 64, 125}
```

## 実装上の補足
$k\ge 3$ では奇数だけを線形篩にかけ、奇素数の累乗を 8 個ずつまとめて計算する。
合成数の値は $(ab)^k=a^k b^k$ から求める。
