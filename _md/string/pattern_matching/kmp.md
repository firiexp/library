---
title: KMP法
documentation_of: //string/pattern_matching/kmp.cpp
---

## 説明
文字列や整数列の中からパターンを探し、見つかった位置を先頭から順に返す。
位置は $0$ から数え、重なる一致や入力の切れ目をまたぐ一致も含める。

## できること
テキストの長さを $N$、パターンの長さを $M$ とする。
分割して検索するときは、$Q$ 回の `scan` で合計 $N$ 要素を読むとする。
一致するたびにコールバック `emit` を 1 回呼ぶ。計算量には `emit` の処理時間を含めない。

- `vector<int> kmp_table(s)`
  長さ $M$ の列 `s` に対し、長さ $M+1$ の配列 `t` を返す。`t[0] = -1` とし、$1 \le i \le M$ では `s[0..i)` の接頭辞と接尾辞が一致する長さのうち $i$ 未満で最大のものを `t[i]` に入れる。$O(M)$
- `vector<int> kmp_search(text, pattern)`
  一致の開始位置をすべて返す。一致しなければ空配列を返す。$O(N+M)$
- `KMPMatcher matcher(pattern)`
  パターンを保存し、検索用の表を作る。$O(M)$
- `void scan(chunk, emit)`
  前回の続きから `chunk` を読み、連結した列での開始位置を `emit(long long pos)` に渡す。全体で $O(N+Q)$
- `void scan(first, last, emit)`
  イテレータの区間 `[first, last)` を読み、同様に開始位置を渡す。全体で $O(N+Q)$
- `void reset()`
  パターンと表を残して検索位置と照合状態を初期化する。$O(1)$

## 使い方
一度だけ検索するなら `kmp_search(text, pattern)` を使う。
パターン長と一括検索のテキスト長には `int` を使い、分割検索の通算位置には `long long` を使う。
`string` と `string_view` は NUL を含むバイト列として扱う。
`vector<T>` では要素を `==` で比較する。
`kmp_table(s)` の返り値を `t` とすると、$1 \le i \le M$ で `s[0..i)` の最小周期は `i - t[i]` で求まる。

入力を分けるときは、同じ `KMPMatcher` の `scan` を順に呼ぶ。

```cpp
KMPMatcher matcher("aba");
vector<long long> positions;
auto emit = [&](long long pos) { positions.push_back(pos); };
matcher.scan("ab", emit);
matcher.scan("aba", emit);  // positions = {0, 2}
```

空パターンは両端を含むすべての境界に一致する。
`scan` は最初に位置 $0$ を渡し、各要素を読むたびに直後の位置を 1 回ずつ渡す。
空の入力を繰り返しても同じ位置は渡さない。`reset()` 後は再び位置 $0$ から始める。

## 実装上の補足
KMP 法でパターンの前処理を再利用する。バイト列では AVX2 が使えるときに複数の候補をまとめて照合する。
`emit` から同じ `KMPMatcher` の `scan` や `reset` を呼ばない。
