---
title: Suffix Automaton
documentation_of: //string/suffix/suffix_automaton.cpp
---

## 説明

文字列から Suffix Automaton を構築し、異なる部分文字列の個数や辞書順 k 番目を求める。
各状態の出現回数の集計や、別文字列との最長共通部分文字列の検索にも使える。

## できること

元の文字列 `s` の長さを $N$、状態数を $V$ とする。文字種数 `W` は定数として扱う。

- `SuffixAutomaton<W, start> sam` : 空文字列から $O(1)$ で構築する
- `SuffixAutomaton<W, start> sam(s)` : 文字列 `s` から $O(N)$ で構築する
- `reserve(n)` : 長さ `n` を見込んで状態の領域を確保する。$O(n)$
- `add(c)` : 末尾に文字 `c` を追加し、追加後の文字列全体に対応する状態番号を返す。償却 $O(1)$
- `build(t)` : 末尾に文字列 `t` を追加する。償却 $O(|t|)$
- `count_distinct_substrings()` : 異なる非空部分文字列数を `long long` で返す。空文字列なら `0`。$O(1)$
- `optional<pair<int, int>> kth_substring(long long k) const`
  異なる非空部分文字列を辞書順に並べ、0 から数えて `k` 番目の部分文字列を `s` 上の半開区間 `[l, r)` で返す。負数や範囲外の順位には `nullopt` を返す。文字を追加せずに $Q$ 回呼ぶと、合計時間は $O(WV + Q\log N)$、追加領域は $O(V)$。
- `substring_occurrences()` : 各状態の出現回数を状態番号順の `vector<int>` で返す。$O(V+N)$
- `for_each_occurrence(pattern, emit)` : `string_view` の `pattern` が現れる全開始位置を `emit(int pos)` に1回ずつ渡す。0-indexed、通知順は未規定。空パターンは境界 `0..N` を昇順に通知する
- `order_by_length()` : 各状態が表す最大長の昇順に状態番号を返す。$O(V+N)$
- `longest_common_substring(t)` : `s` と `t` の最長共通部分文字列の位置を `SubstringMatch` で返す。時間 $O(|t|)$、返り値以外の追加領域 $O(1)$

`for_each_occurrence` は、非空パターンが一致する最初のクエリで $O(V+N)$ 時間・追加領域の索引を作る。
以後はパターン長 $M$、出現数 $Z$ に対して $O(M+Z)$。callback 自体の費用は除く。
`add` / `build` で文字を追加すると索引を無効にし、次の一致するクエリで再構築する。

## 使い方

`SuffixAutomaton<26, 'a'> sam(s);` のように文字種数と開始文字を指定する。
構築時や `add(c)` で追加する文字は `start <= c < start + W` を満たす前提。

辞書順 k 番目の部分文字列は返された区間を使って取り出す。

```cpp
string s = "ababa";
SuffixAutomaton<26> sam(s);
if (auto range = sam.kth_substring(2)) {
    auto [l, r] = *range;
    cout << s.substr(l, r - l) << '\n';
}
```

この例では `"aba"` を出力する。
同じ部分文字列が複数の位置に現れても1種類として数え、出現位置は任意の1つを返す。
辞書順は `start` からの文字の順とする。空文字列から構築した場合は全ての `k` に対して `nullopt` を返す。

最長共通部分文字列は `auto match = sam.longest_common_substring(t);` で求める。
`[match.s_l, match.s_r)` が `s` 側、`[match.t_l, match.t_r)` が `t` 側の0-indexed半開区間を表す。
最長の答えが複数ある場合は任意の1組を返す。共通部分が空なら4つとも `0`。

パターンの全出現位置は callback で受け取る。

```cpp
SuffixAutomaton<26> sam(string("ababa"));
vector<int> positions;
sam.for_each_occurrence("aba", [&](int pos) { positions.push_back(pos); });
sort(positions.begin(), positions.end());
```

`positions` は `{0, 2}` になる。位置順が不要なら sort は省ける。
callback から同じ SAM を変更しない。

## 実装上の補足

- `nodes[v].len` は状態 `v` が表す文字列の最大長。
- `nodes[v].link` は suffix link。
- `nodes[v].next` は遷移。
- `nodes[v].first_pos` は代表となる出現の末尾位置。clone は複製元の位置を引き継ぐ。
- 異なる部分文字列数は `add` のたびに、新状態と suffix link 先の長さの差だけ増やす。clone は既存状態の寄与を分割するため、総数を変えない。
- `substring_occurrences()` は状態ごとに出現回数を集計する。クローン状態の出現回数は構築時に `0` とし、集計時に加算する。
- 出現位置の索引は suffix-link 木を非再帰で走査し、通常状態の末尾位置だけを連続配列へ並べる。各状態の部分木を区間として保持し、クエリでは該当区間だけを読む。clone の代表位置は重複して数えない。
- `kth_substring` は辞書順の両端から必要な順位まで索引を作る。索引にある順位を調べるときは二分探索を使うため、1 回あたり $O(\log N)$ で済む。索引を広げる時間は合計 $O(WV)$。`add` / `build` で文字を追加すると索引を無効にする。
- `nodes` / `last` は参照用とし、直接の書き換えには対応しない。

索引では、初期状態から `last` に至るパスを辞書順またはその逆順にたどる。
各パスは `s` の接尾辞を表す。辞書順で直前のパスと共通する接頭辞を除くと、残った接頭辞は長さ順に連続した順位を占める。
この順位の範囲と接尾辞の開始位置を記録する。

分岐のない遷移は次の分岐か `last` までまとめて進み、`first_pos` の差から進んだ文字数を求める。
各パスをトライ木に展開すると、葉は高々 $N$ 個で、分岐する頂点は葉より少ない。
各方向の走査で分岐を調べる回数は $O(N)$ になる。
