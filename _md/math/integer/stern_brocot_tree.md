---
title: Stern-Brocot木
documentation_of: //math/integer/stern_brocot_tree.cpp
---

## 説明
Stern-Brocot 木で正の有理数と根からの経路を相互に変換する。
祖先や最深共通祖先（LCA）を求めたり、分子と分母に上限を設けて有理数を探索したりできる。

## できること
根は $1/1$ で深さは $0$ とする。
`Node` の `p, q, r, s` は部分木が表す開区間 $(p/q,r/s)$ の両端を定める。右端の $1/0$ は正の無限大を表す。
`Move{Left, x}` と `Move{Right, x}` はそれぞれ左と右に $x$ 歩下る操作を表す。$x$ は非負とする。

分数を渡す操作では分子と分母を正とし、それらの最大値を $H$ とする。
経路を渡す操作では `Move` の個数を $L$ とし、経路が 2 本なら大きい方の個数を使う。

- `Node node`
  根を表す節点を作る。$O(1)$
- `ll num() const`
  節点の分子 $p+r$ を返す。$O(1)$
- `ll den() const`
  節点の分母 $q+s$ を返す。$O(1)$
- `vector<Move> encode_path(ll a, ll b)`
  $a/b$ への経路を、同じ方向の移動をまとめた列で返す。$O(\log H)$
- `Node decode_path(const vector<Move> &path)`
  根から `path` をたどった先の節点を返す。$O(L)$
- `Node apply(Node node, Move move)`
  `node` から `move.dir` の方向へ `move.steps` 歩下った節点を返す。$O(1)$
- `ll depth(const vector<Move> &path)`
  移動の合計歩数を返す。`ancestor_path` が失敗したときの返り値を渡すと `-1` を返す。$O(L)$
- `vector<Move> lca_path(const vector<Move> &a, const vector<Move> &b)`
  2 本の経路を 1 歩ずつ比べたときの最長共通接頭辞を移動列で返す。$O(L)$
- `vector<Move> ancestor_path(const vector<Move> &path, ll k)`
  深さ $k$ の祖先への経路を返す。$k$ が負か `depth(path)` を超えると `{ {Left, -1} }` を返す。$O(L)$
- `Node ancestor(ll a, ll b, ll k)`
  $a/b$ の深さ $k$ の祖先を返す。$k$ が負か $a/b$ の深さを超えると `num()` と `den()` がともに `-1` の節点を返す。$O(\log H)$
- `Node range(ll a, ll b)`
  $a/b$ を根とする部分木の区間を持つ節点を返す。$O(\log H)$
- `Node lca(ll a, ll b, ll c, ll d)`
  $a/b$ と $c/d$ の LCA を返す。$O(\log H)$
- `pair<pair<ll, ll>, pair<ll, ll>> binary_search(ll max_num, ll max_den, Pred pred)`
  分子が `max_num` 以下、分母が `max_den` 以下の正の既約分数のうち、`pred(p, q)` が真になる最大の分数と偽になる最小の分数をこの順に返す。真の分数がなければ左端は `{0, 1}`、偽の分数がなければ右端は `{1, 0}`。2 つの上限の最大値を $N$ として `pred` を $O(\log N)$ 回呼ぶ。`pred` の処理を除いて $O(\log N)$

## 使い方
`SternBrocotTree` 名前空間の関数と型を使う。
経路から節点を求めるときは分子と分母が、深さを求めるときは合計歩数が `ll` に収まるようにする。
`binary_search` の上限はどちらも非負とする。対象の分数を昇順に並べたとき、`pred` が一度偽になったら、それより大きい分数でも偽になるようにする。

```cpp
auto [left, right] = SternBrocotTree::binary_search(5, 5, [](ll p, ll q) {
    return 5 * p <= 7 * q;
}); // left = {4, 3}, right = {3, 2}
```

## 実装上の補足
`ancestor`、`range`、`lca` はユークリッドの互除法で移動回数を求め、経路を保存せずに節点を更新する。
`binary_search` は指数探索と二分探索で同じ方向に進める歩数を求める。`pred` に渡すのは上限内の正の既約分数だけである。
