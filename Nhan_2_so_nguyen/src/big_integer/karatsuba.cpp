// karatsuba.cpp — Nhân Karatsuba (chia để trị), Theta(n^log2(3)) ~ Theta(n^1.585).
//
// Tách a = a1*B^m + a0 và b = b1*B^m + b0 (B = 10^4, m = nửa độ dài lớn hơn):
//   z0 = a0*b0
//   z2 = a1*b1
//   z1 = (a0 + a1)(b0 + b1) - z0 - z2        (= a0*b1 + a1*b0)
//   a*b = z2*B^(2m) + z1*B^m + z0
// Chỉ 3 phép nhân con thay vì 4 -> T(n) = 3T(n/2) + O(n).
#include "big_integer.h"

namespace big_integer {
namespace {

// r += x * BASE^shift
void add_shifted(Num& r, const Num& x, size_t shift) {
    if (r.size() < shift + x.size() + 1) r.resize(shift + x.size() + 1, 0);
    long long carry = 0;
    for (size_t i = 0; i < x.size() || carry; ++i) {
        if (shift + i >= r.size()) r.push_back(0);
        long long cur = r[shift + i] + carry + (i < x.size() ? x[i] : 0);
        r[shift + i] = cur % BASE;
        carry = cur / BASE;
    }
    trim(r);
}

// m limb thấp của a
Num low_part(const Num& a, size_t m) {
    Num r(a.begin(), a.begin() + std::min(m, a.size()));
    trim(r);
    return r;
}

// phần cao của a (bỏ m limb thấp): a = high * BASE^m + low
Num high_part(const Num& a, size_t m) {
    if (a.size() <= m) return Num{0};
    Num r(a.begin() + m, a.end());
    trim(r);
    return r;
}

}  // namespace

Num karatsuba_multiply(const Num& a, const Num& b, size_t cutoff) {
    // Số 1-2 limb tách thành mảnh 1 limb không có lợi so với nhân thẳng, nên cutoff tối thiểu là 2.
    // (Đệ quy vẫn luôn dừng vì giá trị a0 + a1 nhỏ hơn a.)
    cutoff = std::max(cutoff, MIN_CUTOFF);
    if (a.size() <= cutoff || b.size() <= cutoff) return classical_multiply(a, b);

    size_t m = std::max(a.size(), b.size()) / 2;
    Num a0 = low_part(a, m), a1 = high_part(a, m);
    Num b0 = low_part(b, m), b1 = high_part(b, m);

    Num z0 = karatsuba_multiply(a0, b0, cutoff);
    Num z2 = karatsuba_multiply(a1, b1, cutoff);
    Num z1 = karatsuba_multiply(add(a0, a1), add(b0, b1), cutoff);
    z1 = sub(sub(z1, z0), z2);

    Num r = z0;
    add_shifted(r, z1, m);
    add_shifted(r, z2, 2 * m);
    return r;
}

}  // namespace big_integer
