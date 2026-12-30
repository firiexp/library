---
title: Interval Map
documentation_of: //datastructure/interval/interval_map.cpp
---

## 説明
半開区間 $[0,n)$ を、同じ値が続く極大区間に分けて管理する。
区間に値を代入するときは、上書きする前の各区間とその値を列挙できる。

## できること
配列の長さを $n$、保持する極大区間の個数を $K$、指定範囲と交わる極大区間の個数を $C$ とする。
使用領域は $O(K)$。区間は `0 <= l <= r <= n` を満たす半開区間 `[l, r)` で指定する。

- `IntervalMap<T>(long long n, const T& value)`
  `[0, n)` を `value` で初期化する。$O(1)$
- `IntervalMap<T>(const vector<T>& values)`
  配列から構築し、隣接する同値要素をまとめる。$O(n)$
- `long long size() const`
  極大区間の個数を返す。$O(1)$
- `bool contains(long long x) const`
  `0 <= x < n` なら `true` を返す。$O(1)$
- `Interval find_interval(long long x) const`
  `x` を含む極大区間を `{l, r, value}` で返す（`0 <= x < n`）。$O(\log K)$
- `T get(long long position) const`
  `position` の値を返す（`0 <= position < n`）。$O(\log K)$
- `void for_each_interval(long long l, long long r, f) const`
  各区間と `[l, r)` の共通部分を左から順に `f(long long begin, long long end, const T& value)` に渡す。`f` の実行を除き $O(\log K + C)$
- `void assign(long long l, long long r, T value, f)`
  `[l, r)` を `value` にする。代入前に各区間と `[l, r)` の共通部分を左から順に `f(long long begin, long long end, const T& old_value)` に渡す。旧値が `value` と等しい区間も渡す。`f` の実行を除き $O(\log K + C)$。
  一定値で初期化した後の $Q$ 回の代入では、`f` の呼び出し回数は合計 $O(Q)$、`f` の実行を除く総時間は $O(Q\log Q)$。
- `void assign(long long l, long long r, T value)`
  `[l, r)` を `value` にする。$O(\log K + C)$

## 使い方
値の型 `T` はコピーでき、`==` で等しいか判定できるものを使う。
`f` の中では代入前のマップを参照できる。同じマップを更新せず、渡された値への参照は呼び出し中だけ使う。
空区間では `f` を呼ばない。

区間代入に合わせて、配列 `count` に記録した色ごとの要素数を更新する。

```cpp
IntervalMap<int> colors(5, 0);
vector<long long> count{5, 0};
colors.assign(1, 4, 1, [&](long long begin, long long end, int old_color) {
    count[old_color] -= end - begin;
});
count[1] += 3;  // count == {2, 3}
auto run = colors.find_interval(2);  // {1, 4, 1}
auto k = colors.size();  // 3
```

全区間の列挙には `for_each_interval(0, n, f)` を使う。

## 実装上の補足
`int` など、コピーと代入が自明な小さい型では少数の区間を配列で管理する。
区間が増えたら開始位置と値を別々の配列にまとめ、ブロックごとに探索する。
コピー代入ができない型では極大区間ごとに開始位置と値を `map` に格納する。
