---
title: 有限オートマトンの最小化
documentation_of: //string/automaton/dfa_minimize.cpp
---

## 説明
同じ文字列を受理する最小の `DFA<W>` を作る。
到達不能状態を除き、後ろに付けるどの文字列に対しても受理結果が同じ状態をまとめる。

## できること
入力の状態数を $S$、文字種数を $W$、初期状態から到達できる状態数を $R$ とする。
到達できる状態からの遷移のうち、遷移先が `-1` でないものを $E$ 本とする。

- `DFA<W> minimize(const DFA<W>& a)`
  最小化した DFA を返す。全拒否なら空の表と `initial == -1`、それ以外は `initial == 0`。時間 $O(S+WR+E\log R)$、返り値を除く領域 $O(S+W+E)$

## 使い方
```cpp
auto a = minimize(digit_value_mod(100));
auto answer = digit_count<mint>("1", upper, a);
```

数字条件と桁 DP の include は別途行う。
`intersect` や禁止語から作った DFA、手書きの表にも使える。
前計算を繰り返さないよう、同じ条件の DP には返却した DFA を再利用する。
DFA の構築関数や DP は自動では最小化しない。
状態番号は振り直される。受理状態へ到達できない状態は削除され、その状態への遷移は `-1` になる。

## 実装上の補足
[Hopcroft の分割法](https://www.cs.cmu.edu/~cdm/resources/Hopcroft1971.pdf)を使う。
遷移先が `-1` の箇所が半数を超えるときは、受理状態から遷移を逆にたどり、受理状態に到達できる状態だけを分割に使う。
