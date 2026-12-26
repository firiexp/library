---
title: Wavelet Matrix
documentation_of: //datastructure/wavelet_matrix/wavelet_matrix.cpp
---

## 説明
静的配列の区間内で、値の順位や出現回数を求める。

## できること
配列長を $N$、座標圧縮に使う値の個数を $\sigma$ とする。`T` は値の型。クエリの対象は半開区間 $[l,r)$ とする。

- `WaveletMatrix<T> wm(v)`
  配列 `v` から構築する。時間 $O(N\log N)$、領域 $O(N\log\sigma)$
- `void build(v)`
  配列 `v` から再構築する。計算量はコンストラクタと同じ。
- `void build_from_index(idx, sorted_vals)`
  圧縮後の添字列 `idx` と長さ $\sigma$ の値列 `sorted_vals` から構築する。時間・領域ともに $O(\sigma + N\log\sigma)$
- `int count_less(l, r, x)`, `int count_less_equal(l, r, x)`
  値が `x` 未満、`x` 以下の要素数をそれぞれ返す。$O(\log\sigma)$
- `int count_less_index(l, r, xi)`
  圧縮後の添字が `xi` 未満の要素数を返す。$O(\log\sigma)$
- `int range_freq(l, r, lower, upper)`
  値が $\mathrm{lower} \le a_i < \mathrm{upper}$ の要素数を返す。$O(\log\sigma)$
- `int freq(l, r, x)`, `int count_equal_index(l, r, xi)`
  値 `x`、圧縮後の添字 `xi` の出現回数をそれぞれ返す。$O(\log\sigma)$
- `vector<pair<int, T>> top_k_freq(l, r, k)`
  区間に現れる値について、`(頻度, 値)` を頻度の降順に最大 `k` 個返す。同頻度なら値の昇順で、`k <= 0` なら空配列を返す。最悪時間 $O(\sigma\log k)$、追加領域 $O(k + \log\sigma)$
- `vector<pair<int, int>> top_k_freq_index(l, r, k)`
  `top_k_freq` と同じ順に `(頻度, 圧縮後の添字)` を返す。最悪時間 $O(\sigma\log k)$、追加領域 $O(k + \log\sigma)$
- `T kth_smallest(l, r, k)`, `T kth_largest(l, r, k)`
  小さい方、大きい方からそれぞれ `k` 番目の値を返す。順位は 0 始まりで、`0 <= k < r - l` とする。$O(\log\sigma)$
- `bool majority(l, r, res)`
  区間の過半数を占める値を `res` に代入し、`true` を返す。空区間や過半数を占める値がない場合は `res` を変更せず `false` を返す。時間 $O(\log\sigma)$、追加領域 $O(1)$
- `bool prev_value(l, r, upper, res)`
  `upper` 未満の最大値を `res` に代入し、`true` を返す。該当する値がなければ `res` を変更せず `false` を返す。$O(\log\sigma)$
- `bool next_value(l, r, lower, res)`
  `lower` 以上の最小値を `res` に代入し、`true` を返す。該当する値がなければ `res` を変更せず `false` を返す。$O(\log\sigma)$
- `Cursor range_cursor(l, r)`
  区間を表す読み取り専用の `Cursor` を返す。$O(1)$
- `Children split(cur)`
  葉でない `Cursor` を値の小さい側 `low` と大きい側 `high` に分ける。$O(1)$
- `int cur.count()`, `bool cur.empty()`
  要素数と、空かどうかをそれぞれ返す。$O(1)$
- `bool cur.is_leaf()`
  値が確定した葉かどうかを返す。$O(1)$
- `cur.value()`
  空でない葉の値を返す。`T` が `bool` なら返り値の型は `bool`、それ以外なら `const T&`。$O(1)$

## 使い方
`build_from_index` には重複のない昇順の `sorted_vals` を渡す。位置 `i` の値は `sorted_vals[idx[i]]` となる。クエリにも圧縮後の添字を渡すと、値から添字を求める二分探索を省ける。
クエリの区間は `0 <= l <= r <= N` とする。生成元を再構築・代入・移動・破棄すると、取得済みの `Cursor` は無効になる。`vals` は直接変更しない。

## 例
```cpp
WaveletMatrix<int> wm({2, 1, 2, 3, 2, 1});
int value = -1;
bool found = wm.majority(0, 5, value); // found == true, value == 2
auto top = wm.top_k_freq(0, 6, 2); // (3, 2), (2, 1)
```

区間を `[0, 6)` にすると `2` の出現回数は半数ちょうどなので、`majority` は `false` を返す。

2 区間を多重集合として合わせたときの `k` 番目（0-indexed）は、両方の `Cursor` を同じ側へ進めて求める。重なる位置は 2 回数える。2 区間なら $O(\log \sigma)$、一般に $K$ 区間なら $O(K\log \sigma)$ 時間かかる。

```cpp
auto a = wm.range_cursor(l1, r1);
auto b = wm.range_cursor(l2, r2);
assert(0 <= k && k < a.count() + b.count());
while (!a.is_leaf()) {
    auto x = wm.split(a), y = wm.split(b);
    int low = x.low.count() + y.low.count();
    if (k < low) {
        a = x.low;
        b = y.low;
    } else {
        k -= low;
        a = x.high;
        b = y.high;
    }
}
auto answer = a.empty() ? b.value() : a.value();
```

## 実装上の補足
- 圧縮後の添字を上位から 2 ビットずつ読み、各段で最大 4 通りに分ける。`split` は 1 ビットずつ進む。
- 短い配列では値が同じ要素にも別々の順位を付け、各接頭辞に含まれる順位をビット列で記録する。`kth_smallest` は長さ `l` と `r` の接頭辞のビット列を排他的論理和で合成し、下位から `k` 番目に立っているビットを探す。ビット列は1本あたり最大6語（1語64ビット）。
- `top_k_freq` は値の昇順に葉をたどり、上位 `k` 個の候補をヒープに保持する。候補がそろった後は、要素数が候補の最低頻度以下の部分木を省く。
- GCC・Clang の x86-64 環境では、実行時に CPU 機能を判定する。対応していれば構築に AVX2 または AVX-512、検索に POPCNT・BMI2 を使う。
