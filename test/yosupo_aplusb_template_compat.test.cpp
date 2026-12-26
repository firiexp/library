#define STANDALONE

#define main snippet_main
#include "../snippets/template.cpp"
#undef main

#include "../util/basic/makev.cpp"
#include "../util/basic/ifloor.cpp"
#include "../util/basic/fastio.cpp"
#include "../math/modular/modint.cpp"
#include "../math/modular/modint_arbitrary.cpp"

int main() {
    auto grid = make_v(2, 3, 5LL);
    assert(grid.size() == 2 && grid[0].size() == 3 && grid[1][2] == 5);
    assert(chmin(grid[0][0], 2LL) && !chmin(grid[0][0], 4LL) && grid[0][0] == 2);
    assert(chmax(grid[0][1], 9LL) && !chmax(grid[0][1], 9LL) && grid[0][1] == 9);
    assert(ifloor(-7, 3) == -3 && iceil(-7, 3) == -2);

    dynamic_mint::set_mod(1000000007);
    mint m = -1;
    dynamic_mint dm = -2;
    pair<int, string> p{3, "hi"};
    tuple<int, char, bool> tup{7, 'x', true};
    vector<pair<int, int>> vp{{1, 2}, {3, 4}};
    __int128 big = -((__int128)1 << 70);

    ostringstream captured;
    auto *old_buf = cerr.rdbuf(captured.rdbuf());
    dbg(m, dm, p, tup, vp, big);
    cerr.rdbuf(old_buf);

    string out = captured.str();
    if (m.value() != 998244352 || dm.value() != 1000000005 || big >= 0) abort();
#ifdef LOCAL
    assert(out.find("m = 998244352") != string::npos);
    assert(out.find("dm = 1000000005") != string::npos);
    assert(out.find("p = (3, \"hi\")") != string::npos);
    assert(out.find("tup = (7, 'x', true)") != string::npos);
    assert(out.find("vp = [(1, 2), (3, 4)]") != string::npos);
    assert(out.find("big = -1180591620717411303424") != string::npos);
#else
    if (!out.empty()) abort();
#endif
}
