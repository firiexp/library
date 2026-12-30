---
title: 形式的冪級数の合成と合成逆元
documentation_of: //fps/evaluation/composition.cpp
---

## 説明
形式的冪級数の合成と合成逆元を求める。

## できること
$n$ は返す係数の個数、$m$ は係数配列 `f.v` の長さとする。

- `poly composition(const poly& f, const poly& g, int n)`
  $f(g(x)) \bmod x^n$ を返す。$n \le 2^{21}$ とする。$g(0) = 0$ なら $O(n\log^2 n)$
  $g(0) \ne 0$ なら $m \le 2^{22}$ とし、$f$ の $n$ 次以上の項も含めて渡す。$O(n\log^2 n + m\log m)$
- `poly compositional_inverse(const poly& f, int n)`
  $g(0) = 0$ かつ $f(g(x)) \equiv g(f(x)) \equiv x \pmod{x^n}$ を満たす $g$ を返す。$n \le 2^{21} + 1$、$f(0) = 0$ とし、$n \ge 2$ では $f$ の $1$ 次の係数が $0$ でないことが必要。$O(n\log^2 n)$

## 使い方
係数を mod $998244353$ で定数項から次数の昇順に並べる。`poly` の `log`、`exp`、`pow`、`sqrt` も使う場合は `fps/core/ntt.cpp` を include する。

```cpp
poly f(vector<mint>{1, 2, 3});
poly g(vector<mint>{0, 1, 1});
poly h = composition(f, g, 4);             // 1 + 2x + 5x^2 + 6x^3
poly inv = compositional_inverse(g, 4);    // x - x^2 + 2x^3
```

## 実装上の補足
合成には Kinoshita–Li 法を使い、$c = g(0)$ が非零なら先に `taylor_shift` で $f(x+c)$ を求める。
$g(x)-c$ の最低次数が $r$ のとき、$f(x+c)$ のうち $kr < n$ を満たす $k$ 次の項だけを合成に使う。
合成逆元は、ラグランジュの反転公式の指数を $n-1$ 以上の最小の $2$ のべき乗に選び、合成と同じ変換で求める。
