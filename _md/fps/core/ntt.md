---
title: NTT・形式的冪級数(NTT/FPS)
documentation_of: //fps/core/ntt.cpp
---

## 説明
`998244353` 上の多項式と形式的冪級数を扱う。`poly` には定数項から次数の昇順に係数を格納する。

## できること
計算量の $N$ は入力のうち最も長い係数列の長さを表す。積 $fg$ では $n$ を `f.size()`、$m$ を `g.size()` とする。
NTT の変換長は $2^{23}$ 以下の2冪である。NTT を使う場合、通常の積では $n+m-1$、`middle_product` では $m$ がこの上限に収まる必要がある。

- `poly(vector<mint> a)`
  係数列から多項式を作る。$O(N)$
- `poly operator+(const poly& g)`
  和を返す。$O(N)$
- `poly operator-(const poly& g)`
  差を返す。$O(N)$
- `poly operator*(const poly& g)`
  積を返す。$O(N\log N)$
- `f += c`, `f -= c`
  定数項に `mint` 型の `c` を加減する。$O(1)$
- `f + c`, `f - c`
  定数項に `mint` 型の `c` を加減した多項式を返す。$O(N)$
- `f *= c`, `f * c`, `c * f`
  各係数を `mint` 型の `c` 倍する。$O(N)$
- `-f`
  各係数の符号を反転した多項式を返す。$O(N)$
- `cut(int len)`
  係数数が `len` を超えるとき高次を削る（自身を変更）。一時オブジェクトにも連結できる。$O(N)$
- `poly pre(int len) const`
  下位 `len` 項を返す。足りない係数は 0 で埋める。$O(\mathrm{len})$
- `poly middle_product(poly f, const poly& g)`
  $1\le n\le m$ とする。積 $fg$ の $n-1$ 次から $m-1$ 次までの係数を次数の昇順に返す。時間 $O(m\log m)$、追加領域 $O(m)$
- `poly diff()`
  微分を返す。$O(N)$
- `poly integral()`
  定数項を0として積分した多項式を返す。$O(N)$
- `mint eval(mint x)`
  $x$ での値を返す。$O(N)$
- `pair<poly, poly> divmod(const poly& g) const`
  非零多項式 `g` で割った商と剰余を返す。剰余の末尾の零は除く。$O(N\log N)$
- `poly mod(const poly& g) const`
  `divmod(g)` の剰余だけを返す。$O(N\log N)$
- `bool mod_sqrt(mint a, mint& x)`
  係数 `a` の平方根があれば `x` に格納して `true` を、なければ `false` を返す。$O(1)$

### 精度を指定する演算
引数 `deg` に精度 $D$ を指定すると、結果の $0$ 次から $D-1$ 次までの係数を求める。省略時（`deg = -1`）は入力の係数列の長さを使う。追加領域は $O(D)$。

| 演算 | 結果と入力条件 | 時間計算量 |
| --- | --- | --- |
| `inv(deg)` | 逆数。定数項は非零 | $O(D\log D)$ |
| `log(deg)` | 対数。定数項は $1$ | $O(D\log D)$ |
| `exp(deg)` | 指数。定数項は $0$（空の入力も可） | $O(D\log D)$ |
| `pow(k, deg)` | 非負整数 $k$ 乗（`k` は `long long`） | $O(D\log D+\log k)$ |
| `sqrt(deg)` | 平方根。先頭の非零項が奇数次か、その係数が平方非剰余なら空多項式を返す | $O(N+D\log D)$ |

## 使い方
`poly` の `log`、`exp`、`pow`、`sqrt` を使うときは、`nth_term` などを通じて `poly` を読み込んでいても `fps/core/ntt.cpp` を include する。

```cpp
poly f(vector<mint>{1, -1});
poly g = f.inv(101);  // 1 + x + ... + x^100
```

### 商の求め方
多項式の商は `f.divmod(g).first`、形式的冪級数の商の下位 $d$ 項は `(f.pre(d) * g.inv(d)).pre(d)` で求める。後者では `g` の定数項が非零である必要がある。

```cpp
poly f(vector<mint>{1, 2, 3, 4}), g(vector<mint>{1, 1});
poly q = f.divmod(g).first;             // {3, -1, 4}
poly h = (f.pre(4) * g.inv(4)).pre(4);  // {1, 1, 2, 2}
```

## 実装上の補足
NTT の変換長上限（$2^{23}$）により、通常は `inv`・`exp`・`sqrt` が $D\le 2^{23}$、`log`・`pow` が $D\le 2^{22}$ 程度まで扱える。
非零項数が少ない疎な入力では、`inv`・`exp`・`pow` は NTT を使わない漸化式に切り替え、$O(D)$（`pow` は $O(D+\log k)$）で計算する。
