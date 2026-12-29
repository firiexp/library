---
title: 約数の総和変換とLCM畳み込み
documentation_of: //math/convolution/lcm_transform.cpp
---

## 説明
各添字の約数にある係数の総和を求める変換と、その逆変換を扱う。
加えて、変換後の各成分の積を逆変換する LCM 畳み込みを扱う。

## できること
変換では最後の添字を $N$ とし、$N$ は `int` に収まるものとする。畳み込みでは $N=\mathtt{limit}$ とする。
添字は1から使う。変換は0番を変更せず、畳み込みは入力の0番を無視して出力の0番を0にする。
以下の計算量は素数の列挙を含み、係数の演算を $O(1)$ とする。

- `void lcm_transform(vector<T>& v)`
  $v_k\gets\sum_{d\mid k}v_d$ に更新する。時間 $O(N\log\log N)$、追加領域 $O(N)$
- `void lcm_itransform(vector<T>& v)`
  `lcm_transform` の逆変換を行う。時間 $O(N\log\log N)$、追加領域 $O(N)$
- `vector<T> lcm_convolution(const vector<T>& a, const vector<T>& b, int limit)`
  $c_k=\sum_{i,j\geq1,\ \operatorname{lcm}(i,j)=k}a_i b_j$ を $1\leq k\leq N$ について求め、長さ $N+1$ の列を返す。時間 $O(N\log\log N)$、領域 $O(N)$

## 使い方
順変換には `+=`、逆変換には `-=` を使う。畳み込みには両方に加えて `*=` とコピー代入が必要で、`T()` が 0 を表すものとする。
負の係数と `modint` にも対応する。整数型では途中の値も型の範囲に収める必要がある。

畳み込みの `limit` は 0 以上とする。不足する入力係数は 0 として扱う。

```cpp
vector<long long> a{0, 0, 2}, b{0, 0, 0, 3};
auto c = lcm_convolution(a, b, 6); // {0, 0, 0, 0, 0, 0, 6}
auto d = lcm_convolution(a, b, 5); // {0, 0, 0, 0, 0, 0}
```

## 実装上の補足
素数 $p$ ごとに $i$ の昇順で `v[i*p] += v[i]` を行う。逆変換では降順に減算する。
係数をコピーできる大きな配列では更新先を区切り、後ろの区間から処理する。各区間が参照する先頭部分を作業用配列に写し、素数ごとに必要な更新を再現する。

畳み込みでは $\operatorname{lcm}(i,j)\le ij$ より、入力の最大添字の積と `limit` の小さい方まで変換すればよい。同じ配列を両方の引数に渡すと順変換は 1 回で済む。
