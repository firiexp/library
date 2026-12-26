---
title: Garnerのアルゴリズム
documentation_of: //math/modular_equation/garner.cpp
---

## 説明
連立合同式 $x \equiv r_i \pmod{m_i}$ を解き、最小非負解を指定した法で割った余りを求める。
入力の法の積が `long long` に収まらない場合も使える。

## できること
合同式の数を $N$、入力の法の最大値を $B$ とする。
各 $m_i$ は正でどの 2 つも互いに素とし、出力の法 `mod` は正とする。

- `ll Garner(const vector<pair<ll, ll>>& equations, ll mod)`
  最小非負解を $x$ として $x \bmod \mathrm{mod}$ を返す。空列なら `0`。領域 $O(N)$。時間は通常 $O(N^2+N\log B)$、大きな積を加算で求める場合は $O(N^2 \log B)$

## 使い方
`equations[i]` には $(r_i,m_i)$ を入れる。$r_i$ は負でも $m_i$ 以上でもよい。
`mod` は $m_i$ と共通の素因数を持っていてもよい。

```cpp
vector<pair<ll, ll>> equations = { {-3, 5}, {3, 7} };
ll r = Garner(equations, 10);  // 最小非負解は 17、返り値は 7
```

## 実装上の補足
128 ビット整数が使える環境で入力の法がすべて 32 ビットに収まるときは、4 式以上の併合に Barrett 還元を使う。
x86-64 で `FIRIEXP_DISABLE_ASM` を定義すると、インラインアセンブリを使わずに剰余を求める。
128 ビット整数が使えない環境では大きな積を加算で求める。
