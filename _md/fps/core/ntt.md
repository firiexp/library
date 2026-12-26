---
title: NTT・形式的冪級数(NTT/FPS)
documentation_of: //fps/core/ntt.cpp
---

## 説明
素数 mod $998244353$ で多項式と形式的冪級数を扱う。`poly` には定数項から次数の昇順に係数を格納する。

## できること
計算量の $N$ は入力のうち最も長い係数列の長さを表す。積 $fg$ では $n$ を `f.size()`、$m$ を `g.size()` とする。

- `poly(vector<mint> a)`, `poly{c0, c1, ...}`
  係数列または初期化子リストから多項式を作る。$O(N)$
- `begin()`, `end()`
  係数列のイテレータを返す。範囲 for 文や FastIO で直接扱える。$O(1)$
- `poly operator+(const poly& g)`
  和を返す。$O(N)$
- `poly operator-(const poly& g)`
  差を返す。$O(N)$
- `poly operator*(const poly& g)`
  積を返す。NTT を使う場合は $n+m-2\le 2^{23}$ とする。$O(N\log N)$
- `f += c`, `f -= c`
  定数項に `mint` 型の `c` を加減する。$O(1)$
- `f + c`, `f - c`
  定数項に `mint` 型の `c` を加減した多項式を返す。$O(N)$
- `f *= c`, `f * c`, `c * f`
  各係数を `mint` 型の `c` 倍する。$O(N)$
- `-f`
  各係数の符号を反転した多項式を返す。$O(N)$
- `cut(int len)`
  高次の項を削り、自身の係数列の長さを `len` 以下にする。一時オブジェクトにも使える。$O(N)$
- `poly pre(int len) const`
  下位 `len` 項を返す。足りない係数は 0 で埋める。$O(\mathrm{len})$
- `poly middle_product(poly f, const poly& g)`
  $1\le n\le m$ とする。積 $fg$ の $n-1$ 次から $m-1$ 次までの係数を次数の昇順に返す。NTT を使う場合は $m\le 2^{23}$ とする。$O(m\log m)$
- `poly diff()`
  微分を返す。$O(N)$
- `poly integral()`
  定数項を $0$ として積分した多項式を返す。$O(N)$
- `mint eval(mint x)`
  $x$ での値を返す。$O(N)$
- `pair<poly, poly> divmod(const poly& g) const`
  非零多項式 `g` で割った商と剰余を返す。剰余の末尾の零は除く。$O(N\log N)$
- `f / g`, `f /= g`, `f % g`, `f %= g`, `f.mod(g)`
  非零多項式 `g` による商または剰余を求める。$O(N\log N)$
- `bool mod_sqrt(mint a, mint& x)`
  係数 `a` の平方根があれば `x` に格納して `true` を、なければ `false` を返す。$O(1)$

### 精度を指定する演算
`deg` に精度 $D$ を指定すると、結果の $0$ 次から $D-1$ 次までの係数を求める。省略時（`deg = -1`）は入力の係数列の長さを使う。
定数項を除く非零項の数を $s$ とする。`pow` では最低次の非零項を除いて数える。

- `f.inv(deg)`
  定数項が非零の `f` の逆数を返す。$O(D\log D)$、$s\le 16$ なら $O(D)$
- `f.log(deg)`
  定数項が $1$ の `f` の対数を返す。$O(D\log D)$
- `f.exp(deg)`
  定数項が $0$ の `f` の指数関数を返す。空の入力も使える。$O(D\log D)$、$s\le 32$ なら $O(D)$
- `f.pow(k, deg)`
  `long long` 型の非負整数 $k$ に対し $f^k$ を返す。$O(D\log D+\log k)$、$s\le 16$ かつ $k>64$ なら $O(D+\log k)$
- `f.sqrt(deg)`
  平方根を返す。最低次の非零項が奇数次か、その係数が平方非剰余なら空多項式を返す。$O(N+D\log D)$

## 使い方
`poly` の `log`、`exp`、`pow`、`sqrt` を使うときは、`nth_term` などを通じて `poly` を読み込んでいても `fps/core/ntt.cpp` を include する。

```cpp
poly f(vector<mint>{1, -1});
poly g = f.inv(101);  // 1 + x + ... + x^100
```

### 商の求め方
多項式の商は `f / g`（商と剰余を同時に取るなら `f.divmod(g)`）、形式的冪級数の商の下位 $d$ 項は `(f.pre(d) * g.inv(d)).pre(d)` で求める。後者では `g` の定数項が非零である必要がある。

```cpp
poly f = {1, 2, 3, 4}, g = {1, 1};
poly q = f / g;                         // {3, -1, 4}
poly h = (f.pre(4) * g.inv(4)).pre(4);  // {1, 1, 2, 2}
```

## 実装上の補足
疎な入力には係数の漸化式を使う。例えば `exp` では非零項がすべて偶数次なら偶数次の係数だけを計算する。
NTT の変換長の上限は $2^{23}$ で、`inv`、`exp`、`sqrt` は $D\le 2^{23}$、`log`、`pow` は $D\le 2^{22}$ まで扱える。
