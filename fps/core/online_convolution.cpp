#ifndef FIRIEXP_LIBRARY_FPS_CORE_ONLINE_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_ONLINE_CONVOLUTION_CPP

#include "../internal/ntt_base.cpp"

namespace online_convolution_detail {
constexpr int block_size = 32;

inline vector<mint> spectrum(const vector<mint> &a, int w) {
    vector<mint> result(2 * w);
    copy_n(a.end() - w, w, result.begin());
    ntt.transform(result, 0);
    return result;
}

inline mint dot(const vector<mint> &a, const vector<mint> &b, int count) {
    int k = (int)a.size() - 1;
    mint result = 0;
    for (int first = 0; first < count; first += 16) {
        unsigned long long sum = 0;
        for (int j = first; j < min(count, first + 16); ++j) {
            sum += (unsigned long long)a[k - j].val * b[j].val;
        }
        result += mint::raw(sum % ntt_mod);
    }
    return result;
}
}

class OnlineConvolution {
    vector<mint> a, b, pending;
    vector<vector<mint>> a_blocks, b_blocks;

    void extend(int k) {
        using namespace online_convolution_detail;
        int w = k & -k;
        if (w == k) {
            pending.resize(2 * k);
            auto save = [k](vector<mint> &values, vector<vector<mint>> &blocks) {
                auto &block = blocks.emplace_back();
                block.swap(values);
                values.reserve(2 * k);
                values.assign(block.begin(), block.end());
                ntt.transform(block, 0);
            };
            save(a, a_blocks);
            save(b, b_blocks);
            auto product = a_blocks.back();
            for (int i = 0; i < k; ++i) product[i] *= b_blocks.back()[i];
            ntt_ifft(product);
            for (int i = 0; i < k; ++i) pending[k + i] = product[i] - pending[i];
        } else {
            int level = ntt.table.trailing(2 * w / block_size);
            auto left = spectrum(a, w), right = spectrum(b, w);
            for (int i = 0; i < 2 * w; ++i) {
                left[i] = left[i] * b_blocks[level][i] + right[i] * a_blocks[level][i];
            }
            ntt.transform(left, 1);
            mint scale = ntt_inv_size(2 * w);
            for (int i = 0; i < w; ++i) pending[k + i] += left[w + i] * scale;
        }
    }

public:
    mint next(mint x, mint y) {
        using namespace online_convolution_detail;
        int k = a.size();
        assert(k < (1 << 24));
        if (k && k % block_size == 0) extend(k);
        a.push_back(x);
        b.push_back(y);
        int count = k % block_size + 1;
        mint sum = dot(a, b, count);
        if (k < block_size) pending.push_back(sum);
        else pending[k] += sum + dot(b, a, count);
        return pending[k];
    }
};

class SemiOnlineConvolution {
    vector<mint> kernel, a, pending;
    vector<vector<mint>> blocks;

    void extend(int k) {
        using namespace online_convolution_detail;
        int w = k & -k;
        int level = ntt.table.trailing(w / block_size);
        if (level == (int)blocks.size()) {
            blocks.emplace_back(2 * w);
            copy_n(kernel.begin(), min<size_t>(2 * w, kernel.size()), blocks.back().begin());
            ntt.transform(blocks.back(), 0);
        }
        auto product = spectrum(a, w);
        for (int i = 0; i < 2 * w; ++i) product[i] *= blocks[level][i];
        ntt.transform(product, 1);
        mint scale = ntt_inv_size(2 * w);
        if (k == w && kernel.size() <= size_t(w + 1)) {
            a.clear();
            for (int i = 0; i < w; ++i) pending[i] = product[w + i] * scale;
        } else {
            if ((int)pending.size() < k + w) pending.resize(k + w);
            for (int i = 0; i < w; ++i) pending[k + i] += product[w + i] * scale;
        }
    }

public:
    explicit SemiOnlineConvolution(vector<mint> b) : kernel(std::move(b)) {}

    mint next(mint x) {
        using namespace online_convolution_detail;
        int k = a.size();
        assert(k < (1 << 23));
        if (kernel.size() <= block_size) {
            if (k == 2 * block_size) {
                copy_n(a.begin() + block_size, block_size, a.begin());
                a.resize(block_size);
            }
            a.push_back(x);
            return dot(a, kernel, min(a.size(), kernel.size()));
        }
        if (k == 0) pending.resize(block_size);
        else if (k % block_size == 0) extend(k);
        k = a.size();
        a.push_back(x);
        return pending[k] + dot(a, kernel, k % block_size + 1);
    }
};

#endif

/**
 * @brief オンライン畳み込み
 */
