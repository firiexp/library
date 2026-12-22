---
title: ローリングハッシュの共通処理
documentation_of: //string/rolling_hash/rolling_hash_common.cpp
---

## 説明
`RollingHash<M>` と `RollingHashUll` の共通処理をまとめた内部実装。

## できること
接頭辞のハッシュと base の冪を管理し、区間のハッシュ、連結後のハッシュ、最長共通接頭辞長を求める。
`Repeat` は同じ値を繰り返した列のハッシュを求める。

## 使い方
mod を指定する場合は `RollingHash<M>`、mod $2^{61}-1$ を使う場合は `RollingHashUll` を使う。
