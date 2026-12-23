---
title: 等比数列上の多点評価
documentation_of: //fps/evaluation/multipoint_evaluation_geometric.cpp
---

## 説明
多項式 $f$ を等比数列 $a,ar,\ldots,ar^{M-1}$ 上で評価する。

## できること
$N$ を `f.size()`、$M$ を `m`、$K=\min(N,M)$ とする。

- `vector<mint> multipoint_evaluation_geometric(const poly& f, mint a, mint r, int m)`
  $M \ge 0$ とし、$f(ar^i)$ を $i=0,\ldots,M-1$ の順に返す。$a=0$ なら時間 $O(M)$、$r\in\{0,1,-1\}$ なら時間 $O(N+M)$ で作業領域 $O(1)$。それ以外は $K\leq 2^{22}$ が必要で、時間 $O((N+M)\log K)$、作業領域 $O(K)$

## 使い方
mod $998244353$ の `poly` と初項 `a`、公比 `r`、評価点数 `m` を渡す。
$r=0$ のときも最初の評価点は $a$ とする。

```cpp
poly f(vector<mint>{1, 2, 3});
auto values = multipoint_evaluation_geometric(f, mint(2), mint(3), 3);
```

返り値は `f(2), f(6), f(18)`。

## 実装上の補足
Chirp Z 変換で係数列と評価点列の長い方を分割し、各区間に共通する NTT の結果を再利用する。
変換長を短くできるときは循環畳み込みで折り返す項を別の畳み込みで補正する。
