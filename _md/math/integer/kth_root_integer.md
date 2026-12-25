---
title: 整数k乗根(K-th Root Integer)
documentation_of: //math/integer/kth_root_integer.cpp
---

## 説明
符号なし64ビット整数の $k$ 乗根を小数点以下切り捨てで求める。

## できること
- `ull kth_root_integer(ull a, ull k)`
  $k \ge 1$ に対し、$r^k \le a$ を満たす最大の整数 $r$ を返す。$O(1)$

## 使い方
```cpp
ull r = kth_root_integer(30, 3);  // 3
```

## 実装上の補足
$2 \le k \le 7$ では浮動小数点数で近似値を求め、整数の累乗で補正する。
$8 \le k < 64$ ではコンパイル時に作った累乗表を使う。
