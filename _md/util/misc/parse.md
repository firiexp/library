---
title: 式パーサ(Parse)
documentation_of: //util/misc/parse.cpp
---

## 説明
十進整数、括弧、四則演算、単項符号からなる式を再帰下降で評価する。

## できること
式の長さを $N$ とする。

- `long long parse_expression(string_view s)`
  式 `s` を評価した値を返す。$O(N)$

## 使い方
空白を含まない有効な式を渡す。整数や括弧の前には単項の `+`・`-` を続けて書け、整数除算は 0 に向かって丸める。

```cpp
long long a = parse_expression("-2*(3+4)");       // -14
long long b = parse_expression("3000000000--5");  // 3000000005
```
