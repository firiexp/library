---
title: 微分方程式からの係数の列挙
documentation_of: //fps/internal/series_recurrence.cpp
---

## 説明
符号付き第一種 Stirling 数とベル数の列挙に使う内部実装。$D=x\frac{d}{dx}$ とし、$Y(0)=1$ を満たす形式的冪級数 $Y$ の先頭 $n$ 項を求める。

## できること
法を素数 $p$ とし、$1\le n\le \min(p,2^{23})$ とする。`y` と `a` は長さ $n$ の配列とする。

- `void series_recurrence_detail::inverses(mint* y, int n)`
  $1\le i<n$ について `y[i]` に $1/i$ を書き込む。$O(n)$
- `void series_recurrence_detail::solve<Weighted>(mint* y, const mint* a, int n, int k = 0)`
  `a` を係数列とする $A$ に対し、`Weighted = false` なら $DY=AY$、`true` なら $DY=A(D+k)Y$ を解いて `y` に書き込む。$A(0)=0$ とし、`true` では $1\le k\le p-n$ とする。既定の法では時間 $O(n\log n)$、作業領域 $O(n)$

## 使い方
`solve` の前に `inverses(y, n)` で `y` を初期化する。法を変更して必要な長さの NTT が使えない場合は、漸化式を直接計算する。時間は $O(n^2)$。

## 実装上の補足
係数列を一定個数のブロックに分け、先頭のブロックを再帰的に求める。既知のブロックからの寄与は変換結果を再利用して足し合わせる。先頭のブロックとその逆数を使い、同じブロック内の項からの寄与を求める。
