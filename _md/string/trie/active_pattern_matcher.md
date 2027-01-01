---
title: 重み更新付きパターン照合
documentation_of: //string/trie/active_pattern_matcher.cpp
---

## 説明
各パターンの出現回数に重みを掛けて合計する。辞書を作った後もパターンごとに重みを変更できる。
重なる出現も数え、空パターンの出現回数は `text.size()+1` とする。

## できること
パターンの総長を $P$、パターン数を $K$、文字種数を $W$、Aho-Corasick の状態数を $V$ とする。

- `ActivePatternMatcher<W, start>(const vector<string>& patterns)`
  パターン配列から辞書を構築する。初期重みはすべて0。時間 $O(P+WV+K)$、領域 $O(WV+K)$
- `void set_weight(int id, long long value)`
  パターン `id` の重みを `value` に置き換える。負の重みも使える。$O(\log V)$
- `long long query(const string& text) const`
  `text` 中の重み付き出現回数の総和を返す。$|text|\ge V+K$ なら時間 $O(|text|)$、追加領域 $O(V)$。それ以外は時間 $O(|text|\log V)$、追加領域 $O(1)$

## 使い方
`0 <= start`、`1 <= W <= 256 - start` とする。
パターンとテキストの各文字 `c` は `unsigned char` として `start <= c < start + W` を満たす必要がある。
`id` は入力順の0始まりの添字で、同じ文字列を複数登録しても重みは添字ごとに独立する。
各重みと `query` の最終結果は `long long` に収まる必要がある。

```cpp
ActivePatternMatcher<26, 'a'> matcher({"a", "aa", "a"});
matcher.set_weight(0, 2);
matcher.set_weight(1, -1);
long long answer = matcher.query("aaa"); // 4
```

## 実装上の補足
短いテキストでは failure 木の部分木を連続区間に写した Fenwick 木で各状態の重みを求める。
長いテキストでは検索前に failure link に沿って全状態の重みをまとめて求める。
中間値は符号なし整数で加減算し、最後に符号付きの値に戻す。
