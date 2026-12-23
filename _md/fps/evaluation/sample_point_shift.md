---
title: 標本点シフト(Sample Point Shift)
documentation_of: //fps/evaluation/sample_point_shift.cpp
---

## 説明
次数 $N$ 未満の多項式の値 $f(0),\ldots,f(N-1)$ から、連続する $m$ 点での値 $f(c),\ldots,f(c+m-1)$ を求める。

## できること
$N$ を `ys.size()`、$P=998244353$、$B=2^{22}$ とする。計算は mod $P$ で行う。
評価点を $P$ で割った余りが $N$ 未満なら既知点、それ以外は未知点とする。

- `vector<mint> sample_point_shift(const vector<mint>& ys, mint c, int m = -1)`
  $N\leq P$ とする。`ys[i] = f(i)` として $f(c+i)$ を $i=0,\ldots,m-1$ の順に返す。`m = -1` なら $m=N$ とし、`m < -1` なら空列を返す。`ys` が空なら各点の値を $0$ とする。出力の準備と既知点の転記に $O(m)$、未知点が連続する長さ $u$ の区間ごとに $K=\min(N,u)$ として時間 $O((N+u)\log K)$（$K>B$ なら $O((Nu/B)\log B)$）、共有の逆階乗表を除く作業領域 $O(\min(K,B))$

## 使い方
mod $P$ の `mint` で標本値と開始点 `c` を渡す。評価点が $P-1$ を超えると $0$ に戻る。

```cpp
vector<mint> ys = {1, 4, 9, 16};
auto shifted = sample_point_shift(ys, mint(2), 3);
```

この例では `shifted` に `{9, 16, 25}` が入る。

## 実装上の補足
標本が $16$ 個以下なら前進差分を使い、$16$ 個を超えて未知点が $2$ 点以下の区間では `sample_point_eval` を使う。
それ以外では Lagrange 補間の中間積を分割し、NTT の結果を再利用する。
標本数が $4096$ 以下なら、同じスレッド内で逆階乗表を共有する。
