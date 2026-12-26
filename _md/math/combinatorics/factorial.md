---
title: 階乗・二項係数(Factorial)
documentation_of: //math/combinatorics/factorial.cpp
---

## 説明
階乗と階乗逆元を必要に応じて前計算し、二項係数、順列数、重複組合せを求める。

## できること
`Mint` の mod を $M$ とし、$1 \le M \le 2^{31}$ とする。
非負整数の階乗は合成数 mod でも求められる。逆元、階乗逆元、組合せと順列の計算には素数 mod を指定する。
表の拡張が必要な場合は各操作の計算量に `ensure` の時間が加わる。

- `Factorial<Mint = mint> f(int n = 0)`
  `n` まで前計算する。$O(\min(n,M)+\log M)$
- `void ensure(int n) const`
  前計算の上限を `n` まで広げる。表に追加する項数を $\Delta$ として、拡張時は償却 $O(\Delta+\log M)$
- `int max_n() const`
  現在の mod で前計算を要求した最大の添字を返す。初期値は `0`。$O(1)$
- `Mint fact(int k) const`
  $k \ge 0$ なら $k!$、$k < 0$ なら `inv_fact(-k)` を返す。$O(1)$
- `Mint inv(int k) const`
  $k$ を $M$ で割った余りの逆元を返す。$k < 0$ または $M$ の倍数なら `0` を返す。$O(1)$
- `Mint inv_fact(int k) const`
  $(k!)^{-1}$ を返す。$k < 0$ または $k \ge M$ なら `0` を返す。$O(1)$
- `Mint operator[](int k) const`
  `fact(k)` と同じ値を返す。$O(1)$
- `Mint C(int n, int k) const`
  二項係数 $\binom{n}{k}$ を返す。$n<M$ が必要。$k<0$ または $k>n$ なら `0`。$O(1)$
- `Mint large_C(long long n, long long k) const`
  $t=\min(k,n-k)<M$ のとき、$n \ge M$ でも $\binom{n}{k}$ を返す。$k<0$ または $k>n$ なら `0`。$O(t)$
- `Mint P(int n, int k) const`
  $n$ 個から $k$ 個を選んで並べる順列数を返す。$n<M$ が必要。$k<0$ または $k>n$ なら `0`。$O(1)$
- `Mint H(int n, int k) const`
  重複組合せの数 $\binom{n+k-1}{k}$ を返す。$n,k>0$ のときは $n+k-1<M$ が必要。負の引数では `0`。それ以外で $k=0$ なら `1`、$n=0$ かつ $k>0$ なら `0`。$O(1)$

## 使い方
同じ `Mint` を使うインスタンスは表を共有する。
[`dynamic_mint`](../modular/modint_arbitrary.cpp.html) では先に `set_mod` を呼ぶ。mod を変更すると、既存のインスタンスも次の参照時に新しい mod で表を作り直す。

$n$ が大きく $t$ が小さい場合は `large_C` を使う。前計算は $t$ までで済む。

```cpp
Factorial<modint<1000000007>> f;
auto a = f.C(5, 2);                   // 10
auto b = f.large_C(1000000012LL, 2);  // 10
auto c = f[-3];                       // 166666668
```

## 実装上の補足
素数 mod では $1 \le k < M$ に対し、階乗と階乗逆元の表から $k^{-1}=(k-1)!/(k!)$ を求める。
前計算の上限を $N$ とすると、表の要素数は $O(\min(N,M))$。mod の変更後も確保済みの領域は再利用する。
少しずつ拡張するときは先の項もまとめて計算する。`max_n()` には先読みした分を含めない。
