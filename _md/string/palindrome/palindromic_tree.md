---
title: 回文木(Palindromic Tree)
documentation_of: //string/palindrome/palindromic_tree.cpp
---

## 説明

文字列に含まれる異なる回文部分文字列と、その出現回数を管理する。
文字列を非空の回文に分割するときの最少個数と分割位置も求められる。
1文字ずつ追加しながら構築できる。

## できること

文字列長を $N$ とする。文字種数 `W` は定数として扱う。

- `PalindromicTree<W, start> pt` : 空の回文木を作る。$O(1)$
- `PalindromicTree<W, start> pt(s)` : 文字列 `s` から構築する。$O(N)$
- `void reserve(int n)` : 長さ `n` を見込んで領域を確保する。$O(N)$
- `int add(char c)` : 末尾に文字 `c` を追加し、追加後の最長回文接尾辞のノード番号を返す。償却 $O(1)$
- `void build(const string &t)` : 末尾に文字列 `t` を追加する。償却 $O(|t|)$
- `vector<int> count()` : 各ノードの出現回数を返す。$O(N)$
- `Partitions min_partitions()` : 文字列の各接頭辞を非空回文に分割する最少個数 `count` と、分割位置を復元するための `prev` を返す。時間 $O(N\log N)$、返り値を含む追加領域 $O(N)$

### PalindromicPartition

文字を追加するたびに、現在の文字列を非空の回文に分けるときの最少個数を求める。
長さ $N$ までの構築と全ての更新に合計 $O(N\log N)$ 時間、$O(N)$ 領域を使う。

- `PalindromicPartition<W, start> dp(s)` : 文字列 `s` から構築する。引数なしなら空文字列。$O(N\log N)$
- `void reserve(int n)` : 長さ `n` を見込んで領域を確保する。$O(N)$
- `int add(char c)` : 末尾に文字 `c` を追加した文字列について、非空の回文に分けるときの最少個数を返す。償却 $O(\log N)$
- `void build(const string& t)` : 既存の文字列の末尾に文字列 `t` を追加する。合計 $O(|t|\log N)$
- `int count()` : 現在の文字列を非空の回文に分けるときの最少個数を返す。空文字列なら `0`。$O(1)$
- `const Partitions& partitions()` : 全接頭辞の `count` / `prev` を持つ `Partitions` への const 参照を返す。$O(1)$。内容は以後の追加に合わせて更新される

## 使い方

`W` に文字種数、`start` に最小文字を指定する。
小文字英字なら `PalindromicTree<26, 'a'> pt(s);` で構築する。
空の木を作り、`add(c)` で1文字ずつ追加してもよい。

文字列の各接頭辞を、できるだけ少ない個数の非空回文に分けるには `auto dp = pt.min_partitions();` を使う。
返り値の `count` / `prev` はどちらも長さ $N+1$ で、長さ `i` の接頭辞 `[0,i)` に対する結果を持つ。
`dp.count[i]` は `[0,i)` を非空の回文に分けるときの最少個数を表す。`i>0` では `[dp.prev[i],i)` が最後の非空回文となる。

```cpp
PalindromicTree<26> pt("abacdc");
auto dp = pt.min_partitions();
vector<pair<int, int>> ranges;
for (int r = pt.s.size(); r > 0; r = dp.prev[r]) {
    ranges.emplace_back(dp.prev[r], r);
}
reverse(ranges.begin(), ranges.end());
```

この例では `dp.count[6]=2` で、`"aba"` と `"cdc"` に分割できる。
`ranges` には半開区間 `[0,3)` と `[3,6)` が入る。
任意の接頭辞を復元するときは、その長さから `r` を辿ればよい。復元時間は分割数に比例する。
最適な分割が複数あれば任意の1つを返す。

`dp.count[0]=0`、`dp.prev[0]=-1` とし、`i>0` では `dp.count[i]=dp.count[dp.prev[i]]+1` となる。
空文字列の場合は `count={0}`、`prev={-1}` を返す。
回文木の `add` / `build` 後は再度 `min_partitions()` を呼べば更新後の結果を取得できる。

### PalindromicPartition
次の例では `add(c)` を呼び、文字を追加するたびに得られる個数を出力する。

```cpp
PalindromicPartition<26> dp;
for (char c : string("abacdc")) {
    int parts = dp.add(c);
    cout << parts << '\n';
}
const auto &result = dp.partitions();
```

`result.count` / `result.prev` の意味と分割位置の復元方法は `min_partitions()` と同じ。
`partitions()` の配列要素への参照や iterator は、追加や `reserve` によって無効になることがある。

## 実装上の補足
回文木は eertree とも呼ぶ。根は 2 個あり、`0` が長さ `-1`、`1` が長さ `0` を表す。
回文に対応するノードは `2` 以降に追加される。
`nodes[v].len` は回文の長さ、`nodes[v].link` は suffix link。
`nodes[v].first_pos` はその回文が初めて現れたときの末尾位置（0 始まり）で、根では `-1`。
`path[i]` は接頭辞 `s[0..i]` の最長回文接尾辞のノード番号を持つ。
`nodes[v].occ` は `path[i] == v` となる位置 `i` の個数。

通常ノードの suffix link は先に作られたノードを指し、`nodes[v].link < v` が成り立つ。
`count()` は `occ` を初期値とし、ノード番号の逆順に suffix link に沿って出現回数を伝播する。
返り値のうち、根 `0` の出現回数は $0$、根 `1` の出現回数は文字列長となる。

`min_partitions()` は `path` を接頭辞の短い順に走査する。
suffix link との長さの差が等しい回文列を series link でまとめ、過去の接頭辞で求めた最小値と境界を再利用する。
[EERTREE の Proposition 9](https://arxiv.org/html/1506.04862v2#S4.SS1) に基づく。
`PalindromicPartition` は同じ補助配列を保持し、追加した文字に対応する DP の1段だけを計算する。
各段で辿る series link は $O(\log N)$ 本。回文木への1文字追加自体は最悪 $O(N)$ になり得るが、長さ $N$ までの構築と分割 DP の合計は $O(N\log N)$ となる。
通常の `PalindromicTree::add` / `count` に追加の DP 処理は発生しない。
