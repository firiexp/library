---
title: 有限状態DPの長さNの文字列数
documentation_of: //string/automaton/count_words.cpp
---

## 説明
`DFA<W>` が受理する長さ $N$ の文字列数を、mod 998244353 の `mint` で求める。

## できること
状態数を $S$、文字種数を $W$ とする。

- `mint count_words(const DFA<W>& a, ll n)`
  長さ `n` の受理文字列数を返す。時間 $O(WS^2+S\log S\log N)$。$N<2S$ なら $O(S+NWS)$ 時間
- `DFAWordCounter<W> counter(a)`
  構築時の DFA に対応する初期項と漸化式・母関数を保持する。準備は $O(WS^2+S)$ 時間
- `mint counter.count(ll n) const`
  長さ `n` の受理文字列数を返す。既知の項は $O(1)$、未知の項は漸化式の次数を $K$ として $O(K\log K\log N)$ 時間。

## 使い方
```cpp
auto a = avoid_patterns<2, 'a'>({"aa"});
mint answer = count_words(a, 1000000000000000000LL);
DFAWordCounter<2> counter(a);
mint first = counter.count(1000000000000000000LL);
mint second = counter.count(123456789);
```

禁止語の例には `string/automaton/avoid_patterns.cpp` も include する。
固定長文字列なので先頭 0 も一文字として数える。数値の正規表記には `dp/digit_dp.cpp` を使う。

## 実装上の補足
受理文字列数の列は次数 $S$ 以下の線形漸化式を満たす。最初の $2S$ 項を DP で生成し、Berlekamp-Massey で漸化式を求める。
`n == 0` では空列を受理するなら `1`、拒否するなら `0` を返す。
同じ状態への遷移が多い場合は行先と文字数の組に集約して DP を高速化する。
`string/automaton/dfa_minimize.cpp` の `minimize(a)` で事前に状態数を減らすと前計算を軽くできる。
