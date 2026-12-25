---
title: 多項式剰余の冪計算(高速Kitamasa法)
documentation_of: //fps/recurrence/fastkitamasa.cpp
---

## 説明
多項式 $f(x)$ に対する $x^k \bmod f(x)$ の係数列を求める。

## できること
$N \ge 1$ を $f$ の次数とする。`Poly` は入力多項式の型を表す。

- `FastKitamasa solver(f)`
  多項式 `f` による剰余の計算を準備する。最高次係数は非零かつ mod と互いに素とする。$O(N)$
- `Poly kitamasa(long long k) const`
  非負整数 `k` に対し $x^k \bmod f(x)$ を長さ $N$ で返す。時間 $O(N\log N\log k)$、追加領域 $O(N)$。$k<N$ なら時間 $O(N)$
- `Poly multiply_mod(const Poly& a, const Poly& b) const`
  $ab \bmod f(x)$ を長さ $N$ で返す。両入力の長さは $N$ 以下とする。$O(N\log N)$

## 使い方
`fps/recurrence/fastkitamasa.cpp` と多項式の定義を読み込む。mod が `998244353` なら `fps/core/ntt.cpp` の `poly` を使う。別の mod では `MOD` を指定し、`fps/core/fft.cpp` の `ArbitraryModPoly` を使う。
$N$ 以上で最小の $2$ の冪を $L$ とする。多項式の型は長さ $2L$ の変換を扱える必要がある。
`kitamasa` と `multiply_mod` は `const` でも内部のキャッシュを更新するため、同じインスタンスで並行して呼び出さない。

```cpp
poly f(vector<mint>{-1, -1, 1});
FastKitamasa solver(f);
poly remainder = solver.kitamasa(10);
```

$f(x) = x^2 - x - 1$ に対し、結果は $34 + 55x$、係数列は `{34, 55}` となる。
線形漸化式の値だけが必要なら `fps/recurrence/linear_recurrence.cpp` を使い、剰余の全係数を再利用する場合はこのクラスを使う。

## 実装上の補足
最高次係数で割って $f$ をモニックにする。定数項が $0$ でもよい。
積の高次部分から商を求めるときに、$f$ の係数を逆順にした冪級数の逆元を使う。逆元は初めて必要になったときに一度だけ計算し、以後の呼び出しで再利用する。
`kitamasa` は指数を上位ビットから処理する。`poly` で次数と指数が大きく、$f$ と $x^L+1$ が互いに素なら、途中の剰余に $x^L+1$ を掛けた形で二乗を繰り返し、最後にこの因子を取り除く。
