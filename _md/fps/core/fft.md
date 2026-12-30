---
title: 任意MOD畳み込み(3 NTT + Garner)
documentation_of: //fps/core/fft.cpp
---

## 説明
指定した `MOD` 上の畳み込みと多項式・形式的冪級数（`ArbitraryModPoly`）の演算を行う。積・逆数・除算・冪は合成数 mod でも使える。

## できること
$N$ を入力の係数列の最大長、$D$ を `deg` で指定する項数とする。以下の `mint` は `ArbitraryModPoly::mint` を表す。`deg = -1`（既定）では入力の係数列の長さを使い、`deg = 0` では空の係数列を返す。

- `vector<unsigned int> ArbitraryConvolution::convolution_mod(const vector<unsigned int>& a, const vector<unsigned int>& b)`
  畳み込みの各係数を `MOD` で割った余りを返す。どちらかが空なら空配列を返す。$O(N\log N)$
- `ArbitraryModPoly(int n)` / `ArbitraryModPoly(vector<mint> vv)` / `ArbitraryModPoly{c0, c1, ...}`
  長さ `n` の零多項式、係数列 `vv`（`vv[i]` が $x^i$ の係数）、または初期化子リストから多項式を作る。$O(N)$
- `begin()`, `end()`
  係数列のイテレータを返す。範囲 for 文や FastIO で直接扱える。$O(1)$
- `f + g`, `f - g`, `f += g`, `f -= g` / `f + c`, `f - c`, `f += c`, `f -= c`
  多項式の加減算を行う。定数 `c`（`mint`）との加減算では定数項だけを更新する。$O(N)$（`+= c`, `-= c` は $O(1)$）
- `f * g`, `f *= g`
  多項式の積を求める。$O(N\log N)$
- `f *= c`, `f * c`, `c * f`, `-f`
  各係数を定数 `c`（`mint`）倍する。単項 `-` は符号を反転する。$O(N)$
- `int size() const`
  係数列の長さを返す。$O(1)$
- `void shrink()`
  末尾の $0$ をすべて取り除く。$O(N)$
- `cut(int len)`
  下位 `len` 項だけを残す（短い場合は延長しない）。左辺値では自身を変更して参照を返し、右辺値では切り詰めた多項式を値で返す。$O(N)$
- `mint eval(mint x) const`
  $f(x)$ を返す。$O(N)$
- `ArbitraryModPoly pre(int deg) const`
  下位 $D$ 項を返す。不足する係数は $0$ で埋める。$O(D)$
- `ArbitraryModPoly rev(int deg = -1) const`
  係数列を $D$ 項に切り詰めるか $0$ で埋めてから逆順にする。$O(D)$
- `ArbitraryModPoly diff() const`
  導関数を返す。$O(N)$
- `ArbitraryModPoly integral() const`
  素数 mod で、定数項を $0$ とした原始関数を返す。係数列の長さは `MOD` 未満とする。$O(N)$
- `ArbitraryModPoly inv(int deg = -1) const`
  $fg \equiv 1 \pmod{x^D}$ を満たす $D$ 項の $g$ を返す。係数列は空でなく、定数項は `MOD` と互いに素とする。$O(D\log D)$
- `pair<ArbitraryModPoly, ArbitraryModPoly> divmod(const ArbitraryModPoly& g) const`
  $f = gq + r$ を満たす商 $q$ と剰余 $r$ を返す。除数 $g$ は非零とし、最高次係数は `MOD` と互いに素とする。$O(N\log N)$
- `f / g`, `f /= g`, `f % g`, `f %= g`, `f.mod(g)`
  非零多項式 `g` による商または剰余を求める。$O(N\log N)$
- `ArbitraryModPoly log(int deg = -1) const`
  素数 mod で $\log f$ の下位 $D$ 項を返す。$D \le \mathrm{MOD}$、係数列は空でなく定数項は $1$。$O(D\log D)$
- `ArbitraryModPoly exp(int deg = -1) const`
  素数 mod で $\exp f$ の下位 $D$ 項を返す。$D \le \mathrm{MOD}$、定数項は $0$（空の入力も可）。$O(D\log D)$
- `ArbitraryModPoly pow(long long k, int deg = -1) const`
  非負整数 $k$ に対し $f^k$ の下位 $D$ 項を返す。$0^0 = 1$ とする。素数 mod で $D \le \mathrm{MOD}$ なら $O(D\log D + \log k)$、一般には $O(D\log D\log k)$

## 使い方
$1 \le \mathrm{MOD} \le 2^{31}$ の整数定数 `MOD` を定義してから `fps/core/fft.cpp` を読み込む。係数型 `ArbitraryModPoly::mint` は `modint<MOD>` で、`ntt.cpp` の `poly` と同時に使える。

係数は定数項から順に渡す。負の係数もそのまま代入できる。例えば $\mathrm{MOD} = 10^9 + 7$ で $(1 - x - x^2)^{-1}$ の下位 $6$ 項を求めるには次のように書く。

```cpp
ArbitraryModPoly f(vector<ArbitraryModPoly::mint>{1, -1, -1});
auto g = f.inv(6);  // {1, 1, 2, 3, 5, 8}
```

整数値を保った畳み込みも使うには `math/convolution/integer_convolution.cpp` を別に読み込む。

### 商の求め方
多項式の商は `f / g`（商と剰余を同時に取るなら `f.divmod(g)`）、形式的冪級数の商の下位 $d$ 項は `(f.pre(d) * g.inv(d)).pre(d)` で求める。後者では `g` の定数項が `MOD` と互いに素である必要がある。

```cpp
ArbitraryModPoly f = {1, 2, 3, 4}, g = {1, 1};
ArbitraryModPoly q = f / g;             // {3, -1, 4}
ArbitraryModPoly h = (f.pre(4) * g.inv(4)).pre(4);  // {1, 1, 2, 2}
```

## 実装上の補足
積を求める $2$ つの係数列の長さを $n, m$ とする。出力長 $n + m - 1$ は `int` に収まる範囲とし、$\min(n, m) > 128$ なら $2^{24}$ 以下とする。

短い係数列の積は直接求める。長い係数列では $167772161, 469762049, 754974721$ のうち必要な素数だけを使って NTT を行い、Garner 法で係数を復元する。各列の最小値を引いて素数の個数を減らせる場合は、引いた分を区間和から補う。長い方の列を分割するときは、短い方の変換結果を再利用する。

`inv` と `exp` は短い係数列では直接漸化式、長い係数列では巡回畳み込みと順変換の再利用で求める（NTT 使用時は $D \le 2^{24}$）。
`pow` は先頭の零項をずらした後、係数と逆数が可逆なら $\log$・$\exp$（短入力は漸化式）を使い、そうでない場合や積が少ない場合は二分累乗を使う（二分累乗で NTT を使う場合は $D \le 2^{23}$）。
