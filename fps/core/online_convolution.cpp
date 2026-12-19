#ifndef FIRIEXP_LIBRARY_FPS_CORE_ONLINE_CONVOLUTION_CPP
#define FIRIEXP_LIBRARY_FPS_CORE_ONLINE_CONVOLUTION_CPP

#include "ntt.cpp"

namespace online_convolution_detail {
constexpr int block_size = 32;

vector<mint> spectrum(const vector<mint> &values, int start, int width) {
    vector<mint> result(2 * width);
    int count = min<size_t>(width, values.size() - start);
    copy_n(values.begin() + start, count, result.begin());
    ntt.transform(result, 0);
    return result;
}

void add_product(vector<mint> &pending, int start, vector<mint> &product) {
    ntt_ifft(product);
    int count = (int)product.size() - 1;
    if ((int)pending.size() < start + count) pending.resize(start + count);
    for (int j = 0; j < count; ++j) pending[start + j] += product[j];
}
}

class OnlineConvolution {
    vector<mint> a, b, pending;
    vector<vector<mint>> a_blocks, b_blocks;

public:
    mint next(mint x, mint y) {
        using namespace online_convolution_detail;
        int k = a.size();
        assert(k < (1 << 24));
        a.push_back(x);
        b.push_back(y);
        int max_width = min(k / 2, k & -k);
        for (int w = block_size, level = 0; w <= max_width; w *= 2, ++level) {
            vector<mint> product;
            if (k == 2 * w) {
                a_blocks.push_back(spectrum(a, w, w));
                b_blocks.push_back(spectrum(b, w, w));
                product = a_blocks[level];
                for (int j = 0; j < 2 * w; ++j) product[j] *= b_blocks[level][j];
            } else {
                product = spectrum(a, k - w, w);
                auto right = spectrum(b, k - w, w);
                for (int j = 0; j < 2 * w; ++j) {
                    product[j] = product[j] * b_blocks[level][j] + right[j] * a_blocks[level][j];
                }
            }
            add_product(pending, k, product);
        }
        mint sum = k < (int)pending.size() ? pending[k] : mint(0);
        for (int j = 0; j < block_size && j <= k; ++j) sum += a[j] * b[k - j];
        for (int j = 0; j < block_size && j + block_size <= k; ++j) sum += b[j] * a[k - j];
        return sum;
    }
};

class SemiOnlineConvolution {
    vector<mint> kernel, a, pending;
    vector<vector<mint>> blocks;

public:
    explicit SemiOnlineConvolution(vector<mint> b) : kernel(std::move(b)) {}

    mint next(mint x) {
        using namespace online_convolution_detail;
        int k = a.size();
        assert(k < (1 << 23));
        a.push_back(x);
        int max_width = k & -k;
        for (int w = block_size, level = 0; w <= max_width && (size_t)w < kernel.size(); w *= 2, ++level) {
            if (k == w) blocks.push_back(spectrum(kernel, w, w));
            auto product = spectrum(a, k - w, w);
            for (int j = 0; j < 2 * w; ++j) product[j] *= blocks[level][j];
            add_product(pending, k, product);
        }
        mint sum = k < (int)pending.size() ? pending[k] : mint(0);
        int count = min<size_t>(min(block_size, k + 1), kernel.size());
        for (int j = 0; j < count; ++j) sum += kernel[j] * a[k - j];
        return sum;
    }
};

#endif

/**
 * @brief オンライン畳み込み
 */
