---
title: mod 2の逆行列
documentation_of: //math/gf2/inverse_matrix_mod2.cpp
---

## 説明
mod 2 の正方行列の逆行列を求める。

## できること
- `vector<DynamicBitset> inverse_matrix_mod2(vector<DynamicBitset> a)`
  $N$ 行 $N$ 列の行列 `a` の逆行列を返す。存在しなければ空行列を返す。時間 $O(N^2\lceil N/64\rceil)$、領域 $O(N\lceil N/64\rceil)$

## 使い方
各行を長さ $N$ の `DynamicBitset` で表す。第 $i$ 行・第 $j$ 列の値は `a[i].test(j)` に対応する。
入力を残す場合はそのまま渡し、不要なら `std::move(a)` で渡せる。

```cpp
vector<DynamicBitset> a(2, DynamicBitset(2));
a[0].set(0);
a[0].set(1);
a[1].set(1);
auto inverse = inverse_matrix_mod2(a);
bool value = inverse[0].test(1);
```

## 実装上の補足
行数と密度に応じて、1 列ずつの掃き出しと Four Russians 法を使い分ける。
1 列ずつ掃き出す場合は、拡大行列を連続した領域に置く。
Four Russians 法では零行と零列の有無を先に調べ、最大 8 列ずつ掃き出す。
