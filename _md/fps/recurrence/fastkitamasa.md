---
title: 多項式剰余の冪計算(高速Kitamasa法)
documentation_of: //fps/recurrence/fastkitamasa.cpp
---

## 説明
多項式 $f(x)$ に対する $x^k \bmod f(x)$ の係数列を求める。

## できること
$N\ge1$ を $f$ の次数とする。

- `FastKitamasa solver(f)`
  多項式 `f` による剰余の計算を準備する。最高次係数は係数の mod と互いに素とする。$O(N\log N)$
- `poly kitamasa(long long k) const`
  非負整数 `k` に対し $x^k \bmod f(x)$ を長さ $N$ で返す。$O(N\log N\log k)$
- `poly multiply_mod(const poly& a, const poly& b) const`
  $ab \bmod f(x)$ を長さ $N$ で返す。両入力の長さは $N$ 以下とする。$O(N\log N)$

## 使い方
`fps/recurrence/fastkitamasa.cpp` と、使う `poly` の定義を読み込む。mod が `998244353` なら `fps/core/ntt.cpp`、別の mod を使うなら `MOD` を指定して `fps/core/fft.cpp` を選ぶ。

```cpp
poly f(vector<mint>{-1, -1, 1});
FastKitamasa solver(f);
poly remainder = solver.kitamasa(10);
```

$f(x)=x^2-x-1$ に対し、結果は $34+55x$、係数列は `{34, 55}` となる。
線形漸化式の値だけが必要なら `fps/recurrence/linear_recurrence.cpp` を使い、剰余の全係数を再利用する場合はこのクラスを使う。

## 実装上の補足
反転した $f$ の逆多項式を前計算し、積の高次部分から商を求めて剰余を計算する。
定数項が0の多項式や非モニック多項式にも対応する。
