---
title: 定数項が 1 の形式的冪級数の逆数
documentation_of: //fps/internal/series_inverse.cpp
---

## 説明
組合せ数の列挙に使う内部実装。定数項が $1$ の形式的冪級数 $F$ について、$1/F$ の先頭 $n$ 項を求める。

## できること
- `void series_recurrence_detail::inverse(mint* y, int n, Coefficients coefficients)`
  `y[0]` から `y[n - 1]` に係数を書き込む。$1\le n\le 2^b$ とする。$b$ は `NTT::max_base`。`coefficients` の実行時間を除いて時間 $O(n\log n)$、作業領域 $O(n)$

## 使い方
`coefficients(out, l, r)` は $l\le i<r$ の各 $i$ について、$F$ の $i$ 次の係数を `out[i - l]` に書く。初期値は `0` なので、非零項だけを書けばよい。呼び出しは $O(\log n)$ 回、指定する区間の長さの合計は $O(n)$。

## 実装上の補足
Newton 法で正しい係数の個数を倍にする。最後に必要な項が少ない場合は、既知の範囲の積を巡回畳み込みで求め、残りの積には短い NTT を使う。
