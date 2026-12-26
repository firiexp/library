---
title: 有限状態DPの長さNの文字列数
documentation_of: //string/automaton/count_words.cpp
---

## 説明
`DFA<W>` が受理する長さ $N$ の文字列数を $998244353$ で割った余りを求める。
先頭の 0 も1文字として数える。数値の正規表記には `dp/digit_dp.cpp` を使う。

## できること
状態数を $S$、初期状態から到達できる状態数を $R$、文字種数を $W$ とする。
長さ $N$ は非負とする。線形漸化式の次数を $K$ とすると、$K \le R$ が成り立つ。漸化式を使う場合は $K<2^{22}$ とする。

- `mint count_words(const DFA<W>& a, ll n)`
  長さ `n` の受理文字列数を返す。`n == 0` なら、空列を受理するときに `1`、拒否するときに `0` を返す。
  - $N<2S$ なら $O(S+NWS)$
  - $N\ge 2S$ なら $O(S+WR^2)$ に `counter.count(n)` の時間が加わる
- `DFAWordCounter<W> counter(a)`
  同じ DFA で複数の長さを指定できるように前計算する。時間 $O(S+WR^2)$、作業領域 $O(S+WR)$。構築後に保持するデータは $O(R)$
- `mint counter.count(ll n) const`
  長さ `n` の受理文字列数を返す。保存した項は $O(1)$、周期ごとの倍率を使う場合は $O(\log N)$、線形漸化式を使う場合は $O(K\log K\log N)$

## 使い方
```cpp
auto a = avoid_patterns<2, 'a'>({"aa"});
mint answer = count_words(a, 1000000000000000000LL);
DFAWordCounter<2> counter(a);
mint first = counter.count(1000000000000000000LL);
mint second = counter.count(123456789);
```

禁止語の例には `string/automaton/avoid_patterns.cpp` も include する。

## 実装上の補足
漸化式を使うときは到達可能な状態に絞り、最初の $2R$ 項から Berlekamp-Massey 法で漸化式を求める。
各状態に到達する文字列数が一定の周期で一斉に同じ倍率になる場合は、周期と倍率から答えを求められる。

漸化式から作った有理型母関数の第 $N$ 項は Bostan–Mori 法で求める。
次数が小さいときは必要な係数を直接計算し、積の和が64ビットに収まるように mod に応じて次数の上限を決める。次数が大きいときは NTT を使う。

`counter.count(n)` は `const` だが、第 $N$ 項の計算で NTT を使ったかどうかを内部に記録する。
NTT を使う2回目以降の問い合わせでは、分母の変換結果を係数列の合計が 1 MiB に収まる範囲で保存する。保存した結果は次の問い合わせで再利用する。
同じ `counter` への呼び出しは並行して行わない。

DP では文字列数が 0 でない状態から遷移をたどる。そのような状態が多いときは、各状態から受理に至る文字列数を逆向きの DP で求める。
同じ状態への遷移が多い場合は、遷移先ごとに文字数をまとめる。
`string/automaton/dfa_minimize.cpp` の `minimize(a)` で事前に状態数を減らすと前計算を軽くできる。
