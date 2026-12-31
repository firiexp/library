---
title: 連立一次方程式の分解再利用
documentation_of: //math/linear_algebra/linear_system_decomposition.cpp
---

## 説明
体上の行列 $A$ に対し、右辺だけが異なる連立一次方程式 $Ax=b$ を繰り返し解く。
前進消去で行交換と消去係数を記録し、各右辺に対して前進代入と後退代入を行う。長方形の行列や階数が不足した行列にも使える。

## できること
$H$ 行 $W$ 列の行列で階数を $R$ とする。`modint` を使う場合は法を素数とする。

- `LinearSystemDecomposition(a, variables = -1, bool build_basis = true)`
  係数行列を分解する。`build_basis = true` なら零空間の基底も作る。$O(HWR+HW+W^2)$（`build_basis = false` なら $O(HWR+HW)$）
- `int rank() const`
  係数行列の階数を返す。$O(1)$
- `const vector<vector<T>>& basis() const`
  零空間の基底 $W-R$ 本を参照で返す。`build_basis = false` で構築した場合は空。$O(1)$
- `optional<vector<T>> solve(vector<T> b) const`
  長さ $H$ の右辺に対し、自由変数を 0 にした特解を返す。解がなければ `nullopt`。時間 $O(HR+H+W)$、作業領域 $O(H+W)$

保持する領域は $O(HR+H+W^2)$（`build_basis = false` なら $O(HR+H)$）。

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
制約式が 0 本で変数がある場合は `LinearSystemDecomposition<T>({}, W)` のように変数の数と型を指定する。

## 実装上の補足
ピボット列ごとに、消去係数の列から両端の 0 を取り除いて保存する。
法が $2$ より大きい `modint` を使い、更新する区間の合計が長いときは、右辺の積和を符号なし 64 ビット整数にまとめてから剰余を求める。
