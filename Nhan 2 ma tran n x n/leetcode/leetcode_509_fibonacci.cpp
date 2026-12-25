#include <iostream>
#include <vector>

#include "matrix.h"

using namespace std;

// Phan class Solution co the copy truc tiep len LeetCode 509 (Fibonacci Number).
// Ap dung nhan 2 ma tran 2x2 ket hop luy thua nhi phan:
//   [1 1]^n   [F(n+1) F(n)  ]
//   [1 0]   = [F(n)   F(n-1)]
// Do phuc tap thoi gian: O(log n), bo nho: O(1).
class Solution {
private:
    static vector<vector<long long>> multiply2x2(const vector<vector<long long>>& A,
                                                 const vector<vector<long long>>& B) {
        vector<vector<long long>> C(2, vector<long long>(2, 0));
        for (int i = 0; i < 2; ++i) {
            for (int j = 0; j < 2; ++j) {
                long long sum = 0;
                for (int k = 0; k < 2; ++k) {
                    sum += A[i][k] * B[k][j];
                }
                C[i][j] = sum;
            }
        }
        return C;
    }

public:
    int fib(int n) {
        if (n <= 1) return n;

        vector<vector<long long>> res = {{1, 0}, {0, 1}};   // Ma tran don vi I
        vector<vector<long long>> base = {{1, 1}, {1, 0}};  // Ma tran co so Q
        int exp = n - 1;

        // Tinh Q^(n - 1); khi do F(n) la phan tu res[0][0]
        while (exp > 0) {
            if (exp & 1) {
                res = multiply2x2(res, base);
            }
            base = multiply2x2(base, base);
            exp >>= 1;
        }
        return static_cast<int>(res[0][0]);
    }
};

// Tinh F(n) bang classicalMultiply cua du an de doi chieu
static int fibWithProjectClassical(int n) {
    if (n <= 1) return n;
    Matrix res = {{1, 0}, {0, 1}};
    Matrix base = {{1, 1}, {1, 0}};
    int exp = n - 1;
    while (exp > 0) {
        if (exp & 1) res = classicalMultiply(res, base);
        base = classicalMultiply(base, base);
        exp >>= 1;
    }
    return static_cast<int>(res[0][0]);
}

int main() {
    Solution sol;

    // Kiem tra 3 vi du trong de LeetCode 509
    cout << "Example 1 (n=2): " << sol.fib(2) << " (expected 1)\n";
    cout << "Example 2 (n=3): " << sol.fib(3) << " (expected 2)\n";
    cout << "Example 3 (n=4): " << sol.fib(4) << " (expected 3)\n";

    // Doi chieu toan bo mien rang buoc 0 <= n <= 30 voi cong thuc truy hoi & classicalMultiply
    long long f0 = 0, f1 = 1;
    for (int n = 0; n <= 30; ++n) {
        long long expected = (n == 0) ? 0 : (n == 1 ? 1 : f0 + f1);
        if (n >= 2) {
            f0 = f1;
            f1 = expected;
        }
        int ansSol = sol.fib(n);
        int ansProject = fibWithProjectClassical(n);
        if (ansSol != expected || ansProject != expected) {
            cerr << "[FAIL] Tai n=" << n << ": sol=" << ansSol
                 << ", project=" << ansProject << ", expected=" << expected << "\n";
            return 1;
        }
    }

    cout << "[PASS] Tat ca 31 test (0 <= n <= 30) deu dung.\n";
    return 0;
}
