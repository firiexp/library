---
title: 上下限付き桁DPの個数と総和
documentation_of: //dp/digit_dp.cpp
---

## 説明
非負整数の閉区間 $[L,R]$ で、十進表記を `DFA<10>` が受理する整数の個数と総和を求める。
上下限は文字列のまま扱える。

## できること
上限の桁数を $D$、DFA の状態数を $S$、上下限の入力文字数の合計を $C$ とする。
$L>R$ のときや該当する整数がないときは、個数と総和をともに 0 とする。

- `T digit_count<T>(lower, upper, a)`
  個数を返す。時間 $O(C+DS)$、作業領域 $O(S)$
- `pair<T, T> digit_count_sum<T>(lower, upper, a)`
  個数と総和を `{count, sum}` で返す。時間 $O(C+DS)$、作業領域 $O(S)$

## 使い方
`lower` と `upper` には空でない十進数字列を渡す。
先頭の余分な 0 は無視し、数値 0 は `"0"` として DFA に渡す。

数字の条件には `dp/digit_dfa.cpp`、禁止語には `string/automaton/avoid_patterns.cpp` を追加で include する。
DFA を自分で定義してもよい。

```cpp
auto a = no_equal_adjacent();
auto count = digit_count<long long>("123", "321", a);  // 171
auto b = required_digits((1 << 0) | (1 << 1));
auto [number, sum] = digit_count_sum<mint>("1", "104", b);  // 6, 520
```

`T` は `T(0)`、`T(1)`、`+=`、零との `==` を使える型とする。
総和も求めるときは、各数字 $d$ に対する `T(d)`、`T(10)`、加算・乗算も使う。
整数型では途中結果も `T` に収まる必要がある。剰余を求める場合は `modint` を指定する。

## 実装上の補足
上下限と一致する経路を分け、共通の接頭辞を読み終えてから桁 DP を始める。
mod が固定の `modint` では桁数や到達できる状態数に応じて、受理状態に至る遷移を遷移先ごとにまとめる。
同じ DFA を繰り返し使う場合は、`string/automaton/dfa_minimize.cpp` の `minimize(a)` で事前に状態数を減らせる。
