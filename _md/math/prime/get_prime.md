---
title: 素数列挙
documentation_of: //math/prime/get_prime.cpp
---

## 説明
$n$ 以下の素数を昇順に列挙する。指定した位置から一定の間隔で素数を取り出すこともできる。

## できること
作業領域には列挙結果の配列を含めない。

- `vector<int> get_prime(int n)`
  $n$ 以下の素数を昇順で返す。$n < 2$ なら空の配列を返す。時間 $O(n \log\log n)$、作業領域 $O(\sqrt n)$

`PrimeWheelSieve` は $M$ 以下の素数に小さい順に $0$ から番号を付け、総数を `int count` に格納する。
$M < 2$ なら `count` は $0$ で、`primes` と `picked` はともに空になる。

- `PrimeWheelSieve(int M)`
  すべての素数を `vector<int> primes` に格納する。`picked` は空になる。時間 $O(M \log\log M)$、作業領域 $O(\sqrt M)$
- `PrimeWheelSieve(int M, int a, int b)`
  $a \ge 1$、$b \ge 0$ とし、番号が $b, b+a, b+2a, \ldots$ の素数だけを `vector<int> picked` に格納する。$b$ が素数の総数以上なら `picked` は空になる。`primes` は常に空になる。時間 $O(M \log\log M)$、作業領域 $O(\sqrt M)$

## 使い方
すべての素数を配列で得るには `get_prime(n)` を使う。一定の間隔で取り出すには `PrimeWheelSieve(M, a, b)` を使う。

```cpp
auto primes = get_prime(10);    // {2, 3, 5, 7}
PrimeWheelSieve sub(20, 2, 1);  // sub.picked = {3, 7, 13, 19}, sub.count = 8
```

## 実装上の補足
$7$ 以上では $30$ と互いに素な数を候補に残し、区間を分けてエラトステネスの篩をかける。
間引く場合は、区間ごとに素数を数えながら指定された番号の素数だけを取り出す。
