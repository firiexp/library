---
title: 区間篩による素数列挙と素因数分解
documentation_of: //math/prime/segmented_sieve.cpp
---

## 説明
半開区間 $[l,r)$ の素数を列挙する。区間内の各整数をまとめて素因数分解することもできる。

## できること
$0 \le l \le r \le 2^{62}$ とし、区間幅を $W = r-l$ とする。作業領域には返り値の配列を含めない。

- `vector<long long> segmented_primes(long long l, long long r)`
  区間内の素数を昇順で返す。時間 $O((\sqrt r + W)\log\log r)$、作業領域 $O(\sqrt r)$
- `vector<vector<long long>> segmented_prime_factors(long long l, long long r)`
  長さ $W$ の配列を返す。添字 $x-l$ には $x$ の素因数が重複を含めて昇順に並ぶ。$0$ と $1$ の素因数列は空になる。時間 $O((\sqrt r + W)\log\log r)$、作業領域 $O(\sqrt r)$

## 使い方
```cpp
auto primes = segmented_primes(14, 20);  // {17, 19}
auto factors = segmented_prime_factors(14, 20);
auto f = factors[18 - 14];  // {2, 3, 3}
```

## 実装上の補足
区間をブロックに分け、各ブロックにエラトステネスの篩をかける。
素数の列挙では奇数だけをビット列で管理し、素因数分解ではブロックごとに各整数を素因数で割った残りを保持する。
