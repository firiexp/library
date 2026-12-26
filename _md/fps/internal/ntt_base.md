---
title: 998244353 上の NTT
documentation_of: //fps/internal/ntt_base.cpp
---

## 説明
`sample_point_shift` と `OnlineConvolution` が使う NTT の内部実装。法は $998244353$、変換長は $2^{23}$ 以下の 2 冪とする。
`ntt.transform(a, 0)` は順変換、`ntt_ifft(a)` は変換長で割る処理を含む逆変換を行う。
