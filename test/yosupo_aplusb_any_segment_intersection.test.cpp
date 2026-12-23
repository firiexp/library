#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../geometry/basic/any_segment_intersection.cpp"

using Segment = pair<IntPoint, IntPoint>;

void check(const vector<Segment> &segments) {
    int n = segments.size();
    auto intersect = [&](int i, int j) {
        const auto &[a, b] = segments[i];
        const auto &[c, d] = segments[j];
        return segments_intersect(a, b, c, d);
    };
    bool exists = false;
    for (int i = 0; i < n; ++i)
        for (int j = i + 1; j < n; ++j) exists |= intersect(i, j);
    auto [i, j] = any_segment_intersection(segments);
    if (exists) {
        assert(0 <= i && i < n && 0 <= j && j < n && i != j && intersect(i, j));
    } else {
        assert(i == -1 && j == -1);
    }
}

int main() {
    mt19937 rng(577);
    const long long m = 1000000000000000000LL;
    vector<vector<Segment>> cases{
        {},
        {{{3, 4}, {3, 4}}},
        {{{0, 0}, {6, 6}}, {{0, 6}, {6, 0}}, {{0, 9}, {6, 9}}},
        {{{0, 0}, {12, 12}}, {{0, 5}, {2, 5}}, {{0, 7}, {3, 7}}, {{0, 12}, {12, 0}}},
        {{{-4, 1}, {0, 0}}, {{0, 0}, {5, 2}}},
        {{{-4, 1}, {0, 0}}, {{0, -1}, {0, 1}}, {{0, 2}, {5, 5}}},
        {{{-3, -2}, {5, 2}}, {{1, 0}, {1, 0}}},
        {{{-3, -2}, {5, 2}}, {{1, -1}, {1, -1}}},
        {{{2, 2}, {2, 2}}, {{2, 2}, {2, 2}}},
        {{{2, -4}, {2, 4}}, {{2, 3}, {2, -3}}},
        {{{2, -4}, {2, -2}}, {{2, -1}, {2, -1}}, {{2, 0}, {2, 0}}, {{2, 1}, {2, 4}}},
        {{{1, -3}, {1, 6}}, {{1, 6}, {1, 8}}},
        {{{1, -3}, {1, 6}}, {{1, 4}, {1, 4}}},
        {{{-1, 2}, {4, 3}}, {{4, 3}, {-1, 2}}},
        {{{-4, -4}, {4, 4}}, {{-1, -1}, {8, 8}}},
        {{{-m, -m}, {m, m}}, {{-m, m}, {m, -m}}},
        {{{-m, -m}, {m, m - 1}}, {{-m + 1, -m + 1}, {m - 1, m - 2}}},
        {{{-m, -m}, {m, m - 1}}, {{-m + 1, -m + 1}, {m, m}}},
        {{{-m, m}, {m, -m + 1}}, {{-m + 1, m - 1}, {-m + 1, m - 1}}},
        {{{-m, -m}, {m, m - 1}}, {{m - 1, m - 1}, {m - 1, m}}},
        {{{-m, -m}, {m, m - 1}}, {{m - 1, m - 2}, {m - 1, m}}},
    };
    for (long long y : {-m, m - 2}) {
        vector<Segment> parallel;
        for (int k = 0; k <= 16; k += 2)
            parallel.push_back({{-m + k, y}, {m - 16 + k, y + 2}});
        parallel.push_back({{1, y + 1}, {1, y + 1}});
        cases.push_back(parallel);
        parallel.back() = {{0, y + 1}, {0, y + 1}};
        cases.push_back(parallel);
    }
    for (auto &segments : cases) {
        for (int t = 0; t < 12; ++t) {
            shuffle(segments.begin(), segments.end(), rng);
            for (auto &[a, b] : segments) if (rng() % 2) swap(a, b);
            check(segments);
        }
    }

    vector<IntPoint> grid;
    for (int x = -1; x <= 1; ++x)
        for (int y = -1; y <= 1; ++y) grid.push_back({x, y});
    vector<Segment> choices;
    for (auto a : grid) for (auto b : grid) if (!(b < a)) choices.emplace_back(a, b);
    for (int i = 0; i < (int)choices.size(); ++i)
        for (int j = i; j < (int)choices.size(); ++j)
            for (int k = j; k < (int)choices.size(); ++k) check({choices[i], choices[j], choices[k]});

    const long long bounds[] = {-m, -m + 1, -1, 0, 1, m - 1, m};
    for (int t = 0; t < 6000; ++t) {
        vector<Segment> segments(rng() % 24);
        auto coordinate = [&]() -> long long {
            if (t % 3 == 0) return bounds[rng() % 7];
            return int(rng() % 21) - 10;
        };
        for (int i = 0; i < (int)segments.size(); ++i) {
            auto &[a, b] = segments[i];
            a = {coordinate(), coordinate()};
            b = {coordinate(), coordinate()};
            if (t % 3 == 2) {
                a.y = 3 * i + a.x / 2;
                b.y = 3 * i + b.x / 2;
            }
        }
        if (segments.size() >= 2 && t % 6 == 5) swap(segments.front().second, segments.back().second);
        shuffle(segments.begin(), segments.end(), rng);
        check(segments);
    }

    for (int count : {511, 512, 513, 1025}) {
        for (long long span : {(1LL << 32) - 1, 1LL << 32, (1LL << 32) + 1, 2 * m - 10}) {
            vector<Segment> segments;
            for (int i = 0; i < count; ++i) {
                long long x = -m + (long long)(__int128(i) * span / (count - 1));
                segments.push_back({{x + 2, i * 2 + 1}, {x, i * 2}});
            }
            shuffle(segments.begin(), segments.end(), rng);
            check(segments);
            segments[0] = {{-m, -10}, {m, -6}};
            segments[count / 2] = {{m, -10}, {-m, -6}};
            check(segments);
        }
    }
    vector<Segment> barriers;
    for (int i = 0; i < 1024; ++i) barriers.push_back({{0, i + 1}, {100, i + 1}});
    barriers[0] = {{0, 0}, {m, 2000}};
    barriers[512] = {{1, 2000}, {m, 0}};
    check(barriers);
    for (auto &[a, b] : barriers) {
        swap(a.x, a.y);
        swap(b.x, b.y);
    }
    check(barriers);
    const int n = 200000;
    vector<Segment> disjoint;
    for (int i = 0; i < n; ++i) {
        int left = i, right = 3 * n - i;
        int y = 3 * (i % 2 ? n - 1 - i / 2 : i / 2);
        disjoint.push_back({{left, y + left / 2}, {right, y + right / 2}});
    }
    auto answer = any_segment_intersection(disjoint);
    assert(answer == make_pair(-1, -1));
}
