---
title: 任意MOD畳み込み(3 NTT + Garner)
documentation_of: //fps/core/fft.cpp
---

## 説明
指定した `MOD` で形式的冪級数に対する操作を行う。

## できること
$N$ を入力の係数数の最大値、$D$ を `deg` で指定する係数数とする。
長さ $n,m$ の列を NTT で掛けるには $n+m-1\le 2^{24}$ が必要で、各演算の途中で求める積にもこの条件がかかる。精度を指定する演算では $D\le 2^{23}$ ならすべての積が収まる。

- `vector<unsigned int> ArbitraryConvolution::convolution_mod(const vector<unsigned int>& a, const vector<unsigned int>& b)`
  各係数を $[0,\mathrm{MOD})$ の剰余で渡すと、`MOD` 上の畳み込みを返す。どちらかが空なら空配列を返す。$O(N\log N)$
- `f * g`, `f *= g`
  多項式の積を求める。$O(N\log N)$
- `poly pre(int deg) const`
  下位 $D$ 項を返す。不足する係数は $0$ で埋める。$O(D)$
- `poly rev(int deg = -1) const`
  係数列を $D$ 項に切り詰めるか $0$ で埋めてから、逆順に並べる。$O(D)$
- `poly diff() const`
  導関数を返す。$O(N)$
- `poly integral() const`
  定数項を $0$ とした原始関数を返す。`MOD` は素数である必要がある。 $O(N)$
- `poly inv(int deg = -1) const`
  $fg\equiv 1\pmod{x^D}$ を満たす $g$ を返す。定数項は `MOD` と互いに素とする。合成数 mod でも使える。$O(D\log D)$
- `pair<poly, poly> divmod(const poly& g) const`
  $f=gq+r$ を満たす商 $q$ と剰余 $r$ を返す。除数は零多項式以外とし、その最高次係数は `MOD` と互いに素とする。$O(N\log N)$
- `poly mod(const poly& g) const`
  `divmod(g)` と同じ条件で剰余を返す。$O(N\log N)$
- `poly log(int deg = -1) const`
  素数 mod で $\log f$ の下位 $D$ 項を返す。定数項は $1$。$O(D\log D)$
- `poly exp(int deg = -1) const`
  素数 mod で $\exp f$ の下位 $D$ 項を返す。定数項は $0$。$O(D\log D)$
- `poly pow(long long k, int deg = -1) const`
  非負整数 $k$ に対して $f^k$ を返す。合成数 mod でも使える。$0^0 = 1$ とする。$O(D\log D\log k)$

## 使い方
$1\le\mathrm{MOD}\le 2^{31}$ の整数定数 `MOD` を定義してから `fps/core/fft.cpp` を読み込む。`poly` の係数は定数項から順に渡す。負の係数もそのまま代入できる。例えば $\mathrm{MOD}=10^9+7$ で $(1-x-x^2)^{-1}$ の下位 $6$ 項を求めるには次のように書く。

```cpp
poly f(vector<mint>{1, -1, -1});
auto g = f.inv(6);  // {1, 1, 2, 3, 5, 8}
```

精度 $0$ の結果は空配列となる。このときも `inv`・`log`・`exp` の定数項の条件は同じ。
整数値を保った畳み込みには `math/convolution/integer_convolution.cpp` を使う。

### 商の求め方
多項式の商は `f.divmod(g).first`、形式的冪級数の商の下位 $d$ 項は `(f.pre(d) * g.inv(d)).pre(d)` で求める。後者では `g` の定数項が `MOD` と互いに素である必要がある。

```cpp
poly f(vector<mint>{1, 2, 3, 4}), g(vector<mint>{1, 1});
poly q = f.divmod(g).first;             // {3, -1, 4}
poly h = (f.pre(4) * g.inv(4)).pre(4);  // {1, 1, 2, 2}
```

## 実装上の補足
短い方が $128$ 項以下なら直接掛ける。それ以外は原始根 $3$ の素数 $167772161,469762049,1224736769$ で NTT を行い、Garner で復元する。
`MOD` 以上の値を含む入力を NTT で掛ける場合は、整数としての各出力係数が上の $3$ 素数の積未満である必要がある。
定数以外の多項式で割って $s$ 項の商を求めるときは内部で長さ $2s-1$ の積を使い、剰余の計算では除数と商を掛ける。
