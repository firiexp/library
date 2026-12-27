---
title: 固定サイズの半環行列
documentation_of: //math/linear_algebra/squarematrix.cpp
---

## 説明
次数がコンパイル時に決まる正方行列の和、積、累乗を求める。係数の加算と乗算には半環 `H` の演算を使う。

## できること
行列の次数 `SIZE` を $S$ とする。左上の $n$ 行 $n$ 列だけを使う場合は $0\le n\le S$ とし、結果の残りの要素は加法単位元になる。累乗の指数 $k$ は非負整数とする。

- `SquareMatrix<H, SIZE> A`
  全要素を加法単位元で初期化する。$O(S^2)$
- `SquareMatrix<H, SIZE>::I(n = SIZE)`
  左上に $n$ 次単位行列を置いた行列を返す。$O(S^2)$
- `A[i]`
  $0$ 始まりで第 $i$ 行への参照を返す。$O(1)$
- `A += B`
  行列 `B` を加える。$O(S^2)$
- `A -= B`
  行列 `B` を引く。独自の半環では係数の符号反転を使う。$O(S^2)$
- `A *= B`
  行列 `B` を右から掛ける。$O(S^3)$
- `A.mul_assign(B, n = SIZE)`
  両行列の左上の $n$ 行 $n$ 列を掛け、積を `A` に代入する。$O(S^2+n^3)$
- `A.pow(k, n = SIZE)`
  左上の $n$ 次正方行列を $k$ 乗する。$k=0$ なら `I(n)` を返す。$O(S^2+n^3\log k)$
- `A.pow_sum(k, n = SIZE)`
  左上の $n$ 次正方行列を $X$ として $(X^k,I+X+\cdots+X^{k-1})$ を返す。$k=0$ なら `I(n)` と零行列を返す。$O(S^2+n^3\log k)$
- `x * A`
  長さ $S$ の行ベクトル `x` に右から `A` を掛けて返す。$O(S^2)$

## 使い方
係数型 `T` の加算と乗算を使うときは `SquareMatrix<SemiRing<T>, SIZE>` と書く。
`dynamic_modint` では行列を作る前に mod を設定し、計算中は変更しない。
`SemiRing` の係数が `modint` または `dynamic_modint` なら、mod が $2^{31}$ を超えても行列の加減算、積、累乗を計算できる。
`x * A` の `x` には `array<T, SIZE>` を使う。`x *= A` で積を `x` に代入できる。
行数と列数を実行時に決める場合は `Matrix` を使う。

独自の半環を使う場合は、`H` に係数型 `T` と積を求める `mul`、和を第 1 引数に書き込む `add`、乗法単位元を返す `one`、加法単位元を返す `zero` を定義する。各関数は `static` とする。
`pow_sum` は減算や逆元を使わないので、min-plus 半環でも使える。

## 例
min-plus 半環では加算に最小値、乗算に和を使う。到達不能を表す値は扱う有限の経路長より大きく取る。

```cpp
struct MinPlus {
    using T = long long;
    static T zero() { return 1LL << 60; }
    static T one() { return 0; }
    static T mul(T a, T b) { return a == zero() || b == zero() ? zero() : a + b; }
    static void add(T &a, T b) { a = std::min(a, b); }
};

SquareMatrix<MinPlus, 100> a;
a[0][1] = 2;
a[1][2] = 3;
auto b = a.pow(2, 3);  // b[0][2] = 5
```

## 実装上の補足
二分累乗法で 2 枚の行列を交互に使い、各ステップでは指定した範囲だけを更新する。
`modint` や `dynamic_modint` を `SemiRing` で使うときは、左辺の非零要素が少なければ零要素の乗算を省く。
