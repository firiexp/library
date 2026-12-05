#define STANDALONE

#include <cassert>
#include <type_traits>
#include <vector>
using namespace std;

#include "../util/basic/makev.cpp"
#include "../util/basic/makev.cpp"

struct Value {
    int key;
    int writes = 0;

    Value &operator=(const Value &other) {
        key = other.key;
        ++writes;
        return *this;
    }
};

struct MinValue : Value {
    bool operator<(const MinValue &other) const { return key < other.key; }
};

struct MaxValue : Value {
    bool operator>(const MaxValue &other) const { return key > other.key; }
};

int main() {
    MinValue low{5};
    static_assert(is_same_v<decltype(chmin(low, low)), bool>);
    bool smaller = chmin(low, MinValue{3});
    bool tied_low = chmin(low, MinValue{3});
    bool larger = chmin(low, MinValue{7});
    assert(smaller && !tied_low && !larger && low.key == 3 && low.writes == 1);

    MaxValue high{5};
    static_assert(is_same_v<decltype(chmax(high, high)), bool>);
    bool greater = chmax(high, MaxValue{7});
    bool tied_high = chmax(high, MaxValue{7});
    bool lesser = chmax(high, MaxValue{3});
    assert(greater && !tied_high && !lesser && high.key == 7 && high.writes == 1);
}
