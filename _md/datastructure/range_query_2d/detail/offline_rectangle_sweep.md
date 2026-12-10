---
title: オフライン長方形クエリの共通処理
documentation_of: //datastructure/range_query_2d/detail/offline_rectangle_sweep.cpp
---

## 説明
[長方形加算点取得](../rectangle_add_point_get.cpp.html) と [点加算長方形和](../point_add_rectangle_sum.cpp.html) が使う内部実装。
操作列を登録順で分割統治し、前半の加算が後半のクエリに与える寄与を平面走査で集計する。
