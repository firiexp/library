---
title: 連立一次方程式の分解再利用
documentation_of: //math/linear_algebra/linear_system_decomposition.cpp
---

## 説明
体上の行列 $A$ に対し、右辺だけが異なる連立一次方程式 $Ax=b$ を繰り返し解く。
前進消去で行交換と消去係数を記録し、各右辺に対して前進代入と後退代入を行う。長方形の行列や階数が不足した行列にも使える。

## できること
$H$ 行 $W$ 列の行列で階数を $R$ とする。`modint` を使う場合は素数を mod とする。

- `LinearSystemDecomposition(a, variables = -1, bool build_basis = true)`
  係数行列を分解する。`build_basis = true` なら零空間の基底も作る。$O(HW(R+1)+W^2)$（`build_basis = false` なら $O(HW(R+1))$）
- `int rank() const`
  係数行列の階数を返す。$O(1)$
- `const vector<vector<T>>& basis() const`
  零空間の基底 $W-R$ 本を参照で返す。`build_basis = false` で構築した場合は空。$O(1)$
- `optional<vector<T>> solve(vector<T> b) const`
  長さ $H$ の右辺に対し、自由変数を 0 にした特解を返す。解がなければ `nullopt`。$O(H(R+1)+W)$

保持する領域は $O(H(R+1)+W^2)$（`build_basis = false` なら $O(H(R+1))$）。

## 使い方
```cpp
vector<vector<mint>> a{ {1, 2, 3}, {0, 1, 1}};
LinearSystemDecomposition system(a);
for (const auto &b : right_hand_sides) {
    auto x = system.solve(b);
    if (!x) continue;
    const auto &basis = system.basis();
}
```

すべての解は特解に基底の任意の線形結合を加えて得られる。
特解だけが必要なら `LinearSystemDecomposition system(a, -1, false)` とすると基底を生成しない。
制約式が0本で変数がある場合は `LinearSystemDecomposition<T>({}, W)` のように変数の数と型を指定する。
