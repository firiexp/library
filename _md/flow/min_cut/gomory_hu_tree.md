---
title: 全頂点対最小カット(Gomory–Hu木)
documentation_of: //flow/min_cut/gomory_hu_tree.cpp
---

## 説明
無向容量グラフの全頂点対の最小カット値を、元の頂点番号を持つ重み付き木にまとめる。
木上の2頂点間のパスにある最小の辺重みが、元のグラフでの最小カット値となる。
同じグラフで多数の頂点対の最小カットクエリを処理する場合に使う。

## できること
頂点数 `n` を $N$、入力辺数を $M$ とする。容量型 `T` には各頂点対の最小カット値が収まる符号付き整数型を使う。
自己ループと容量 $0$ の辺を除いて二重頂点連結成分に分ける。
このうち、最大流を計算する成分 $i$ の頂点数を $V_i$、多重辺をまとめた後の辺数を $E_i$ とする。
以下では1語のビット数を $\Theta(\log N)$ とする。

- `GomoryHuTree<T>::Edge{u, v, capacity}`
  頂点 `u` と `v` を結ぶ容量 `capacity` の無向辺を作る。容量は非負とする。
- `GomoryHuTree<T = long long> tree(n, edges)`
  無向辺の列 `edges` から木を構築する。$N \ge 1$ とし、木の辺数と分解対象の辺数はそれぞれ2倍しても `int` に収まる必要がある。最悪時間 $O(N\log N+M+\sum_i E_i V_i^3)$、作業領域 $O(N+M)$、構築後の保持領域 $O(N)$
- `const vector<Edge>& edges() const`
  木の $N-1$ 本の辺を重み `capacity` の昇順に並べた列を返す。$O(1)$
- `T min_cut(int u, int v) const`
  異なる2頂点間の最小カット値を返す。GCC・Clang では $O(1)$、それ以外では $O(\log N)$
- `vector<bool> min_cut_side(int u, int v) const`
  異なる2頂点を分ける最小カットを1つ選び、`u` 側の頂点を `true` とする長さ $N$ の列を返す。時間・追加領域ともに $O(N)$

## 使い方
```cpp
using CutTree = GomoryHuTree<long long>;
vector<CutTree::Edge> input{ {0, 1, 3}, {1, 2, 4}, {0, 2, 2} };
CutTree tree(3, input);
long long value = tree.min_cut(0, 2);
auto side = tree.min_cut_side(0, 2);
const auto& weighted_tree = tree.edges();
```

この例の最小カット値は $5$。元の辺のうち `side[u] != side[v]` となる辺がカットを構成する。多重辺の容量は1本ずつ加算する。

## 実装上の補足
2頂点の成分と単純閉路では木を直接作り、残る3頂点以上の成分では多重辺をまとめる。
どの頂点対でも一方の頂点を単独にするカットが最小と判定できた成分では星形の木を作り、それ以外では無向版 `Dinic` を使う。
木の辺を重い順に結合して頂点を並べ、区間最小値クエリでカットに対応する辺を求める。
