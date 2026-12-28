---
title: 素因数分解(Pollard Rho)
documentation_of: //math/prime/primefactor_ll.cpp
---

## 説明
Miller-Rabin 素数判定と Pollard's rho で、$1 \le n < 2^{63}$ の整数を素因数分解する。

## できること
- `bool miller_rabin(T n)`
  $n < 2^{63}$ の整数 `n` が素数なら `true`、それ以外は `false` を返す。$n \le 1$ なら負数も含めて $O(1)$、$n \ge 2$ なら $O(\log n)$
- `T pollard_rho(T n)`
  $4 \le n < 2^{63}$ の合成数 `n` の非自明な約数を 1 つ返す。最小素因数を $p$ として期待 $O(\sqrt{p})$
- `vector<T> prime_factor(T n)`
  $1 \le n < 2^{63}$ の整数 `n` の素因数を重複も含めて昇順で返す。$n = 1$ なら空。期待 $O(n^{1/4})$

## 使い方
```cpp
auto factors = prime_factor(360LL); // {2, 2, 2, 3, 3, 5}
```

## 実装上の補足
小さい素因数は `ExactDiv` による試し割りで先に落とし、残りを Montgomery 乗算を用いた Pollard's rho と短い Pollard's $p - 1$ で分解する。
コンパイラが 128 bit 整数をサポートしない場合は、内部部品 `math/internal/montgomery.cpp` の 64 bit 整数用の乗算を使う。
乱数生成器と乗算に使う法はスレッドごとに保持する。

上限が小さい整数を大量に分解する場合は、`linear_sieve.cpp` の `LinearSieve::prime_factor` のほうが高速。
