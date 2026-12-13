---
title: Floor Sum
documentation_of: //math/integer/floor_sum.cpp
---

## 説明
$\sum_{i=0}^{n-1} \lfloor (ai+b)/m \rfloor$ を求める。

## できること
- `T floor_sum<T = ll>(ll n, ll m, ll a, ll b)`
  $0 \le n$、$1 \le m$ に対して床関数の和を返す。`a`, `b` は負や `m` 以上でもよい。$O(\log m)$

## 使い方
型引数 `T` を省略すると `ll` で返す（総和が `ll` に収まる必要がある）。
総和が `ll` に収まらない場合でも `mint` を指定して求めることが可能。

```cpp
ll sum = floor_sum(2, 3, -1, 0);                    // -1
mint rem = floor_sum<mint>(4000000000LL, 1, 2, 0);  // 469423897 (MOD = 998244353)
```
