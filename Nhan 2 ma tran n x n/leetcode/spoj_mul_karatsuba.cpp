#include <algorithm>
#include <cstddef>
#include <iostream>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

using namespace std;

namespace {

using Blocks = vector<long long>;

constexpr long long BASE = 10000;
constexpr size_t BLOCK_DIGITS = 4;
constexpr size_t CUTOFF = 32;

// Nhóm từ phải sang trái. Ví dụ "12345678" thành {5678, 1234}.
Blocks toBlocks(string_view digits) {
    Blocks result;
    result.reserve((digits.size() + BLOCK_DIGITS - 1) / BLOCK_DIGITS);
    for (size_t end = digits.size(); end > 0;) {
        const size_t start = end - min(end, BLOCK_DIGITS);
        long long block = 0;
        for (size_t i = start; i < end; ++i) {
            block = block * 10 + (digits[i] - '0');
        }
        result.push_back(block);
        end = start;
    }
    while (!result.empty() && result.back() == 0) {
        result.pop_back();
    }
    return result;
}

// Tách a = low + high * BASE^middle.
pair<Blocks, Blocks> splitBlocks(const Blocks& a, size_t middle) {
    const auto split = a.begin() + min(middle, a.size());
    return {Blocks(a.begin(), split), Blocks(split, a.end())};
}

// Cộng theo vị trí. Các hệ số được giữ nguyên, chưa chuyển nhớ.
Blocks addBlocks(const Blocks& a, const Blocks& b) {
    Blocks result = a;
    result.resize(max(a.size(), b.size()), 0);
    for (size_t i = 0; i < b.size(); ++i) {
        result[i] += b[i];
    }
    return result;
}

// Tích của khối a[i] và b[j] thuộc vị trí i + j.
Blocks multiplyClassical(const Blocks& a, const Blocks& b) {
    Blocks result(a.size() + b.size() - 1, 0);
    for (size_t i = 0; i < a.size(); ++i) {
        for (size_t j = 0; j < b.size(); ++j) {
            result[i + j] += a[i] * b[j];
        }
    }
    return result;
}

Blocks karatsuba(const Blocks& a, const Blocks& b) {
    if (a.empty() || b.empty()) {
        return {};
    }
    if (min(a.size(), b.size()) <= CUTOFF) {
        return multiplyClassical(a, b);
    }

    const size_t middle = max(a.size(), b.size()) / 2;
    const auto [aLow, aHigh] = splitBlocks(a, middle);
    const auto [bLow, bHigh] = splitBlocks(b, middle);

    // Tính ba tích con. Sau khi trừ z0 và z2, z1 là tổng hai tích chéo.
    const Blocks z0 = karatsuba(aLow, bLow);
    const Blocks z2 = karatsuba(aHigh, bHigh);
    Blocks z1 = karatsuba(addBlocks(aLow, aHigh), addBlocks(bLow, bHigh));
    for (size_t i = 0; i < z0.size(); ++i) {
        z1[i] -= z0[i];
    }
    for (size_t i = 0; i < z2.size(); ++i) {
        z1[i] -= z2[i];
    }

    // Ghép z0 + z1 * BASE^middle + z2 * BASE^(2 * middle).
    Blocks result(a.size() + b.size() - 1, 0);
    copy(z0.begin(), z0.end(), result.begin());
    for (size_t i = 0; i < z1.size(); ++i) {
        result[middle + i] += z1[i];
    }
    for (size_t i = 0; i < z2.size(); ++i) {
        result[2 * middle + i] += z2[i];
    }
    return result;
}

string toDecimal(Blocks product) {
    // Chuyển nhớ một lần, sau khi đã ghép đủ các hệ số của tích.
    long long carry = 0;
    for (long long& block : product) {
        const long long total = block + carry;
        block = total % BASE;
        carry = total / BASE;
    }
    while (carry > 0) {
        product.push_back(carry % BASE);
        carry /= BASE;
    }
    while (!product.empty() && product.back() == 0) {
        product.pop_back();
    }
    if (product.empty()) {
        return "0";
    }

    string result = to_string(product.back());
    result.reserve(product.size() * BLOCK_DIGITS);
    for (size_t i = product.size() - 1; i > 0; --i) {
        const string block = to_string(product[i - 1]);
        result.append(BLOCK_DIGITS - block.size(), '0');
        result += block;
    }
    return result;
}

bool removeSign(string_view& number) {
    const bool negative = number.front() == '-';
    if (negative || number.front() == '+') {
        number.remove_prefix(1);
    }
    return negative;
}

}  // namespace

int main() {
    ios::sync_with_stdio(false);
    cin.tie(nullptr);

    int testCount = 0;
    if (!(cin >> testCount)) {
        return 0;
    }

    for (int test = 0; test < testCount; ++test) {
        string left, right;
        if (!(cin >> left >> right)) {
            return 0;
        }

        string_view leftDigits = left;
        string_view rightDigits = right;
        const bool leftNegative = removeSign(leftDigits);
        const bool rightNegative = removeSign(rightDigits);
        const string product =
            toDecimal(karatsuba(toBlocks(leftDigits), toBlocks(rightDigits)));
        if (leftNegative != rightNegative && product != "0") {
            cout << '-';
        }
        cout << product << '\n';
    }
}
