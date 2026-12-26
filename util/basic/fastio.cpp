#ifndef FIRIEXP_LIBRARY_UTIL_BASIC_FASTIO_CPP
#define FIRIEXP_LIBRARY_UTIL_BASIC_FASTIO_CPP

extern "C" int fileno(FILE *);
extern "C" int isatty(int);

template<class T, class = void> struct FastIoUnsigned {};
template<class T> struct FastIoUnsigned<T, enable_if_t<is_integral_v<T>>>
    : make_unsigned<conditional_t<is_same_v<T, bool>, unsigned, T>> {};
#ifdef __SIZEOF_INT128__
template<> struct FastIoUnsigned<__int128> { using type = unsigned __int128; };
template<> struct FastIoUnsigned<unsigned __int128> : FastIoUnsigned<__int128> {};
#endif

template<int K> struct FastIoTag : FastIoTag<K - 1> {};
template<> struct FastIoTag<0> {};

struct Scanner {
    static constexpr int BUFSIZE = 1 << 17, OFFSET = 64;
    char buf[BUFSIZE + 1];
    int pos = 0, size = 0;
    bool tty = isatty(fileno(stdin)), wide = false;
    string token;

    __attribute__((always_inline)) static unsigned parse8(const char *p) {
        unsigned long long x;
        memcpy(&x, p, 8);
#if defined(__BYTE_ORDER__) && __BYTE_ORDER__ == __ORDER_BIG_ENDIAN__
        x = __builtin_bswap64(x);
#endif
        x -= 0x3030303030303030ULL;
        x = (x * 10 + (x >> 8)) & 0x00ff00ff00ff00ffULL;
        x = (x * 100 + (x >> 16)) & 0x0000ffff0000ffffULL;
        return (unsigned)(x * 10000 + (x >> 32));
    }

    __attribute__((always_inline)) static bool digits8(const char *p) {
        unsigned long long x;
        memcpy(&x, p, 8);
        return !(((x + 0x4646464646464646ULL) | (x - 0x3030303030303030ULL)) & 0x8080808080808080ULL);
    }

    template<class U> __attribute__((noinline)) U read_wide(char c) {
        const char *p = buf + pos - 1;
        U x = 0;
        if (c >= '0' && buf + size - p >= 16 && p[15] >= '0' && digits8(p) && digits8(p + 8)) {
            x = U(parse8(p)) * 100000000 + parse8(p + 8);
            p += 16;
            while (*p >= '0') x = x * 10 + (*p++ & 15);
            pos = int(p - buf) + 1;
        } else {
            while (c >= '0') { x = x * 10 + (c & 15); c = buf[pos++]; }
        }
        return x;
    }

    void load() {
        int len = size - pos;
        memmove(buf, buf + pos, len);
        if (tty) {
            size = len + (fgets(buf + len, BUFSIZE + 1 - len, stdin) ? int(strlen(buf + len)) : 0);
        } else {
            size = len + int(fread(buf + len, 1, BUFSIZE - len, stdin));
            int n = min(size, 1024), spaces = 0, signs = 0;
            for (int i = 0; i < n; ++i) {
                spaces += buf[i] <= ' ';
                signs += buf[i] == '-';
            }
            wide = spaces * 16 < n - signs;
        }
        pos = 0;
        buf[size] = 0;
    }

    void ensure() { if (pos + OFFSET > size) load(); }
    void ensure_tty() { if (pos == size) load(); }
    char next_tty() { ensure_tty(); return buf[pos++]; }
    void skip_spaces() {
        if (tty) {
            ensure_tty();
            while (buf[pos] && buf[pos] <= ' ') { ++pos; ensure_tty(); }
        } else {
            ensure();
            while (buf[pos] && buf[pos] <= ' ') { ++pos; ensure(); }
        }
    }
    char skip() { skip_spaces(); return buf[pos++]; }

    template<class T, class U = typename FastIoUnsigned<remove_cv_t<T>>::type>
    void read(T &x) {
        if (tty) {
            char c = skip();
            bool neg = T(-1) < T(0) && c == '-';
            if (neg) c = next_tty();
            U y = 0;
            while (c >= '0') { y = y * 10 + (c & 15); c = next_tty(); }
            x = neg && y ? -T(y - 1) - 1 : T(y);
            return;
        }
        char c = skip();
        bool neg = T(-1) < T(0) && c == '-';
        if (neg) c = buf[pos++];
        U y = 0;
        if (__builtin_expect(wide, false)) y = read_wide<U>(c);
        else while (c >= '0') { y = y * 10 + (c & 15); c = buf[pos++]; }
        if (neg && y) { x = -T(y - 1) - 1; return; }
        x = T(y);
    }

    void read(char &c) { c = skip(); }
    void read(string &s) {
        s.clear();
        skip_spaces();
        do {
            int start = pos;
            while (pos < size && buf[pos] > ' ') ++pos;
            s.append(buf + start, pos - start);
            if (pos < size) { ++pos; break; }
            load();
        } while (size);
    }
    template<class T, enable_if_t<is_floating_point_v<T>, int> = 0>
    void read(T &x) {
        read(token);
        const char *p = token.data(), *end = p + token.size();
        auto r = from_chars(p, end, x);
        if (r.ec != errc{} || r.ptr != end) __builtin_trap();
    }

    template<class T, size_t I = 0> void read_tuple(T &t) {
        if constexpr (I < tuple_size<T>::value) {
            read(std::get<I>(t));
            read_tuple<T, I + 1>(t);
        }
    }
    template<class T> auto get(T &a, FastIoTag<3>) -> decltype(a.begin(), a.end(), void()) {
        for (auto &x : a) read(x);
    }
    template<class T> auto get(T &x, FastIoTag<2>) -> decltype(declval<const T&>().value(), void()) {
        long long v;
        read(v);
        x = T(v);
    }
    template<class T> auto get(T &t, FastIoTag<1>) -> decltype(tuple_size<T>::value, void()) {
        read_tuple(t);
    }
    template<class T> auto get(T &x, FastIoTag<0>) -> decltype(x.assign(declval<const string&>()), void()) {
        string s;
        read(s);
        if (!x.assign(s)) __builtin_trap();
    }
    template<class T> auto read(T &x) -> decltype(get(x, FastIoTag<3>{})) { get(x, FastIoTag<3>{}); }
    template<class T, class U, class... Ts> void read(T &x, U &y, Ts &...xs) { read(x); read(y, xs...); }
};

struct FastIoDigitTable {
    char num[40000]{};
    constexpr FastIoDigitTable() {
        for (int i = 0; i < 10000; ++i) {
            int x = i;
            for (int j = 3; j >= 0; --j) { num[4 * i + j] = char('0' + x % 10); x /= 10; }
        }
    }
};

struct Printer {
    static constexpr int BUFSIZE = 1 << 17, OFFSET = 64, PRECISION = 15;
    char buf[BUFSIZE];
    int pos = 0;
    bool tty = isatty(fileno(stdout));
    string digits;
    inline static constexpr FastIoDigitTable table{};

    ~Printer() { flush(); }
    void flush() { if (pos) fwrite(buf, 1, pos, stdout); pos = 0; }
    void pc(char c) {
        if (pos > BUFSIZE - OFFSET) flush();
        buf[pos++] = c;
        if (tty && c == '\n') flush();
    }
    void write(const char *p, size_t n) {
        if (tty) {
            for (size_t i = 0; i < n; ++i) pc(p[i]);
            return;
        }
        while (n) {
            if (pos == BUFSIZE) flush();
            size_t k = min(n, size_t(BUFSIZE - pos));
            memcpy(buf + pos, p, k);
            pos += int(k);
            p += k; n -= k;
        }
    }

    void print(const char *s) { write(s, strlen(s)); }
    void print(const string &s) { write(s.data(), s.size()); }
    void print(char c) { pc(c); }
    void print(bool b) { pc(char('0' + b)); }

    void write4(char *p, unsigned x) { memcpy(p, table.num + 4 * x, 4); }
    void write8(char *p, unsigned x) { write4(p, x / 10000); write4(p + 4, x % 10000); }
    char *top(char *p, unsigned x) {
        if (x >= 1000) { write4(p, x); return p + 4; }
        if (x >= 100) { memcpy(p, table.num + 4 * x + 1, 3); return p + 3; }
        if (x >= 10) {
            unsigned q = x * 205 >> 11;
            *p++ = char('0' + q);
            x -= q * 10;
        }
        *p = char('0' + x);
        return p + 1;
    }
    char *write32(char *p, unsigned x) {
        if (x >= 100000000) {
            p = top(p, x / 100000000);
            write8(p, x % 100000000);
            return p + 8;
        }
        if (x < 10000) return top(p, x);
        p = top(p, x / 10000);
        write4(p, x % 10000);
        return p + 4;
    }
    __attribute__((noinline)) char *write64(char *p, unsigned long long x) {
        if (x <= 0xffffffffULL) return write32(p, unsigned(x));
        auto hi = x / 100000000;
        if (hi <= 0xffffffffULL) p = write32(p, unsigned(hi));
        else {
            p = write32(p, unsigned(hi / 100000000));
            write8(p, hi % 100000000);
            p += 8;
        }
        write8(p, x % 100000000);
        return p + 8;
    }

    template<class T, class U = typename FastIoUnsigned<T>::type>
    void print(T x) {
        if (pos > BUFSIZE - OFFSET) flush();
        U y = U(x);
        if constexpr (T(-1) < T(0)) {
            if (x < 0) { buf[pos++] = '-'; y = U(0) - y; }
        }
        if (!y) { buf[pos++] = '0'; return; }
        char *p = buf + pos;
        if constexpr (sizeof(U) <= 4) p = write32(p, y);
        else if constexpr (sizeof(U) <= 8) p = write64(p, y);
        else {
            char tmp[3 * sizeof(U)];
            int i = sizeof(tmp);
            while (y >= 10000) {
                i -= 4;
                write4(tmp + i, y % 10000);
                y /= 10000;
            }
            p = top(p, unsigned(y));
            memcpy(p, tmp + i, sizeof(tmp) - i);
            p += sizeof(tmp) - i;
        }
        pos = int(p - buf);
    }

    template<class T, enable_if_t<is_floating_point_v<T>, int> = 0>
    void write_float(T x, int precision) {
        if (precision < 0) __builtin_trap();
        size_t n = size_t(precision) + (sizeof(T) > 8 ? 5120 : 512);
        if (digits.size() < n) digits.resize(n);
        char *p = digits.data();
        auto r = to_chars(p, p + n, x, chars_format::fixed, precision);
        if (r.ec != errc{}) __builtin_trap();
        write(p, r.ptr - p);
    }
    void print_fixed(double x, int precision = PRECISION) { write_float(x, precision); }
    template<class T, enable_if_t<is_floating_point_v<T> && !is_same_v<T, double>, int> = 0>
    void print_fixed(T x, int precision = PRECISION) { write_float(x, precision); }
    template<class T, enable_if_t<is_floating_point_v<T>, int> = 0>
    void print(T x) { write_float(x, PRECISION); }

    template<class T, size_t I = 0> void print_tuple(const T &t) {
        if constexpr (I < tuple_size<T>::value) {
            if constexpr (I > 0) pc(' ');
            print(std::get<I>(t));
            print_tuple<T, I + 1>(t);
        }
    }
    template<class T> auto put(const T &a, FastIoTag<3>) -> decltype(a.begin(), a.end(), void()) {
        bool first = true;
        for (auto &&x : a) {
            if (!first) pc(' ');
            first = false;
            print(x);
        }
    }
    template<class T> auto put(const T &x, FastIoTag<2>) -> decltype(x.value(), void()) { print(x.value()); }
    template<class T> auto put(const T &t, FastIoTag<1>) -> decltype(tuple_size<T>::value, void()) { print_tuple(t); }
    template<class T> auto put(const T &x, FastIoTag<0>) -> decltype(x.to_string(), void()) { print(x.to_string()); }
    template<class T> auto print(const T &x) -> decltype(put(x, FastIoTag<3>{})) { put(x, FastIoTag<3>{}); }

    void puts() { pc('\n'); }
    template<class T, class... Ts> void puts(const T &x, const Ts &...xs) {
        print(x);
        ((pc(' '), print(xs)), ...);
        pc('\n');
    }
    void puts_fixed(double x, int precision = PRECISION) { write_float(x, precision); pc('\n'); }
    template<class T, enable_if_t<is_floating_point_v<T> && !is_same_v<T, double>, int> = 0>
    void puts_fixed(T x, int precision = PRECISION) { write_float(x, precision); pc('\n'); }
};

template<class T> Scanner &operator>>(Scanner &in, T &x) { in.read(x); return in; }
template<class T> Printer &operator<<(Printer &out, const T &x) { out.print(x); return out; }

#endif

/**
 * @brief 高速入出力(Fast IO)
 */
