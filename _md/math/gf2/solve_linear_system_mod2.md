---
title: mod 2の連立一次方程式(基底・特殊解)
documentation_of: //math/gf2/solve_linear_system_mod2.cpp
---

## 説明
mod 2 の連立一次方程式 $Ax=b$ の特殊解と、同次方程式 $Av=0$ の解空間の基底を求める。

## できること
$A$ は $N$ 行 $M$ 列で、階数を $r$ とする。1 行を格納するワード数を $W=\lceil M/64\rceil$ とする。

- `optional<LinearSystemSolutionMod2> solve_linear_system_mod2(vector<DynamicBitset> a, DynamicBitset b, int variables = -1, bool build_basis = true)`
  特殊解と基底を返す。解がなければ `nullopt`。`build_basis = false` なら基底を作らず、`basis` は空になる。$O(N + NM + (Nr + M)W)$（`build_basis = false` なら $O(N + NM + (Nr + 1)W)$）
- `LinearSystemSolutionMod2::rank`
  係数行列の階数
- `LinearSystemSolutionMod2::particular`
  自由変数をすべて 0 にした $Ax=b$ の特殊解（長さ $M$ の `DynamicBitset`）
- `LinearSystemSolutionMod2::basis`
  $Av=0$ の解空間の基底（長さ $M$ の `DynamicBitset` が $M-r$ 本）。自由変数を列番号の小さい順に 1 つずつ選び、選んだ変数を 1、ほかの自由変数を 0 にした解を並べる

## 使い方
`a` は長さ $M$ の `DynamicBitset` を $N$ 個持つ配列、`b` は長さ $N$ の `DynamicBitset` とする。第 $i$ 行・第 $j$ 列の係数は `a[i].test(j)` に対応する。
すべての解は `particular` に `basis` の部分集合を XOR して表せる。

特殊解だけ必要なら `solve_linear_system_mod2(a, b, -1, false)` とする（この場合、一意解かどうかは `rank` と変数数の一致で判定する）。
`a` が空のときだけ、変数数 $M$ を `variables` で指定する（省略時は 0）。

```cpp
vector<DynamicBitset> a(1, DynamicBitset(2));
a[0].set(0);
a[0].set(1);
DynamicBitset b(1, true);
auto solution = solve_linear_system_mod2(a, b);
```

この例は $x_0+x_1=1\pmod 2$ を解く。

## 実装上の補足
Four Russians 法で 2、4、8 列のいずれかをまとめて消去する。右辺は係数行列と分けて持つ。

特殊解だけを求めるときと基底が 32 本以下のときは後退代入を使う。基底が多いときはピボット列を右から順に消去し、自由変数の列を 64 列ずつ読んで基底を作る。
