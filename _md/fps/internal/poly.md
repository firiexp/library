---
title: 多項式の基本演算
documentation_of: //fps/internal/poly.cpp
---

## 説明
素数 mod $998244353$ で多項式の四則演算と形式的冪級数の逆数を扱う。
`nth_term` や `sparse_matrix_pow_apply` もこの `poly` を使う。

## できること
$n,m$ を多項式 `f`, `g` の係数列の長さ、$N=\max(n,m)$ とする。NTT を使う演算では変換長の上限 $2^{23}$ に収まる必要がある。

- `f * g`
  積を返す。NTT を使う場合は $n+m-2\le 2^{23}$ とする。$O(N\log N)$
- `middle_product(f, g)`
  $1\le n\le m$ のとき、積の $n-1$ 次から $m-1$ 次までの係数を次数の昇順に返す。NTT を使う場合は $m\le 2^{23}$ とする。$O(m\log m)$
- `f.divmod(g)`
  非零多項式 `g` で割った商と剰余を返す。$O(N\log N)$
- `f.inv(int deg = -1)`
  出力長 $D$ を `deg`（省略時は $n$）とし、定数項が非零の `f` の逆数を下位 $D$ 項まで返す。$D\le 2^{23}$ とする。$O(D\log D)$

## 使い方
定数項から次数の昇順に係数を渡す。
`log`、`exp`、`pow`、`sqrt` も使う場合は `fps/core/ntt.cpp` を include する。

```cpp
poly f(vector<mint>{1, -1});
poly g = f.inv(101);
```

## 実装上の補足
積には入力サイズに応じて筆算と NTT を使い分ける。
