---
title: 数字列の条件を表す有限オートマトン
documentation_of: //dp/digit_dfa.cpp
---

## 説明
数字 `0` から `9` までの列に対し、指定した条件を満たす列だけを受理する `DFA<10>` を作る。

## できること
剰余を指定する場合は $m>0$、$0 \le r < m$ とする。

- `DFA<10> digit_value_mod(int m, int r = 0)` : 整数値を $m$ で割った余りが $r$ となる列を受理する。$m$ 状態、構築 $O(m)$
- `DFA<10> digit_sum_mod(int m, int r = 0)` : 桁和を $m$ で割った余りが $r$ となる列を受理する。$m$ 状態、構築 $O(m)$
- `DFA<10> digit_sum_exact(int k)` : 桁和が $k$ の列を受理する。`0 <= k < INT_MAX` とする。$k+1$ 状態、構築 $O(k)$
- `DFA<10> no_equal_adjacent()` : 隣り合う数字がすべて異なる列を受理する。11 状態、構築 $O(1)$
- `DFA<10> required_digits(int mask)` : `mask` で指定した数字をすべて含む列を受理する。`0 <= mask < 1024` とし、第 $d$ ビットで数字 $d$ を指定する。指定した数字が $K$ 種類なら $2^K$ 状態、構築 $O(2^K)$

## 使い方
`intersect(a, b)` で複数の条件を合成するときは `string/automaton/dfa.cpp` も include する。

```cpp
auto a = intersect(digit_value_mod(7), required_digits((1 << 0) | (1 << 3)));
```

与えた数字は先頭の $0$ も含めてすべて読む。数値の正規表記は桁 DP 側で扱う。
空列の値と桁和は 0 とする。空列に隣接違反はなく、指定数字を含む条件は `mask == 0` のときだけ満たす。
