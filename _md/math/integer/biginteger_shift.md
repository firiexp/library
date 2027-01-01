---
title: 多倍長整数のビットシフト
documentation_of: //math/integer/biginteger_shift.cpp
---

## 説明
多倍長整数を左右にビットシフトする。負数を右にシフトするときは負の無限大方向に丸める。

## できること
`x` は `BigInteger` または `HexBigInteger` の値、$N$ は `x` の桁数とする。シフト量 `k` は 0 以上の `int` とする。

- `x << k`
  $x\cdot 2^k$ を返す。`BigInteger` は $O((N+k)\log(N+k))$、`HexBigInteger` は $O(N+k)$
- `x >> k`
  $\lfloor x/2^k\rfloor$ を返す。`BigInteger` は $O(N\log N)$、`HexBigInteger` は $O(N)$
- `x <<= k`、`x >>= k`
  `x` をシフト結果で更新し、`x` への参照を返す。計算量は対応するシフトと同じ

## 使い方
`math/integer/biginteger_shift.cpp` を読み込むと、[多倍長整数(BigInteger)](biginteger.cpp.html)の四則演算や基数変換も使える。

```cpp
BigInteger x(-13);
auto y = x >> 2;  // -4
x <<= 3;          // -104
```

## 実装上の補足
`HexBigInteger` は内部の桁をずらし、端数のビットを隣の桁へ移す。
`BigInteger` は大きなシフトに $2^k$ との乗除算を使うため、途中の計算を含めて NTT の変換長を $2^{21}$ 以下に収める必要がある。
