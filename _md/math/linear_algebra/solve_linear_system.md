---
title: 連立一次方程式の解空間
documentation_of: //math/linear_algebra/solve_linear_system.cpp
---

## 説明
$Ax=b$ を満たす解を1つと、そこからすべての解を表すためのベクトル列を求める。modint を使う場合は素数を mod とする。

## できること
- `optional<LinearSystemSolution<T>> solve_linear_system(A, b, int variables = -1, bool build_basis = true)`
  $Ax=b$ の特解と零空間の基底を返す。解がなければ `nullopt`。$N$ 行 $M$ 列に対し $O(NM\min(N,M)+M^2)$（`build_basis = false` なら $O(NM\min(N,M))$）
- `LinearSystemSolution<T>::rank`
  係数行列 `A` の階数
- `LinearSystemSolution<T>::particular`
  $Ax=b$ を満たす長さ $M$ の特解（自由変数を 0 にしたもの）
- `LinearSystemSolution<T>::basis`
  $Av=0$ の基底となる長さ $M$ のベクトル $M-\mathrm{rank}$ 本。`build_basis = false` のときは空

## 使い方
`A` は `vector<vector<T>>`、`b` は行数と同じ長さの `vector<T>` で渡す。
同じ係数行列で右辺だけを変えて繰り返し解く場合は `LinearSystemDecomposition` を使う。
`auto sol = solve_linear_system(A, b);` で解が得られたとき、全解は `sol->particular` に `sol->basis` の任意の線形結合を加えたものになり、一意解では `basis` が空になる。

特解だけが必要なら `solve_linear_system(A, b, -1, false)` とすると基底を生成しない。
行数が 0 で変数数が正なら第 3 引数 `variables` を指定する。空の初期化リストを渡す場合は `solve_linear_system<T>({}, {})` のように型を明示する。

## 例
mod 5 で $x+y=3$ を解くと、`particular = {3, 0}`、`basis = { {4, 1} }` になる。
すべての解は $(x,y)=(3,0)+t(4,1) \pmod 5$ と表せる。
例えば $t=1$ なら $(2,1)$、$t=3$ なら $(0,3)$ が得られる。

```cpp
vector<vector<modint<5>>> A = { {1, 1} };
vector<modint<5>> b = {3};
auto sol = solve_linear_system(A, b);
// sol->rank == 1, sol->particular == {3, 0}, sol->basis == { {4, 1} }
```
