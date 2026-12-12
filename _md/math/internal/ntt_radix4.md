---
title: NTT の基数 4 バタフライ
documentation_of: //math/internal/ntt_radix4.cpp
---

## 説明
`fps/core/ntt.cpp` と `math/convolution/integer_convolution.cpp` が NTT の順変換・逆変換に使う内部実装。

## 実装上の補足
AVX2 を使える x86-64 環境で、mod $M$ が $2^{30}$ 未満の奇数かつ変換長が 256 以上のとき、バタフライ演算を 8 個ずつ並列に計算する。条件を満たさない場合や並列化できない段はスカラ版を使う。
回転因子のみ Montgomery 表現に変換し、計算途中の係数は $[0, 2M)$ に保って最後の段で $[0, M)$ に戻す。
