---
title: Slope Trick
documentation_of: //datastructure/cht/slope_trick.cpp
---

## 説明
下に凸な区分線形関数 $f$ に $|x-a|$ や $\max(a-x,0)$ を加えたり、$f$ を平行移動したりできる。

## できること
重複を含む折れ点の数を $K$ とする。`INF` は `numeric_limits<T>::max() / 4` を表す。

- `SlopeTrick<T> st`
  関数 `f(x) = 0` で初期化する。$O(1)$
- `query()`
  最小値を取る区間 `[lx, rx]` と最小値 `min_f` を持つ `Query` を返す。左端がなければ `lx = -INF`、右端がなければ `rx = INF` とする。$O(1)$
- `add_all(a)`
  `f(x) += a`。$O(1)$
- `add_a_minus_x(a)`
  `f(x) += max(a - x, 0)`。償却 $O(\log K)$
- `add_x_minus_a(a)`
  `f(x) += max(x - a, 0)`。償却 $O(\log K)$
- `add_abs(a)`
  関数に $|x-a|$ を加える。償却 $O(\log K)$
- `clear_right()`
  関数を $f(x)=\min_{y\leq x}f(y)$ に置き換える。1 回あたり $O(K)$、償却 $O(1)$
- `clear_left()`
  関数を $f(x)=\min_{y\geq x}f(y)$ に置き換える。1 回あたり $O(K)$、償却 $O(1)$
- `shift(a, b)`
  関数を $f(x)=\min_{x-b\leq y\leq x-a}f(y)$ に置き換える。`a <= b` を前提とする。$O(1)$
- `shift(a)`
  `f(x) = f(x - a)` にする。$O(1)$
- `eval(x)`
  $f(x)$ を返す。キャッシュがなければ最大 8 回まで直接計算し、続けて呼ぶとキャッシュを作る。
  直接計算は $O(K)$。キャッシュは通常 $O(K\log K)$ で作り、前回の構築後に折れ点を加える操作を 1 回だけ行った場合は $O(K)$ で更新する。構築後の評価は $O(\log K)$
- `merge(other)`
  別のオブジェクト `other` の関数を $f$ に加え、`other` を定数関数 $0$ に戻す。操作前の折れ点数をそれぞれ $K_1,K_2$ とすると、償却 $O(\min(K_1,K_2)\log(K_1+K_2))$

## 使い方
`T` には符号付き整数型か浮動小数点数型を使う。浮動小数点数には有限値を指定する。移動量の累計、折れ点の座標、更新中の最小値、`eval` の返り値が収まる型を選ぶ。
平行移動の後に折れ点を加えるときは、その座標から対応する側の累計移動量を引いた値も `T` に収まるようにする。

左右の折れ点を持つヒープ `L`、`R` を直接変更したときは、`eval_cache_valid = false` としてキャッシュを無効にする。

```cpp
SlopeTrick<long long> st;
st.add_abs(5);
st.add_x_minus_a(2);
auto q = st.query();  // q.lx = 2, q.rx = 5, q.min_f = 3
long long y = st.eval(0);  // 5
```

他の CHT・凸最適化との使い分けは[CHT・凸最適化の選び方](../../guides/convex_optimization_guide.html)を参照。

## 実装上の補足
4 分ヒープで折れ点を管理し、`eval` のキャッシュにソート済みの座標と累積和を保存する。
`add_all` の後もキャッシュを使え、64 bit 以下の符号付き整数型では `shift` の後も使える。
浮動小数点数では、座標の絶対値が大きく累積和があふれるおそれがあるときは、回数によらず直接計算する。
