---
title: Rollbackを使うMo
documentation_of: //util/offline/rollback_mo.cpp
---

## 説明
要素の追加と状態の保存・復元を使って、静的配列の区間クエリを処理する。
区間内で同じ値を取る2要素の最大距離など、要素を削除した後の集計値を更新しにくい場合に使う。

## できること
配列長を $N$、クエリ数を $Q$ とする。$Q$ は `uint32_t` に収まる必要がある。
要素の追加と取り消しにかかる時間を 1 個あたり $O(F)$ とする。

- `rollback_mo_solve(n, queries, state, bucket_size = 0)`
  長さ `n` の配列について、各 `MoQuery(l, r, no)` の半開区間 `[l,r)` を `state` で集計し、`state.output(no)` で答えを保存する。$0\le l\le r\le N$ とする。
  `bucket_size` が 0 以下ならクエリ数と区間長に応じてブロック幅を決める。時間は $O((Q+N\sqrt Q)F)$。幅 $B>0$ を指定したときは $O((N^2/B+QB)F)$。`state` を除く追加領域は $O(Q)$

## 使い方
配列・集計値・履歴を持つ構造体を定義し、そのオブジェクトを `state` として渡す。
次のメンバ関数を実装する。`snapshot()` が返した値を `rollback(saved)` に渡して状態を復元する。

- `reset()`：集計値と履歴を空状態に戻す。
- `add_left(i)`：現在の区間の左端に添字 `i` の要素を追加する。
- `add_right(i)`：現在の区間の右端に添字 `i` の要素を追加する。
- `snapshot()`：現在の状態を復元するための値を返す。
- `rollback(saved)`：`snapshot()` の時点の集計値・履歴へ戻す。`snapshot()` 以降の `add_left` と `add_right` の両方を取り消す必要がある。
- `output(no)`：集計値から求めた答えをクエリ番号 `no` の回答として保存する。集計値と履歴は変更しない。

計算量は `snapshot` と `output` を定数時間としている。
`reset` と `rollback` は定数時間で処理するか、履歴を 1 件ずつ取り消す。
クエリの処理順は入力順とは限らない。

例えば区間最大値なら、保存・復元する状態は最大値1つでよい。

```cpp
struct RangeMax {
    const vector<int> &a;
    vector<int> answers;
    int best = numeric_limits<int>::lowest();

    void reset() { best = numeric_limits<int>::lowest(); }
    void add_left(int i) { best = max(best, a[i]); }
    void add_right(int i) { add_left(i); }
    int snapshot() const { return best; }
    void rollback(int saved) { best = saved; }
    void output(int no) { answers[no] = best; }
};

RangeMax state{a, vector<int>(queries.size())};
rollback_mo_solve(a.size(), queries, state);
```

## 実装上の補足
短い区間は空の状態から直接集計する。残りは左端のブロックごとに右端の昇順で処理する。
次の区間が現在の区間を含むときは、要素の追加回数に応じて状態を引き継ぐか、保存した状態に戻すかを選ぶ。
