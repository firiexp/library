---
title: 1点更新付きMo
documentation_of: //util/offline/mo_with_updates.cpp
---

## 説明
1点更新を含む配列への区間クエリをオフラインで処理する。

## できること
配列長を $N$、クエリ数を $Q$、クエリの最大時刻を $T$ とする。
各コールバックは $O(1)$ 時間で処理できるとする。

- `MoUpdateQuery(l, r, t, no)`
  先頭から `t` 件の更新を適用した時点の半開区間 `[l, r)` のクエリを作る。`no` はクエリ番号。$O(1)$
- `void mo_with_updates_solve(n, queries, add, erase, apply, undo, output, bucket_size = 0)`
  左右の端で共通の `add(i)` と `erase(i)` を使う。クエリを並べ替えて区間と時刻を移動し、各回答時に `output(no)` を呼ぶ。既定では時間 $O(Q+N\sqrt Q+(N^2TQ^2)^{1/3}+T)$、作業領域 $O(Q)$
- `void mo_with_updates_solve(n, queries, add_left, add_right, erase_left, erase_right, apply, undo, output, bucket_size = 0)`
  左端と右端で別々の追加・削除操作を指定する。計算量は左右共通の形式と同じ。

## 使い方
配列と集計は更新前の時刻 `0`、空区間 `[0, 0)` から始める。各クエリは `0 <= l <= r <= n`、`t >= 0` を満たすものとする。

- `add(i)`・`erase(i)`（左右別なら `add_left`・`add_right`・`erase_left`・`erase_right`）：添字 `i` の要素を区間に追加するか、区間から削除する。
- `apply(k, l, r)`・`undo(k, l, r)`：0始まりの `k` 番目の更新を適用・取り消し、配列を更新する。更新位置が現在の区間 `[l, r)` に含まれる場合は集計も更新する。
- `output(no)`：現在の集計結果をクエリ番号 `no` の回答として保存する。

`bucket_size` を省略するか $0$ 以下にすると、両端と時刻の分布に応じて処理順を決める。
正の値 $B$ を指定すると、幅 $B$ のブロックを使う。幅を指定した場合、並べ替えは $O(Q\log Q)$ 時間、作業領域は $O(Q)$、両端の移動は合計 $O(QB+N^2/B)$ 回、時刻の移動は合計 $O(T(1+N/B)^2)$ 回。

配列の値と更新値を `swap` しておくと、`apply` と `undo` を同じ処理で書ける。

```cpp
vector<int> a{2, 5, 1};
vector<pair<int, int>> updates = { {1, 8}, {1, 3} };
vector<MoUpdateQuery> queries = { {0, 2, 1, 0}, {1, 3, 2, 1} };
vector<long long> ans(queries.size());
long long sum = 0;
auto add = [&](int i) { sum += a[i]; };
auto erase = [&](int i) { sum -= a[i]; };
auto change = [&](int k, int l, int r) {
    auto &[pos, value] = updates[k];
    if (l <= pos && pos < r) sum += (long long)value - a[pos];
    swap(a[pos], value);
};
mo_with_updates_solve(a.size(), queries, add, erase, change, change,
                      [&](int no) { ans[no] = sum; });  // ans = {10, 4}
```

## 実装上の補足
各クエリでは時刻を合わせてから両端を動かす。
幅を指定すると左端のブロック、右端のブロック、時刻の順にソートし、後の2項目を蛇行順にたどる。

既定ではクエリを3次元の点 $(l,r,t)$ とみなし、座標の範囲を中央で二分する。
両端と時刻の幅をそれぞれ $x,y,z$ とし、$wz>(x+y)/2$ なら時刻、それ以外は幅の広い方の端点で分ける。
$w$ は $\sqrt{N/\max(1,T)}$ を $[1,3]$ に収めた値で、時刻の尺度 $wT$ を $N$ と $T$ の幾何平均に近づける。
更新1回で値の交換に加えて集計からの削除と追加が必要になることを考慮し、重みを最大3とする。
左右の経路をつなぐときは、両端と時刻の移動回数の和が最小になる向きを選ぶ。最後に移動回数を減らせる隣接クエリを入れ替える。

### 移動回数の上界
$d=\max(x,y,z)$ とする。2点だけの経路も1回の分割とみなす。
分割する軸の幅は $d/6$ 以上で、分けるたびにその軸の幅は半分以下になる。固定長の添字なら並べ替えにかかる時間は $O(Q)$。

始点と終点の時刻を $s,t$ とし、経路の移動回数から $|s-t|$ を引いた値を考える。
2つの経路をつなぐと、この値は各経路の値の和から高々 $O(d)$ 増える。

$d>N$ なら時刻で二分する。つなぐ端同士の時刻差を最小にすると、接続で増える時刻移動は $|s-t|$ の増加分で相殺され、増分は両端の移動にかかる高々 $2N$ 回になる。
移動回数を最小にする向きに変えると、接続時の時刻差が増えた分だけ $|s-t|$ が減る。
時刻差が増えるのは両端の移動を減らした範囲内なので、増分は依然 $O(N)$ である。

$0<h\le N$ に対し、$d\ge h$ の分割は $O(\min(Q,(N/h)^2(1+T/h)))$ 回である。
$d<h$ で分割を打ち切ると、空間を切り分けた各領域には、分割した軸に沿って $h/12$ 以上の幅が残る。
分割回数を $h$ について $0$ から $N$ まで積分すると、$\min(d,N)$ の総和は $O(N\sqrt Q+(N^2TQ^2)^{1/3})$ となる。
始点と終点の時刻差は高々 $T$、初期位置からの移動は $O(N+T)$ である。
