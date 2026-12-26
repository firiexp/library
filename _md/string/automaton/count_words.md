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
  長さ `n` の受理文字列数を返す。`n == 0` なら、空列を受理するときに `1`、拒否するときに `0` を返す。$N < 2S$ なら $O(S + NWS)$、$N \ge 2S$ なら $O(S + WR^2 + K \log K \log N)$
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
到達可能な状態に絞って Berlekamp-Massey 法で漸化式を求め、Bostan–Mori 法で第 $N$ 項を計算する。
`counter.count(n)` は `const` だが、NTT を使う 2 回目以降のクエリでは分母の変換結果を合計 1 MiB 以内で内部キャッシュして再利用するため、同じオブジェクトを並行して呼び出さない。
事前に `string/automaton/dfa_minimize.cpp` の `minimize(a)` で状態数を減らすと前計算を軽くできる。
