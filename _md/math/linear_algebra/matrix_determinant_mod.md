---
title: 任意 mod の行列式
documentation_of: //math/linear_algebra/matrix_determinant_mod.cpp
---

## 説明
正方行列の行列式を指定した法で割った余りを求める。逆元を使わないため、法が合成数でも計算できる。

## できること
正方行列 `A` の次数を $N$、法を $m$ とする。$N$ は `INT_MAX` 以下、$m$ は $1$ 以上 `INT_MAX` 以下とする。
空行列では $1$ を $m$ で割った余りを返す。$m=1$ なら常に $0$ を返す。

- `ll matrix_determinant_mod(vector<vector<ll>> A, int mod)`
  行列式を `[0, mod)` に正規化して返す。各要素には `long long` の全範囲を使える。時間 $O(N^3+N^2\log m)$、領域 $O(N^2)$
- `Mint matrix_determinant_mod(const vector<vector<Mint>>& A)`
  `modint` 行列の行列式を同じ型で返す。`Mint` には `get_mod()`、`value()`、整数からの構築を使う。逆元や除算は不要。時間 $O(N^3+N^2\log m)$、領域 $O(N^2)$

## 使い方
整数行列では法を第2引数に渡す。行列が不要になったら、`matrix_determinant_mod(std::move(A), mod)` とするとコピーを省ける。
`modint` 行列では `matrix_determinant_mod(A)` とする。法は `Mint::get_mod()` から取得する。
実行時に法を設定する場合は、行列を作る前に `Mint::set_mod(mod)` を呼ぶ。

素数 mod では $O(N^3)$ の `math/linear_algebra/matrix_determinant.cpp` も使える。

## 例
`Mint` を `modint<6>` とした場合も、そのまま計算できる。

```cpp
using Mint = modint<6>;
vector<vector<Mint>> A = { {2, 1}, {3, 2} };
Mint det = matrix_determinant_mod(A);
Mint doubled = det * 2;
```

`det` は1、`doubled` は2になる。

## 実装上の補足
ピボット $p$ で下の行の要素 $x$ を割り切れる場合は、下の行からピボット行の $x/p$ 倍を引く。
割り切れないときは拡張ユークリッド互除法で $up+vx=g=\gcd(p,x)$ となる $u,v$ を求める。ピボット行と下の行を並べた行列に、次の行列を左から掛ける。

$$
\begin{pmatrix} u & v \\ -x/g & p/g \end{pmatrix}
$$

この行列の行列式は $1$ で、対象の列の $p,x$ は $g,0$ になる。ピボットが変わるたびに値は半分以下になるため、この変換は1列あたり $O(\log m)$ 回で済む。
行の加減算では中間値が `long long` に収まる回数だけ剰余計算をまとめる。
