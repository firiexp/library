---
title: 固定した整数の倍数判定(ExactDiv)
documentation_of: //math/prime/exact_div.cpp
---

## 説明
除数を固定し、各整数がその倍数かどうかを乗算と比較だけで判定する。

## できること
- `ExactDiv<T> d(n)`
  除数 $n$（$2$ または正の奇数）の倍数判定を準備する。$O(1)$
- `bool divide(T x) const`
  $x$ が $n$ の倍数なら `true` を返す。$O(1)$
- `T val`
  設定した除数 $n$ を持つ

## 使い方
`T` には 8・16・32・64 ビットの符号なし整数型を使う。

```cpp
ExactDiv<unsigned int> d(7);
bool ok = d.divide(42); // true
```

$n$ 以下の素数に対する判定器をまとめて作るには `get_prime_exact_div.cpp` の `get_prime_exact_div(n)` を使う。

## 実装上の補足
`T` のビット幅を $w$ とし、除数が奇数のときは $\bmod\,2^w$ の逆元を、$2$ のときは $2^{w-1}$ を掛けて $\lfloor (2^w - 1) / n \rfloor$ 以下か比較する。
