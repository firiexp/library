#define STANDALONE

#include <bits/stdc++.h>
using namespace std;
#include "../string/trie/active_pattern_matcher.cpp"
#include "../string/trie/active_pattern_matcher.cpp"

inline long long oracle(const vector<string> &patterns, const vector<long long> &weight, const string &text) {
    long long answer = 0;
    for (int id = 0; id < (int)patterns.size(); ++id) {
        for (int i = 0; i + patterns[id].size() <= text.size(); ++i) {
            if (text.compare(i, patterns[id].size(), patterns[id]) == 0) answer += weight[id];
        }
    }
    return answer;
}

int main() {
    ActivePatternMatcher<3, 'a'> empty({});
    assert(empty.query("") == 0 && empty.query("abc") == 0);
    ActivePatternMatcher<3, 'a'> roots({"", ""});
    roots.set_weight(0, 3);
    roots.set_weight(1, -2);
    assert(roots.query("") == 1 && roots.query("abc") == 4);
    roots.set_weight(0, 0);
    assert(roots.query("a") == -4);
    ActivePatternMatcher<3, 'a'> limits({"a", "b", "a"});
    for (long long weight : {LLONG_MIN, LLONG_MAX, 0LL}) {
        limits.set_weight(0, weight);
        assert(limits.query("a") == weight && limits.query("") == 0);
    }
    limits.set_weight(0, LLONG_MAX);
    limits.set_weight(1, -LLONG_MAX);
    assert(limits.query("aabb") == 0);
    string balanced = string(100, 'a') + string(100, 'b');
    assert(limits.query(balanced) == 0);
    limits.set_weight(2, LLONG_MIN);
    assert(limits.query("aa") == -2);
    assert(limits.query(balanced.substr(0, 100)) == -100);
    limits.set_weight(0, 0);
    limits.set_weight(1, 0);
    assert(limits.query("abbbbbbbb") == LLONG_MIN);
    limits.set_weight(2, LLONG_MAX);
    assert(limits.query("bbbbbbbba") == LLONG_MAX);
    const long long bound = 2000000000000000000LL;
    ActivePatternMatcher<3, 'a'> wide({"a", "a", "a", "a", "a", "b", "b", "b", "b", "b"});
    for (int id = 0; id < 10; ++id) wide.set_weight(id, id < 5 ? bound : -bound);
    assert(wide.query("ab") == 0 && wide.query("ba") == 0);
    wide.set_weight(0, bound - 1);
    assert(wide.query("ab") == -1);
    assert(wide.query(balanced) == -100);
    wide.set_weight(0, -bound);
    assert(wide.query("ab") == -2 * bound);
    wide.set_weight(0, bound);
    assert(wide.query("ab") == 0);
    ActivePatternMatcher<3, 'a'> accumulated({"a", "b"});
    accumulated.set_weight(0, bound);
    accumulated.set_weight(1, -bound);
    assert(accumulated.query("aaaaabbbbb") == 0);
    assert(accumulated.query("bbbbbaaaaa") == 0);
    mt19937 rng(285);
    auto random_string = [&](int maximum) {
        string s(rng() % (maximum + 1), 'a');
        for (char &c : s) c += rng() % 3;
        return s;
    };
    for (int trial = 0; trial < 1000; ++trial) {
        vector<string> patterns(rng() % 16);
        for (auto &s : patterns) s = random_string(8);
        vector<long long> weight(patterns.size());
        ActivePatternMatcher<3, 'a'> matcher(patterns);
        for (int step = 0; step < 50; ++step) {
            if (!patterns.empty()) {
                int id = rng() % patterns.size();
                weight[id] = int(rng() % 21) - 10;
                matcher.set_weight(id, weight[id]);
            }
            string text = random_string(30);
            assert(matcher.query(text) == oracle(patterns, weight, text));
            assert(matcher.query("") == oracle(patterns, weight, ""));
        }
    }
    vector<string> alphabet{string(2000, char(255)), "", string(2, char(255)), string(1, char(128))};
    ActivePatternMatcher<128, 128> bytes(alphabet);
    vector<long long> weights{8, -1, 3, -100};
    for (int i = 0; i < int(weights.size()); ++i) bytes.set_weight(i, weights[i]);
    for (int i : {0, 1, 2003, 2004, 2005, 2015, 4096}) {
        string text = string(i, char(255)) + char(128);
        assert(bytes.query(text) == oracle(alphabet, weights, text));
    }
    ActivePatternMatcher<1, 'a'> deep({"", "a", string(200000, 'a')});
    deep.set_weight(0, -1);
    deep.set_weight(1, 2);
    deep.set_weight(2, 5);
    assert(deep.query(string(200001, 'a')) == 200010);
    vector<string> nested;
    for (int i = 0; i <= 1000; ++i) nested.emplace_back(i, 'a');
    ActivePatternMatcher<1, 'a'> many(nested);
    for (int i = 0; i <= 1000; ++i) many.set_weight(i, 1);
    assert(many.query(string(100000, 'a')) == 1001LL * 100001 - 1000LL * 1001 / 2);
}
