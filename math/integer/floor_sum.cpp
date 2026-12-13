#ifndef FIRIEXP_LIBRARY_MATH_INTEGER_FLOOR_SUM_CPP
#define FIRIEXP_LIBRARY_MATH_INTEGER_FLOOR_SUM_CPP

template <class T = ll>
T floor_sum(ll n, ll m, ll a, ll b) {
    using Sum = std::conditional_t<std::is_integral_v<T>, __int128, T>;
    __int128 N = n, M = m, A = a, B = b;
    Sum ans = 0;
    while (true) {
        __int128 qa = A / M - (A % M < 0);
        __int128 qb = B / M - (B % M < 0);
        ans += Sum(N * (N - 1) / 2) * Sum(qa) + Sum(N) * Sum(qb);
        A -= qa * M;
        B -= qb * M;
        __int128 y = A * N + B;
        if (y < M) return T(ans);
        N = y / M;
        B = y % M;
        __int128 next_m = A;
        A = M;
        M = next_m;
    }
}

#endif

/**
 * @brief Floor Sum
 */
