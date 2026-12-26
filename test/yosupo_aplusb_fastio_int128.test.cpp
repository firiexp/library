#define STANDALONE

#define main snippet_main
#include "../snippets/template.cpp"
#undef main
#include <unistd.h>

#undef FIRIEXP_LIBRARY_UTIL_BASIC_FASTIO_CPP
namespace library_io {
#include "../util/basic/fastio.cpp"
}

struct Token {
    string s;
    bool assign(const string &v) { s = v; return true; }
    const string &to_string() const { return s; }
};

struct Number : Token {
    long long v;
    explicit Number(long long x = 0) : v(x) {}
    long long value() const { return v; }
};

struct Range : array<int, 2> {
    int value() const { abort(); }
};

template<class S, class P, class T>
void check_value(S &in, P &out, T expected) {
    T value{};
    in.read(value);
    if (value != expected) abort();
    out.puts(value);
}

template<class S, class P>
void check_values() {
    using I = __int128;
    using U = unsigned __int128;
    rewind(stdin);
    S in;
    P out;
    check_value(in, out, numeric_limits<I>::min());
    check_value(in, out, numeric_limits<I>::max());
    check_value(in, out, numeric_limits<U>::max());
    check_value(in, out, I(0));
    check_value(in, out, U(0));
    check_value(in, out, I(999999999999999LL));
    check_value(in, out, U(1000000000000000LL));
    check_value(in, out, I(-9999999999999999LL));
    check_value(in, out, U(10000000000000000LL));
    check_value(in, out, I(9999999999999999999ULL));
    check_value(in, out, -I(10000000000000000000ULL));
    check_value(in, out, (U(1) << 64) + 1);
    check_value(in, out, numeric_limits<long long>::min());
    check_value(in, out, numeric_limits<unsigned long long>::max());
    check_value(in, out, -42);
    check_value(in, out, true);
    check_value(in, out, 'Z');
    out.puts();
    out.puts(1, -2, 3);
    out.puts_fixed(-1.25, 3);
    out.puts_fixed(7.0, 0);
    out.puts_fixed(0.5);
    out.puts(0.25);
    out.puts_fixed(-numeric_limits<double>::max(), 1024);

    Range a;
    Number n;
    pair<Token, int> p;
    tuple<int, Token, pair<int, int>> tup;
    vector<array<int, 2>> rows(2);
    string text;
    double d;
    long double ld;
    in.read(a, n, p, tup, rows);
    in >> text >> d >> ld;
    out.puts(a, n, p, tup, rows);
    out << text << " ok\n";
    out.puts_fixed(d, 2);
    out.puts_fixed(ld, 18);
}

int main() {
    const string values =
        "-170141183460469231731687303715884105728\n"
        "170141183460469231731687303715884105727\n"
        "340282366920938463463374607431768211455\n"
        "0\n0\n999999999999999\n1000000000000000\n"
        "-9999999999999999\n10000000000000000\n"
        "9999999999999999999\n-10000000000000000000\n18446744073709551617\n"
        "-9223372036854775808\n18446744073709551615\n-42\n1\nZ\n";
    const string objects = "1 2 -3 word 4 9 mid 10 11 5 6 7 8\n" + string((1 << 18) + 7, 'a');
    ostringstream fixed_value;
    fixed_value << fixed << setprecision(1024) << -numeric_limits<double>::max() << '\n';
    const string lines = "\n1 -2 3\n-1.250\n7\n0.500000000000000\n0.250000000000000\n"
                         + fixed_value.str() + objects + " ok\n-1.25\n3.141592653589793238\n";
    FILE *output = tmpfile();
    if (!output || dup2(fileno(output), STDOUT_FILENO) < 0) abort();
    for (int padding : {0, 1024}) {
        FILE *input = tmpfile();
        string data = string(padding, ' ') + values + objects + " -1.25 3.141592653589793238";
        if (!input || fputs(data.c_str(), input) < 0 || fflush(input)) abort();
        if (dup2(fileno(input), STDIN_FILENO) < 0) abort();
        check_values<library_io::Scanner, library_io::Printer>();
        check_values<Scanner, Printer>();
        fclose(input);
    }
    if (fflush(stdout)) abort();
    rewind(output);
    for (int i = 0; i < 4; ++i) {
        for (char c : values + lines) {
            if (fgetc(output) != c) abort();
        }
    }
    if (fgetc(output) != EOF) abort();
    fclose(output);
}
