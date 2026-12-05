#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../util/misc/dice.cpp"
#include "../util/misc/dice.cpp"

template<class T>
array<T, 6> faces(const Dice<T>& die) {
    return {die.u, die.f, die.r, die.l, die.b, die.d};
}

int main() {
    const Dice standard;
    assert((faces(standard) == array<int, 6>{1, 2, 3, 4, 5, 6}));
    auto check_turn = [&](auto turn, array<int, 6> expected) {
        Dice pose = standard;
        (pose.*turn)();
        assert(faces(pose) == expected);
        assert(!(pose == standard));
        for (int i = 0; i < 3; ++i) (pose.*turn)();
        assert(pose == standard);
    };
    check_turn(&Dice<>::gof, {5, 1, 3, 4, 6, 2});
    check_turn(&Dice<>::gob, {2, 6, 3, 4, 1, 5});
    check_turn(&Dice<>::gor, {4, 2, 1, 6, 5, 3});
    check_turn(&Dice<>::gol, {3, 2, 6, 1, 5, 4});
    check_turn(&Dice<>::spinl, {1, 3, 5, 2, 4, 6});
    check_turn(&Dice<>::spinr, {1, 4, 2, 5, 3, 6});

    const array<array<int, 3>, 6> normals{{
        {0, 0, 1}, {0, -1, 0}, {1, 0, 0}, {-1, 0, 0}, {0, 1, 0}, {0, 0, -1}
    }};
    set<array<int, 6>> expected;
    for (int top = 1; top <= 6; ++top) for (int front = 1; front <= 6; ++front) {
        if (top == front || top + front == 7) continue;
        auto [x, y, z] = normals[top - 1];
        auto [a, b, c] = normals[front - 1];
        array<int, 3> right_normal{y * c - z * b, z * a - x * c, x * b - y * a};
        auto it = find(normals.begin(), normals.end(), right_normal);
        assert(it != normals.end());
        int right = int(it - normals.begin()) + 1;
        array<int, 6> pose{top, front, right, 7 - right, 7 - front, 7 - top};
        assert(faces(Dice(top, front)) == pose);
        expected.insert(pose);
    }
    auto poses = standard.orientations();
    assert(poses.size() == 24);
    set<array<int, 6>> actual;
    for (const auto& pose : poses) actual.insert(faces(pose));
    assert(actual == expected && actual.size() == 24);

    const Dice<string> marked("T", "x", "x", "x", "x", "x");
    map<array<string, 6>, int> counts;
    for (const auto& pose : marked.orientations()) ++counts[faces(pose)];
    assert(counts.size() == 6);
    for (const auto& [pose, count] : counts) assert(count == 4);
    const Dice same(8, 8, 8, 8, 8, 8);
    auto repeated = same.orientations();
    assert(repeated.size() == 24);
    for (const auto& pose : repeated) assert(pose == same);
}
