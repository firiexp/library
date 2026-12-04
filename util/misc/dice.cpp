#ifndef FIRIEXP_LIBRARY_UTIL_MISC_DICE_CPP
#define FIRIEXP_LIBRARY_UTIL_MISC_DICE_CPP

template<class T = int>
struct Dice {
    T u, f, r, l, b, d;

    Dice(T top, T front, T right, T left, T back, T bottom)
        : u(std::move(top)), f(std::move(front)), r(std::move(right)), l(std::move(left)),
          b(std::move(back)), d(std::move(bottom)) {}

    Dice() : Dice(T(1), T(2), T(3), T(4), T(5), T(6)) {}

    Dice(int top, int front) : Dice() {
        assert(1 <= top && top <= 6 && 1 <= front && front <= 6 && top != front && 7 - top != front);
        if (top == 2) gob();
        else if (top == 3) gol();
        else if (top == 4) gor();
        else if (top == 5) gof();
        else if (top == 6) {
            gof();
            gof();
        }
        for (int i = 0; i < 4 && !(f == T(front)); ++i) spinl();
    }

    bool operator==(const Dice& other) const {
        return u == other.u && f == other.f && r == other.r && l == other.l &&
               b == other.b && d == other.d;
    }

    void spinl() { cycle(f, r, b, l); }
    void spinr() { cycle(f, l, b, r); }
    void gof() { cycle(f, u, b, d); }
    void gob() { cycle(f, d, b, u); }
    void gor() { cycle(u, l, d, r); }
    void gol() { cycle(u, r, d, l); }

    std::vector<Dice> orientations() const {
        std::vector<Dice> result;
        result.reserve(24);
        Dice pose = *this;
        for (int side = 0; side < 6; ++side) {
            for (int turn = 0; turn < 4; ++turn) {
                result.push_back(pose);
                pose.spinl();
            }
            if (side % 2 == 0) pose.gof();
            else pose.gor();
        }
        return result;
    }

private:
    static void cycle(T& a, T& b, T& c, T& d) {
        T first = std::move(a);
        a = std::move(b);
        b = std::move(c);
        c = std::move(d);
        d = std::move(first);
    }
};

#endif

/**
 * @brief サイコロ
 */
