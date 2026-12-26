---
title: 多項式補間(Polynomial Interpolation)
documentation_of: //fps/evaluation/polynomial_interpolation.cpp
---

## 説明
与えた各点で指定した値をとる多項式を mod $998244353$ で復元する。

## できること
点数を $N$ とする。評価点 `xs[i]` は互いに異なり、`ys` の長さは $N$ と等しい必要がある。

- `poly polynomial_interpolation(const vector<mint>& xs, const vector<mint>& ys)`
  各点で `f(xs[i]) = ys[i]` を満たす次数 $N$ 未満の多項式を返す。返り値の係数は $N$ 個。$O(N\log^2 N)$
- `poly MultipointEvaluator::interpolate(const vector<mint>& ys) const`
  構築時の点列と `ys` から同じ形式で多項式を復元する。各回 $O(N\log^2 N)$

## 使い方
同じ点列で値だけを変える場合は `MultipointEvaluator evaluator(xs)` を作り、各値列を `evaluator.interpolate(ys)` に渡す。積の木と最初の補間で求めた各点の重みを再利用できる。同じ点列で多項式を評価するには `evaluator.eval(f)` を使う。
`eval` と `interpolate` は `const` でも内部のキャッシュを更新するため、同じインスタンスで並行して呼び出さない。

```cpp
vector<mint> xs = {0, 1, 2};
vector<mint> ys = {1, 6, 17};
poly f = polynomial_interpolation(xs, ys);  // {1, 2, 3}

MultipointEvaluator evaluator(xs);
poly g = evaluator.interpolate(ys);         // {1, 2, 3}
```

## 実装上の補足
積の木の各葉に最大 $16$ 点をまとめ、各点に対応する一次式で葉の多項式を割って補間多項式を求める。
大きな部分木では左右の補間多項式にそれぞれ反対側の部分木の多項式を掛ける。2つの積を周波数領域で足し、1回の逆 NTT で係数に戻す。
