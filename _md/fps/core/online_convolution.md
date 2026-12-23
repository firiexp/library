---
title: オンライン畳み込み
documentation_of: //fps/core/online_convolution.cpp
---

## 説明
2つの数列の畳み込みを mod $998244353$ で次数順に求める。返り値を次の入力に使えるので、畳み込みを含む漸化式を計算できる。

## できること
$N$ を `next` の呼び出し回数、$M$ を既知の係数列 `b` の長さとする。

- `OnlineConvolution conv`
  2列を逐次入力する畳み込みを初期化する。$O(1)$
- `mint OnlineConvolution::next(mint a, mint b)`
  $a_k, b_k$ を追加して $c_k = \sum_{j=0}^k a_j b_{k-j}$ を返す。$N \le 2^{24}$ とする。合計時間 $O(N \log^2 N)$、領域 $O(N)$
- `SemiOnlineConvolution conv(b)`
  `vector<mint> b` を既知の係数列として使う。$j \ge M$ では $b_j = 0$ とする。$O(M)$
- `mint SemiOnlineConvolution::next(mint a)`
  $a_k$ を追加して $c_k$ を返す。$M > 4194305$ のときは $N \le 2^{23}$ とする。合計時間は $M \le 32$ なら $O(N)$、それ以外は $O(N \log^2 \min(N,M))$。領域 $O(M)$

## 使い方
Catalan 数は $C_0 = 1$ と $C_{k+1} = \sum_{j=0}^k C_j C_{k-j}$ で求まる。両方の入力に $C_k$ を渡すと、返り値が $C_{k+1}$ になる。

```cpp
OnlineConvolution conv;
mint c = 1;
for (int i = 0; i < 5; ++i) {
    c = conv.next(c, c);  // 1, 2, 5, 14, 42
}
```

## 実装上の補足
巡回畳み込みで各区間の後半を求め、確定済みの係数と順変換の結果を再利用する。
`SemiOnlineConvolution` では既知の列の長さに合わせて入力の保存範囲を制限する。
