#ifndef FIRIEXP_LIBRARY_UTIL_BASIC_MAKEV_CPP
#define FIRIEXP_LIBRARY_UTIL_BASIC_MAKEV_CPP

template <class T, class U>
vector<T> make_v(U size, const T& init){ return vector<T>(static_cast<size_t>(size), init); }

template<class... Ts, class U>
auto make_v(U size, Ts... rest) { return vector<decltype(make_v(rest...))>(static_cast<size_t>(size), make_v(rest...)); }

#ifndef FIRIEXP_LIBRARY_CHMIN_CHMAX_DEFINED
#define FIRIEXP_LIBRARY_CHMIN_CHMAX_DEFINED
template<class T>
bool chmin(T &a, const T &b) {
    if (b < a) {
        a = b;
        return true;
    }
    return false;
}

template<class T>
bool chmax(T &a, const T &b) {
    if (b > a) {
        a = b;
        return true;
    }
    return false;
}
#endif

#endif

/**
 * @brief make_v, chmin, chmax
 */
