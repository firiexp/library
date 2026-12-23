---
title: 倍数の総和変換とGCD畳み込み
documentation_of: //math/convolution/gcd_transform.cpp
---

## 説明
各添字 $i$ について、$i$ の正の倍数を添字に持つ係数の総和を求める。
この変換とメビウス反転を使って GCD 畳み込みを計算する。

## できること
$n$ を変換では `v.size()`、畳み込みでは `max(a.size(), b.size())` とする。
計算量には素数の列挙を含む。

- `void gcd_transform(vector<T>& v)`
  $i\geq 1$ について `v[i]` を $\sum_{k\geq 1,\,ik<n}v_{ik}$ に置き換える。`v[0]` は変えない。$O(n\log\log n)$
- `void gcd_itransform(vector<T>& v)`
  `gcd_transform` の逆変換を行う。`v[0]` は変えない。$O(n\log\log n)$
- `vector<T> gcd_convolution(vector<T> a, vector<T> b)`
  $c_k=\sum_{i,j\geq 1,\,\gcd(i,j)=k}a_i b_j$ を長さ $n$ の配列で返す。範囲外の係数は $0$ とする。時間 $O(n\log\log n)$、領域 $O(n)$

## 使い方
順変換には係数型 `T` の `+=`、逆変換には `-=` を使う。加法は可換とし、逆変換には加法の逆元が必要。
畳み込みでは両方に加えて `*=` を使い、`T()` と `T(0)` が加法単位元を表すものとする。
乗法は加法に対して分配的とする。積は `a[i]`、`b[j]` の順に計算し、乗法の可換性は不要。
途中の値も `T` の範囲に収める。

畳み込みでは入力の 0 番を無視し、出力の 0 番を $0$ とする。
両入力が空なら空配列、一方の長さが 1 以下なら長さ $n$ の零列を返す。
入力列を再利用しない場合は、`gcd_convolution(move(a), move(b))` でコピーを省ける。

```cpp
auto c = gcd_convolution(vector<long long>{0, 2, 3}, vector<long long>{0, 5, 7, 11});
```

返り値は `{0, 94, 21, 0}`。

## 実装上の補足
最大添字までの素数を `get_prime` で列挙し、最大添字の平方根を超える素数の寄与は読み出す区間ごとにまとめる。
固定 mod の `modint` では AVX2 が使えるときに小さい素数の処理をベクトル化する。
畳み込みでは短い入力の長さに合わせて積と逆変換の範囲を絞る。
