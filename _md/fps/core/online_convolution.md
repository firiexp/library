---
title: オンライン畳み込み
documentation_of: //fps/core/online_convolution.cpp
---

## 説明
2つの数列の畳み込みを mod $998244353$ で次数順に求める。返り値を次の入力に使えるので、畳み込みを含む漸化式を計算できる。

## できること
$a$ の長さを $N$ 、$b$ の長さを $M$ とする。

- `OnlineConvolution conv`
  2列を逐次入力する畳み込みを初期化する。$O(1)$
- `mint OnlineConvolution::next(mint a, mint b)`
  $a_k, b_k$ を追加して $c_k = \sum_{j=0}^k a_j b_{k-j}$ を返す。$N$ 回で時間 $O(N \log^2 N)$、領域 $O(N)$
- `SemiOnlineConvolution conv(b)`
  `vector<mint> b` を既知の係数列として使う。$j \ge M$ では $b_j = 0$ とする。$O(M)$
- `mint SemiOnlineConvolution::next(mint a)`
  $a_k$ を追加して $c_k$ を返す。$N \le 2^{23}$。$N$ 回で時間 $O(N \log^2 N)$、領域 $O(M + N)$

## 使い方
Catalan 数は $C_0 = 1$ と $C_{k+1} = \sum_{j=0}^k C_j C_{k-j}$ で求まる。両方の入力に $C_k$ を渡すと、返り値が $C_{k+1}$ になる。

```cpp
OnlineConvolution conv;
mint c = 1;
for (int i = 0; i < 5; ++i) {
    c = conv.next(c, c);  // 1, 2, 5, 14, 42
}
```
