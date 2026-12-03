---
title: 多次元配列(NdVec)
documentation_of: //util/basic/ndvec.cpp
---

## 説明
多次元配列を 1 次元 `vector` に載せて管理する。

## できること
次元数を $N$、総要素数を $S$ とする。

- `NdVec<T, N> a`
  空の `NdVec` を作る。$O(N)$
- `NdVec<T, N> a(dim, init = T())`
  各次元長 `dim` の配列を作り、全要素を `init` で初期化する。$O(N+S)$
- `void a.assign(dim, init = T())`
  各次元の長さを `dim` に設定し、全要素を `init` で初期化し直す。$O(N+S)$
- `long long a.size()`
  確保した総要素数を返す。$O(1)$
- `long long a.index(i0, i1, ..., i{N-1})`
  多次元添字に対応する1次元の添字を返す。$O(N)$
- `a(i0, i1, ..., i{N-1})`
  その位置の要素を参照する。$O(N)$
- `a.fill(x)`
  全要素を `x` にする。$O(S)$

## 使い方
`dim[k]` を第 `k` 次元の長さとして `NdVec<T, N> a(dim, init);` を作る。
添字は `a(i, j, k)` のように関数呼び出し形式で渡す。

```cpp
NdVec<long long, 3> dp({n, m, k}, -1);
dp(0, 0, 0) = 0;
dp.fill(0);
```

内部では右端の次元を最下位として持つ。
つまり `dim = {a, b, c}` のとき、`index(i, j, k) = (i b + j) c + k` になる。
