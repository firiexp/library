---
title: 区間集合(Interval Set)
documentation_of: //datastructure/interval/interval_set.cpp
---

## 説明
半開区間 `[l, r)` の和集合を互いに素な区間列として管理する。
区間の追加・削除や被覆長の計算ができる。指定した点を含む区間や前後の区間、mex も求められる。

## できること
保持する区間数を $N$、操作の対象に重なるか隣接する区間数を $k$ とする。使用領域は $O(N)$。
座標の型は `T`、長さの型は `SumT`（既定は `long long`）とする。`SumT` は和集合の全長が収まる型を選ぶ。

- `IntervalSet<T, SumT> st`
  空の区間集合を作る。区間数の上限は `INT_MAX`。$O(1)$
- `bool empty()`
  区間が 1 つもなければ `true`。$O(1)$
- `int size()`
  現在の区間数を返す。$O(1)$
- `SumT total_length()`
  和集合の全長を返す。$O(1)$
- `vector<Interval> intervals()`
  現在の区間列を左端昇順で返す。$O(N)$
- `const_iterator begin() const`, `const_iterator end() const`
  `for (auto [l, r] : st)` で半開区間 `[l, r)` を左端の昇順に走査できる。逆参照で `const Interval&` を返す双方向イテレータの取得は $O(1)$
- `bool contains(T x)`
  `x` を含むなら `true`。$O(\log N)$
- `Interval find_interval(T x)`
  `x` を含む区間を返す。なければ `{T(-1), T(-1)}`。$O(\log N)$
- `void for_each_interval(T l, T r, f) const`
  各区間と `[l, r)` の空でない共通部分を左から順に `f(T a, T b)` に渡す。$O(\log N+k)$
- `Interval insert(T l, T r)`, `Interval insert(T l, T r, f)`
  `[l, r)` を追加して重なる区間と隣接区間を併合した結果の区間を返す。空区間なら `{l, l}`。償却 $O(\log N+k)$
  `f` を指定すると、新たに加わる部分だけを更新前に `f(T a, T b)` に渡す。
- `SumT erase(T l, T r)`, `SumT erase(T l, T r, f)`
  `[l, r)` を削除し、実際に消えた長さを返す。空区間なら `0`。償却 $O(\log N+k)$
  `f` を指定すると、実際に消える部分だけを更新前に `f(T a, T b)` に渡す。
- `SumT covered_length(T l, T r)`
  `[l, r)` と和集合の共通部分の長さを返す。空区間なら `0`。$O(\log N+k)$
- `T mex(T x)`
  `x` 以上で和集合に含まれない最小値を返す。$O(\log N)$
- `Interval prev_interval(T x)`
  左端が `x` 以下で最大の区間を返す。なければ `{T(-1), T(-1)}`。$O(\log N)$
- `Interval next_interval(T x)`
  `x` を含む区間、なければ左端が `x` 以上で最小の区間を返す。なければ `{T(-1), T(-1)}`。$O(\log N)$
- `void clear()`
  全区間を消す。$O(N)$

## 使い方
座標型 `T` にはコピー、代入、`<` による比較が必要。検索で区間が見つからない場合の番兵には `T(-1)` を使う。符号なし整数型では最大値になる。
長さの型 `SumT` には `0` からの暗黙変換、コピー、代入、`+=`、`-=` が必要。
両方が組み込みの整数型なら、座標の値が `SumT` に収まらない場合も長さを求められる。コンパイラが対応していれば、`__int128_t` と `__uint128_t` も使える。
それ以外の型を使う場合は、両端の座標を `SumT` に変換でき、`SumT` 同士で減算できるようにする。

コールバック `f` には空でない半開区間 `[a, b)` を左から順に渡す。`f` の中では同じ集合を更新せず、計算量は `f` の実行時間を除く。

`insert` は隣接区間も併合するので、整数集合を `[x, x + 1)` の集まりとして表す用途にも向く。

```cpp
IntervalSet<int, long long> st;
st.insert(2, 5);
st.insert(7, 9);
vector<pair<int, int>> removed;
st.erase(3, 8, [&](int a, int b) { removed.emplace_back(a, b); });
auto len = st.total_length();  // 2
auto mx = st.mex(2);           // 3
```

`removed` には `[3, 5)` と `[7, 8)` が入り、集合には `[2, 3)` と `[8, 9)` が残る。

## 実装上の補足
B+ 木の葉に区間を最大 32 個ずつ格納し、葉を双方向につないで順に走査する。内部節点では 2 番目以降の子について、その子が持つ区間のうち最小の左端を探索の境界に使う。
削除で空きが増えると、区間を詰め直して索引を作り直す。
内部部品 `util/internal/sse2.cpp` で `FIRIEXP_HAS_SSE2` が `1` の場合、32 ビットの `int` の検索には SSE2 を使う。それ以外は二分探索を使う。
更新後はイテレータや区間への参照を取り直す。
