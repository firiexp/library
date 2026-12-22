---
title: 回文木(Palindromic Tree)
documentation_of: //string/palindrome/palindromic_tree.cpp
---

## 説明
文字列に含まれる異なる回文部分文字列と、その出現回数を管理する。
末尾に1文字ずつ追加しながら、文字列を非空の回文に分割するときの最少個数と分割位置も求められる。

## できること
文字列長を $N$、根を含むノード数を $V$、文字種数を $W$ とする。
疎な遷移表を使う場合、遷移表の最大行数を $R = 2\lfloor 2^{18}/W\rfloor$ とする。

- `PalindromicTree<W, start, parent_only> pt`
  空の回文木を作る。`start` の既定値は `'a'`、`parent_only` の既定値は `false`。$O(W)$
- `PalindromicTree<W, start, parent_only> pt(s)`
  文字列 `s` から回文木を構築する。$O(WN)$
- `void reserve(size_t n)`
  長さ `n` を見込んで領域を確保する。既定または $W \le 8$ なら $O(Wn)$、それ以外は $O(n+W\min(n,R))$
- `int add(char c)`
  末尾に文字 `c` を追加し、追加後の最長回文接尾辞のノード番号を返す。償却 $O(W)$
- `void build(const string& t)`
  末尾に文字列 `t` を追加する。償却 $O(W|t|)$
- `vector<int> count() const`
  各ノードの出現回数を返す。根 `0` は $0$、根 `1` は $N$。$O(V)$
- `Partitions min_partitions() const`
  各接頭辞を非空の回文に分割する最少個数 `count` と、分割位置を復元するための `prev` を返す。時間 $O(N\log N)$、領域 $O(N)$

既定では各ノードに子の配列 `next` を持つ。長さ $N$ まで予約すると領域は $O(WN)$。
親を使うときは `parent_only = true` にすると各ノードに `parent` を記録する。
このとき $W \le 8$ なら `next` も持ち、$W > 8$ なら `next` を省いて最大 $R$ 行の遷移表を使う。
後者の領域は $O(N+WR)$。

### PalindromicPartition
文字を追加するたびに、現在の文字列を非空の回文に分けるときの最少個数を求める。
長さ $N$ まで予約すると、領域は $W \le 8$ なら $O(WN)$、$W > 8$ なら $O(N+WR)$。

- `PalindromicPartition<W, start> dp(s)`
  文字列 `s` から構築する。引数なしなら空文字列。$O(WN+N\log N)$
- `void reserve(size_t n)`
  長さ `n` を見込んで領域を確保する。$W \le 8$ なら $O(Wn)$、それ以外は $O(n+W\min(n,R))$
- `int add(char c)`
  末尾に文字 `c` を追加し、追加後の最少個数を返す。償却 $O(W+\log N)$。再確保がなければ最悪 $O(W+\log N)$
- `void build(const string& t)`
  末尾に文字列 `t` を追加する。償却 $O(|t|(W+\log N))$
- `int count() const`
  現在の最少個数を返す。空文字列なら `0`。$O(1)$
- `const Partitions& partitions() const`
  全接頭辞の `count` と `prev` を持つ `Partitions` への const 参照を返す。$O(1)$

## 使い方
`start` には最小の文字コードを `int` 型で指定する。範囲は0以上255以下で、`W` は1以上 `256 - start` 以下とする。
各文字 `c` を `unsigned char` として読み、`start <= c < start + W` を満たすものとする。
文字列長と `reserve` に渡す長さの上限は `INT_MAX - 2`。

### ノードの参照
根 `0` は長さ `-1`、根 `1` は長さ `0` を表す。非空の回文には初出順に `2` から番号を付ける。
`path[i]` は `s[0..i]` の最長回文接尾辞のノード番号を持つ。探索用の `suffix_link` は非公開。

- `nodes[v].len` は回文の長さ、`nodes[v].link` は最長の真の回文接尾辞を指す suffix link。
- `nodes[v].first_pos` は初出時の末尾位置（0始まり）。根では `-1`。
- `nodes[v].occ` は `path[i] == v` となる位置 `i` の個数。
- `nodes[v].next[k]` は両端に文字コード `start + k` の文字を加えた回文のノード番号。根 `0` からは長さ1の回文に進む。存在しなければ `-1`。
- `nodes[v].parent` は両端の文字を除いた回文のノード番号。長さ1なら `0`、根なら `-1`。

```cpp
PalindromicTree<26, 'a', true> pt("abacdc");
int v = pt.path[2];
int p = pt.nodes[v].parent;
int u = pt.nodes[v].link;
```

この例では `v` が `"aba"`、`p` が `"b"`、`u` が `"a"` を表す。

### 最少個数の分割
`min_partitions()` が返す `count` と `prev` はどちらも長さ $N+1$。
`count[i]` は接頭辞 $[0,i)$ の最少個数を表し、$i>0$ では `p = prev[i]` とすると $[p,i)$ が最後の非空回文となる。
空の接頭辞では `count[0] = 0`、`prev[0] = -1`。最適な分割が複数あればそのうち1つを返す。

```cpp
PalindromicTree<26> pt("abacdc");
auto dp = pt.min_partitions();
vector<pair<int, int>> ranges;
for (int r = pt.s.size(); r > 0; r = dp.prev[r]) {
    ranges.emplace_back(dp.prev[r], r);
}
reverse(ranges.begin(), ranges.end());
```

この例では `dp.count[6] = 2` で、`"aba"` と `"cdc"` に分割できる。
`ranges` には半開区間 $[0,3)$ と $[3,6)$ が入る。
任意の接頭辞の分割はその長さから `prev` をたどると分割数に比例する時間で復元できる。
`add` や `build` で文字を追加した後は `min_partitions()` を呼び直す。

### PalindromicPartition
文字の追加に合わせて分割結果を更新するには `PalindromicPartition` を使う。
最終的な長さが分かっていれば、最初に `reserve` でその長さを指定する。

```cpp
PalindromicPartition<26> dp;
dp.reserve(6);
for (char c : string("abacdc")) {
    int parts = dp.add(c);
    cout << parts << '\n';
}
const auto &result = dp.partitions();
```

`result.count` と `result.prev` の意味や復元方法は `min_partitions()` と同じ。
`partitions()` が返す参照は追加後の結果を指す。配列要素への参照やイテレータは、追加や `reserve` で無効になることがある。

## 実装上の補足
回文木（eertree）を構築し、分割には series link を使う動的計画法（[Proposition 9](https://arxiv.org/html/1506.04862v2#S4.SS1)）を用いる。
`PalindromicPartition` は最長回文接尾辞の探索にも series link を使う。
`PalindromicTree` では1文字の追加でも suffix link をたどる回数が文字列長に比例することがある。
