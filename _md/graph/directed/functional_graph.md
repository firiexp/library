---
title: Functional Graph
documentation_of: //graph/directed/functional_graph.cpp
---

## 説明
各頂点の出次数が 1 の有向グラフで、遷移先や 2 頂点の合流時刻を求める。

## できること
頂点数を $N$ とする。

- `FunctionalGraph fg(n)`
  `n` 頂点の関数グラフを作る。$O(N)$
- `FunctionalGraph fg(to)`
  遷移先配列 `to` から構築する。時間・領域 $O(N)$
- `void set_edge(int v, int nxt)`
  `v -> nxt` を設定する。$O(1)$
- `void build()`
  各頂点の遷移先を設定した後、閉路とジャンプ用の表を構築する。時間・領域 $O(N)$
- `int jump(int v, long long k) const`
  `v` から `k` 回遷移した先を返す。$0 \le k \le 2^{63}-1$。最悪 $O(\log N)$
- `int distance(int s, int t) const`
  `s` から `t` への最小遷移回数を返す。到達不能なら `-1`。`t` が閉路上なら $O(1)$、それ以外は $O(\log N)$。追加領域 $O(1)$
- `int meeting_time(int u, int v) const`
  `u, v` から同時に1辺ずつ進み、初めて同じ頂点に到達する時刻を返す。合流時刻は $N-1$ 以下。合流しなければ `-1`。時間 $O(\log N)$、追加領域 $O(1)$
- `bool in_cycle(int v) const`
  `v` が閉路上なら `true`。$O(1)$
- `int cycle_id(int v) const`
  `v` が属する連結成分の閉路番号を返す。$O(1)$
- `int cycle_size(int v) const`
  `v` が流れ込む閉路の長さを返す。$O(1)$
- `int steps_to_cycle(int v) const`
  `v` から閉路に入るまでの遷移回数を返す。$O(1)$
- `int cycle_vertex(int v) const`
  `v` から進んで最初に到達する閉路頂点を返す。$O(1)$
- `int cycle_index(int v) const`
  `cycle_vertex(v)` の閉路内での 0 始まりの位置を返す。$O(1)$
- `const vector<int> &cycle(int id) const`
  閉路 `id` の頂点列を返す。辺の向き順に並ぶ。$O(1)$

## 使い方
各頂点の遷移先を `set_edge` で入れてから `build()` を呼ぶ。
辺を変更した後は再び `build()` を呼ぶ。

```cpp
FunctionalGraph fg(n);
for (int v = 0; v < n; ++v) {
    fg.set_edge(v, to[v]);
}
fg.build();

int x = fg.jump(v, k);
int len = fg.cycle_size(v);
int t = fg.meeting_time(u, v);
if (t != -1) {
    int meeting_vertex = fg.jump(u, t);
}
```

従来の公開配列に対応する関数は次のとおり。`LOG` と `up` は廃止した。

| 旧 API | 現在の API |
|---|---|
| `comp_id[v]` | `cycle_id(v)` |
| `cycle_pos[v]` | `cycle_index(v)` |
| `cycle_len[v]` | `cycle_size(v)` |
| `dist_to_cycle[v]` | `steps_to_cycle(v)` |
| `cycle_entry[v]` | `cycle_vertex(v)` |

## 実装上の補足
- 閉路外の頂点を、閉路までの距離を一定の幅で割った余りで分類する。頂点数が最も少ない組にだけ長距離用のダブリング表を作る。
- `cycle(id)` の先頭の頂点は実装に依存する。
