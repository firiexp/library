---
title: 素数列挙(mod 30 Wheel Sieve)
documentation_of: //math/prime/get_prime_wheel.cpp
---

## 説明
$M$ 以下の素数を昇順に列挙する。指定した位置から一定の間隔で素数を取り出すこともできる。

## できること
素数には小さい順に $0$ から番号を付ける。どちらの方法でも、`int count` に素数の総数を格納する。
$M < 2$ なら `count` は $0$ で、`primes` と `picked` はともに空になる。作業領域には列挙結果の配列を含めない。

- `PrimeWheelSieve(int M)`
  すべての素数を `vector<int> primes` に格納する。`picked` は空になる。時間 $O(M \log\log M)$、作業領域 $O(\sqrt M)$
- `PrimeWheelSieve(int M, int a, int b)`
  $a \ge 1$、$b \ge 0$ とし、番号が $b, b+a, b+2a, \ldots$ の素数だけを `vector<int> picked` に格納する。`primes` は空になる。時間 $O(M \log\log M)$、作業領域 $O(\sqrt M)$

## 使い方
`PrimeWheelSieve sub(20, 2, 1);` とすると、`sub.picked` には `{3, 7, 13, 19}` が入り、`sub.count` は $8$ になる。
$b$ が素数の総数以上なら `picked` は空になる。

## 実装上の補足
$7$ 以上では $30$ と互いに素な数を候補に残し、区間を分けてエラトステネスの篩をかける。
間引く場合は、区間ごとに素数を数えながら指定された番号の素数だけを取り出す。
