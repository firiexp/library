---
title: 配列内の全ての要素の逆元
documentation_of: //math/modular/batch_inverse.cpp
---

## 説明
modint の配列について、全要素の逆元をまとめて求める。
逆元の計算を1回にまとめ、残りを乗算で求める。

## できること
- `vector<Mint> batch_inverse(const vector<Mint>& a)`
  `a[i].inv()` を入力と同じ順序で返す。長さを $N$、mod を $p$ として $O(N+\log p)$

## 使い方
固定 MOD または実行時 MOD の modint を別途読み込み、その配列を渡す。各要素は mod と互いに素である必要がある。

```cpp
vector<modint<17>> a = {2, 3, 4};
auto inverse = batch_inverse(a);  // {9, 6, 13}
```

## 実装上の補足
出力用配列に累積積を保持し、全体の逆元を1回だけ求めて後ろから埋めるため、出力以外の追加領域を使わない。
