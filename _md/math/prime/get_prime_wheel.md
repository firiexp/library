---
title: 素数列挙(mod 30 Wheel Sieve)
documentation_of: //math/prime/get_prime_wheel.cpp
---

## 説明
mod 30 の wheel sieve で $M$ 以下の素数を列挙する。

## できること
- `PrimeWheelSieve(int M)`
  $M$ 以下の素数をすべて `primes` に昇順で列挙し、総数を `count` に記録する。$O(M\log\log M)$
- `PrimeWheelSieve(int M, int a, int b)`
  $M$ 以下の素数のうち、0 始まりで $b, b + a, b + 2a, \ldots$ 番目の素数だけを `picked` に格納し、全素数の総数を `count` に記録する（$a \ge 1, b \ge 0$）。$O(M\log\log M)$
- `int count`
  $M$ 以下の素数の個数
- `vector<int> primes`
  `PrimeWheelSieve(M)` で列挙した素数列
- `vector<int> picked`
  `PrimeWheelSieve(M, a, b)` で抽出した素数列

## 使い方
全素数が必要なら `PrimeWheelSieve(M)`、等差間隔での抽出と総数だけが必要なら `PrimeWheelSieve(M, a, b)` を使う。

```cpp
PrimeWheelSieve all(100);       // all.primes に 100 以下の全素数
PrimeWheelSieve sub(100, 2, 1); // sub.picked に {3, 7, 13, ...}, sub.count = 25
```
