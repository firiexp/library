---
title: modと底を固定した離散対数
documentation_of: //math/modular_equation/discrete_logarithm_table.cpp
---

## 説明
底 $x$ と mod $m$ を固定し、複数の $y$ に対して $x^e\equiv y\pmod m$ を満たす最小の非負整数 $e$ を求める。$x$ と $m$ が互いに素でなくても使える。

## できること
$r$ を $m$ の約数のうち $x$ と互いに素な最大のもの、baby-step 幅 $B$は、正の値 $b$ を指定すると $B=\min(b,r)$、省略すると $B=\lfloor\sqrt r\rfloor+1$ とする。

- `DiscreteLogarithmTable(ll x, ll mod, ll baby_steps = 0)`
  底 `x` と mod `mod`（$m \ge 1$）を固定して表を作る。前処理は期待時間 $O(B+\log m)$、領域 $O(B+\log m)$。
- `ll log(ll y) const`
  最小の非負整数 $e$ を返す。解がなければ `-1`。期待時間 $O(\lceil r/B\rceil)$、追加領域 $O(1)$。

## 使い方
```cpp
DiscreteLogarithmTable table(2, 7);
ll a = table.log(4);  // 2
ll b = table.log(3);  // -1
```

クエリが $Q$ 回ある場合は、第3引数 `baby_steps` をメモリに収まる範囲で $\sqrt{rQ}$ に近づけると、前処理とクエリの合計時間を抑えられる。

## 実装上の補足
前処理では $m$ を $x$ との最大公約数で順に割り、$r$ に達するまでの冪も表に保存する。周期が $B$ 以下なら、各クエリは1回の表引きで終わる。
