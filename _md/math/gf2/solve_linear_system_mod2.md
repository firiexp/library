---
title: mod 2の連立一次方程式(基底・特殊解)
documentation_of: //math/gf2/solve_linear_system_mod2.cpp
---

## 説明
mod 2 の連立一次方程式 $Ax=b$ の特殊解と、同次方程式 $Av=0$ の解空間の基底を求める。

## できること
$A$ を $N$ 行 $M$ 列の行列とする。

- `optional<LinearSystemSolutionMod2> solve_linear_system_mod2(vector<DynamicBitset> a, DynamicBitset b, int variables = -1, bool build_basis = true)`
  特殊解と基底を返す。解がなければ `nullopt`。`build_basis = false` とすると `basis` を作らず空にする。$O(NM + (N\min(N, M) + M)\lceil M/64\rceil)$（`build_basis = false` なら $O(NM + N\min(N, M)\lceil M/64\rceil)$）
- `LinearSystemSolutionMod2::rank`
  係数行列の階数
- `LinearSystemSolutionMod2::particular`
  $Ax=b$ の特殊解（長さ $M$ の `DynamicBitset`）
- `LinearSystemSolutionMod2::basis`
  $Av=0$ の解空間の基底（長さ $M$ の `DynamicBitset` が $M-\mathrm{rank}$ 本）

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
十分に大きい行列では、拡大係数行列 $[A \mid b]$ に対して Four Russians 法で複数のピボット列をまとめて消去する。小さい行列では 1 列ずつ Gauss-Jordan 法で消去する。
