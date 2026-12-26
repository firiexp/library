---
title: テトレーションの剰余
documentation_of: //math/modular_equation/tetration.cpp
---

## 説明
底 $a$、高さ $n$ のテトレーション $a \uparrow\uparrow n$ の剰余を求める。
$a \uparrow\uparrow 0=1$、$a \uparrow\uparrow (n+1)=a^{a \uparrow\uparrow n}$ と定め、$0^0=1$ とする。

## できること
`tetration` では $a,n \ge 0$、$M \ge 1$ とし、$x=a \uparrow\uparrow n$ とおく。

- `ll totient(ll n)`
  正の整数 $n$ に対してオイラーのφ関数 $\varphi(n)$ を返す。$n<2^{32}$ なら $O(\sqrt{n}/\log n)$、それ以外は $O(\sqrt{n})$
- `ll tetration(ll a, ll n, ll M)`
  $x \bmod M$ を返す。$O(\sqrt{M}+\log a)$
- `ull tetration(ll a, ll n, ll M, bool& large)`
  $x \ge M$ なら `large` に `true` を入れて $(x \bmod M)+M$ を返す。$x<M$ なら `false` を入れて $x$ を返す。$O(\sqrt{M}+\log a)$

## 使い方
余りだけが必要なときは引数を 3 つ渡す。元の値が $M$ 以上かどうかも調べるときは `large` を渡す。

```cpp
ll r = tetration(3, 3, 100);  // 87
bool large;
ull x = tetration(3, 3, 100, large);  // 187, large = true
```

## 実装上の補足
指数が 64 ビットの符号なし整数に収まらないときは、オイラーのφ関数を使って指数を縮める。
同じ法での計算を繰り返すときは、スレッドごとに保存したφ関数の値を再利用する。
