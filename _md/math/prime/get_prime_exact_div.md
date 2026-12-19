---
title: 素数列挙(ExactDiv)
documentation_of: //math/prime/get_prime_exact_div.cpp
---

## 説明
線形篩で $n$ 以下の素数を列挙し、各素数を `exact_div.cpp` の `ExactDiv<uint>` で返す。

## できること
- `vector<ExactDiv<uint>> get_prime_exact_div(int n)`
  $n$ 以下の素数を昇順に並べて返す。$n \le 1$ なら空。$O(n)$

## 使い方
各要素 `p` は素数値を `p.val` に持ち、試し割りでは `x % p.val == 0` の代わりに `p.divide(x)` を使える。

```cpp
auto primes = get_prime_exact_div(1000);
for (const auto& p : primes) {
    if (p.divide(x)) { /* p.val で割り切れる */ }
}
```
