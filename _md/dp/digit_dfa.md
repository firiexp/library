---
title: 数字列の条件を表す有限オートマトン
documentation_of: //dp/digit_dfa.cpp
---

## 説明
数字 `0` から `9` までの列に対し、指定した条件を満たす列だけを受理する `DFA<10>` を作る。

## できること
文字種数を $W=10$ とする。剰余を指定する場合は $m>0$、$0 \le r < m$ とする。

- `DFA<10> digit_value_mod(int m, int r = 0)` は整数値を $m$ で割った余りが $r$ となる列を受理する。$m$ 状態、構築 $O(Wm)$
- `DFA<10> digit_sum_mod(int m, int r = 0)` は桁和を $m$ で割った余りが $r$ となる列を受理する。$m$ 状態、構築 $O(Wm)$
- `DFA<10> digit_sum_exact(int k)` は桁和が $k$ の列を受理する。`0 <= k < INT_MAX` とする。$k+1$ 状態、構築 $O(Wk)$
- `DFA<10> no_equal_adjacent()` は隣り合う数字がすべて異なる列を受理する。$W+1$ 状態、構築 $O(W^2)$
- `DFA<10> required_digits(int mask)` は `mask` で指定した数字をすべて含む列を受理する。$0 \le \mathrm{mask}<2^W$ とし、第 $d$ ビットで数字 $d$ を指定する。指定した数字が $K$ 種類なら $2^K$ 状態、構築 $O(W2^K)$

## 使い方
`intersect(a, b)` で複数の条件を合成できる。

```cpp
auto a = intersect(digit_value_mod(7), required_digits((1 << 0) | (1 << 3)));
```

与えた数字は先頭の $0$ も含めてすべて読む。数値の正規表記は桁 DP 側で扱う。
空列の値と桁和は 0 とする。空列に隣接違反はなく、指定数字を含む条件は `mask == 0` のときだけ満たす。
