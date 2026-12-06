// classical.cpp — Nhân cổ điển (nhân tay theo cột), độ phức tạp Theta(n*m).
#include "big_integer.h"

namespace big_integer {

Num classical_multiply(const Num& a, const Num& b) {
    // Tích của số n limb và m limb có tối đa n+m limb.
    Num r(a.size() + b.size(), 0);
    g_basic_ops += static_cast<long long>(a.size()) * static_cast<long long>(b.size());

    for (size_t i = 0; i < a.size(); ++i) {
        long long carry = 0;
        for (size_t j = 0; j < b.size(); ++j) {
            long long cur = r[i + j] + a[i] * b[j] + carry;  // < 10^8 + 10^4 + 10^4, không tràn
            r[i + j] = cur % BASE;
            carry = cur / BASE;
        }
        // Đẩy phần nhớ còn lại lên các limb cao hơn.
        size_t k = i + b.size();
        while (carry) {
            long long cur = r[k] + carry;
            r[k] = cur % BASE;
            carry = cur / BASE;
            ++k;
        }
    }
    trim(r);
    return r;
}

}  // namespace big_integer
