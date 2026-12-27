---
title: 中国剰余定理(Chinese Remainder Theorem)
documentation_of: //math/modular_equation/crt.cpp
---

## 説明
連立合同式 $x \equiv r_i \pmod{m_i}$ の最小非負解を求める。
法どうしが互いに素でない場合も扱える。

## できること
合同式の数を $N$、法の最大値を $B$、法の最小公倍数を $M$ とする。
各 $m_i$ は正とし、$M$ が `long long` に収まる必要がある。

- `pair<ll, ll> CRT(const vector<pair<ll, ll>>& a)`
  最小非負解を $r$ として `(r, M)` を返す。解がなければ `(0, 0)`、空列なら `(0, 1)` を返す。$O(N \log B)$

## 使い方
`a[i]` には $(r_i,m_i)$ を入れる。$r_i$ は負でも $m_i$ 以上でもよい。
解があるとき、すべての解は $x \equiv r \pmod M$ を満たす。

```cpp
auto [r, m] = CRT({ {-1, 6}, {3, 8} });  // r = 11, m = 24
```
