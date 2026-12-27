---
title: 素数列挙
documentation_of: //math/prime/get_prime.cpp
---

## 説明
$n$ 以下の素数を列挙する。

## できること
- `vector<int> get_prime(int n)`
  $n$ 以下の素数を昇順で返す。$n < 2$ なら空の配列を返す。時間 $O(n \log\log n)$、返り値を除く作業領域 $O(\sqrt n)$

## 使い方
`auto primes = get_prime(10);` とすると、`primes` に `{2, 3, 5, 7}` が入る。

## 実装上の補足
$7$ 以上では $30$ と互いに素な数に候補を絞り、区間を分けて篩にかける。
一定の間隔で素数を取り出すときは、`PrimeWheelSieve` を使うとすべての素数を保存せずに済む。
