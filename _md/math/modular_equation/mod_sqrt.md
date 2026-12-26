---
title: 平方根(mod p)
documentation_of: //math/modular_equation/mod_sqrt.cpp
---

## 説明
素数 mod $p$ で整数 $a$ の平方根を求める。

## できること
$p\equiv 1\pmod 4$ のとき、$z$ を $p$ に対する最小の正の平方非剰余とする。

- `long long mod_sqrt(long long a, long long p)`
  $x^2\equiv a\pmod p$ を満たす $0\le x<p$ を1つ返す。解がなければ `-1`。
  $p=2$ または $p\equiv 3\pmod 4$ なら $O(\log p)$。$p\equiv 1\pmod 4$ なら $O(\log^2 p)$、$z$ の探索を含む場合は $O(\log^2 p+z\log p)$

## 使い方
`p` には $2\le p<2^{63}$ の素数を指定する。`a` には負数も使える。

```cpp
long long x = mod_sqrt(10, 13);  // 6 または 7
```

## 実装上の補足
$p\equiv 1\pmod 4$ では Tonelli-Shanks 法を使う。平方非剰余は Jacobi 記号で判定し、乗算には Montgomery 乗算を使う。
同じ $p$ で続けて呼び出すと、平方非剰余の累乗を再利用する。
