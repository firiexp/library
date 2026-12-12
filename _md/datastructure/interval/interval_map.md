---
title: Interval Map
documentation_of: //datastructure/interval/interval_map.cpp
---

## 説明
半開区間 `[0,n)` の値を、同じ値が続く極大区間に分けて管理する。

## できること
長さを $N$、保持区間数を $K$、指定範囲と交わる区間数を $C$ とする。

- `IntervalMap<T>(long long n, const T& value)`
  `[0, n)` を `value` で初期化する。$O(1)$
- `IntervalMap<T>(const vector<T>& values)`
  配列から構築し、隣接する同値要素をまとめる。時間 $O(N)$、領域 $O(K)$
- `long long size() const`
  同じ値が続く極大区間の個数を返す。$O(1)$
- `bool contains(long long x) const`
  `0 <= x < n` なら `true` を返す。$O(1)$
- `Interval find_interval(long long x) const`
  `x` を含む極大区間を `{l, r, value}` で返す（`0 <= x < n`）。$O(\log K)$
- `T get(long long position) const`
  `position` の値を返す（`0 <= position < n`）。$O(\log K)$
- `void for_each_interval(long long l, long long r, f) const`
  各区間と `[l, r)` の共通部分を左から順に `f(long long begin, long long end, const T& value)` に渡す。`f` の実行を除き $O(\log K+C)$
- `void assign(long long l, long long r, T value, f)`
  `[l, r)` を `value` にする。代入前に、各区間と `[l, r)` の共通部分を左から順に `f(long long begin, long long end, const T& old_value)` に渡す（旧値が `value` と等しい区間も渡す）。`f` の実行を除き $O(\log K+C)$。
  一定値で初期化した後の $Q$ 回の代入では、`f` の呼び出し回数は合計 $O(Q)$、`f` の実行を除く総時間は $O(Q\log Q)$。
- `void assign(long long l, long long r, T value)`
  `[l, r)` を `value` にする。$O(\log K+C)$

## 使い方
`f` の中では同じマップを更新せず、渡された値への参照は呼び出し中だけ使う。

区間代入に合わせて、配列 `count` に記録した色ごとの要素数を更新する。

```cpp
IntervalMap<int> colors(n, 0);
vector<long long> count(color_count);
count[0] = n;
colors.assign(l, r, color, [&](long long begin, long long end, int old_color) {
    count[old_color] -= end - begin;
});
count[color] += r - l;
```

全区間の列挙には `for_each_interval(0, n, f)` を使う。

## 実装上の補足
配列構築では隣接要素を1回ずつ比較し、各区間の左端を `map` の末尾へ hint 付きで挿入する。
代入では `l` を含む区間から右にたどり、更新後に必要な境界だけを残す。
