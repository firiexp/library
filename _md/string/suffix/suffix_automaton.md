---
title: Suffix Automaton
documentation_of: //string/suffix/suffix_automaton.cpp
---

## 説明
文字列の末尾に文字を追加しながら、異なる部分文字列の個数や辞書順で $k$ 番目の部分文字列を求める。
出現位置の列挙や別の文字列との最長共通部分文字列の検索にも使える。

## できること
元の文字列 `s` の長さを $N$、状態数を $V$、文字種数を `W` とする。
`W` は `char` の範囲で定数として扱う。使用領域は $O(N)$。

- `SuffixAutomaton<W, start> sam`
  空文字列から構築する。$O(1)$
- `SuffixAutomaton<W, start> sam(s)`
  文字列 `s` から構築する。$O(N)$
- `void reserve(int n)`
  長さ `n` を見込んで状態の領域を確保する。$O(n)$
- `int add(char c)`
  末尾に文字 `c` を追加し、追加後の文字列全体に対応する状態番号を返す。償却 $O(1)$
- `void build(t)`
  末尾に文字列 `t` を追加する。償却 $O(|t|)$
- `int next(int v, int k) const`
  状態 `v` から文字番号 `k`（`0 <= k < W`）で遷移する先の状態番号を返す。遷移がなければ `-1`。$O(1)$
- `long long count_distinct_substrings() const`
  異なる非空部分文字列の個数を返す。$O(1)$
- `optional<pair<int, int>> kth_substring(long long k) const`
  異なる非空部分文字列を辞書順に並べ、先頭を0番目として `k` 番目の部分文字列を `s` 上の半開区間 `[l, r)` で返す。範囲外なら `nullopt`。追記せずに $Q$ 回呼ぶと合計 $O(V+Q\log N)$、追加領域 $O(V)$
- `vector<int> substring_occurrences() const`
  各状態の出現回数を状態番号順に返す。$O(V+N)$
- `void for_each_occurrence(string_view pattern, emit) const`
  `pattern` が現れる開始位置を `emit(int pos)` に1回ずつ渡す。順序は未規定。空パターンでは `0` から `N` までを昇順に渡す。パターン長を $M$、出現数を $Z$ とすると、コールバックの処理を除いて $O(M+Z)$。構築や追記の後、非空パターンが初めて一致したときに $O(V+N)$ の時間と追加領域で索引を作る。
- `vector<int> order_by_length() const`
  各状態が表す文字列の最大長の昇順に状態番号を返す。$O(V+N)$
- `void scan(t, visit) const`
  `t` の各接頭辞について、`s` に現れる最長の接尾辞が空でなければ `visit(v, length, r)` を呼ぶ。`r` は接頭辞の長さ、`length` は一致長、`v` は `t[r-length, r)` に対応する状態番号。呼び出しは最大 $|t|$ 回で、コールバックの処理を除いて償却 $O(|t|)$
- `SubstringMatch longest_common_substring(t) const`
  `s` と `t` の最長共通部分文字列の位置を返す。共通の非空部分文字列がなければ全フィールドが `0`。償却 $O(|t|)$

## 使い方
文字 `c` の番号は `ord(c) = c - start` で、`start` の既定値は `'a'`。
構築時と追記時には `0 <= ord(c) < W` を満たす文字を使う。文字列の位置は0始まりとする。
文字列の長さと状態数は `int` に収まる範囲とする。
`nodes` と `last` は参照用で、初期状態の番号は `0`。状態 `v` からの遷移は `sam.next(v, sam.ord(c))` で調べる。

```cpp
string s = "ababa";
SuffixAutomaton<26> sam(s);
if (auto range = sam.kth_substring(2)) {
    auto [l, r] = *range;
    cout << s.substr(l, r - l) << '\n';  // aba
}
```

辞書順は文字番号の順とする。同じ部分文字列が複数の位置に現れても1種類と数え、任意の1か所を返す。

`auto match = sam.longest_common_substring(t);` とすると、`[match.s_l, match.s_r)` が `s` 側、`[match.t_l, match.t_r)` が `t` 側の半開区間を表す。最長の答えが複数あれば任意の1組を返す。

```cpp
vector<int> positions;
sam.for_each_occurrence("aba", [&](int pos) { positions.push_back(pos); });
sort(positions.begin(), positions.end());  // {0, 2}
```

位置順が不要なら `sort` は省ける。
`scan` と `for_each_occurrence` のコールバックから同じオートマトンを変更しない。

## 実装上の補足
`nodes[v].len` は状態 `v` が表す文字列の最大長、`link` は suffix link、`first_pos` は代表出現の末尾位置を表す。
文字種数が多いときは分岐の多い状態だけに文字種数分の遷移表を確保する。

`scan` と `longest_common_substring` は照合に使う表を共有する。`s` に現れる文字種数を $\sigma$ とする。
表の要素数は $P=V(\sigma+1)$。`W` が 12 より大きく、$V\le 65535$、$\sigma\le 63$、$P\le 524288$ をすべて満たす場合に使う。
構築後または最後の追記後から照合する列の長さを累計し、$\max(4V,P)$ に達した時点で表を作る。`std::size` で長さを取得できない列は累計に含めない。
表の構築は時間・追加領域ともに $O(P)$。照合した列の長さの合計が $M$ なら、表の構築を含む走査時間は合計 $O(M)$ になる。

`add` や `build` で追記すると、照合用の表と `kth_substring`、`for_each_occurrence` の索引を無効にする。
