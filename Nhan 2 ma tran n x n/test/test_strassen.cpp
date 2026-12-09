#include <matrix.h>

#include <iostream>
#include <random>

namespace {

// Nhan co dien doc lap de doi chieu voi Strassen.
Matrix referenceMultiply(const Matrix& A, const Matrix& B) {
    const int n = static_cast<int>(A.size());
    Matrix C = createMatrix(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            for (int k = 0; k < n; ++k) {
                C[i][j] += A[i][k] * B[k][j];
            }
        }
    }
    return C;
}

}  // namespace

int main() {
    const Matrix A = {{1, 2}, {3, 4}};
    const Matrix B = {{5, 6}, {7, 8}};
    const Matrix expected = {{19, 22}, {43, 50}};
    OpCounter counter;
    if (strassenMultiply(A, B, 1, &counter) != expected ||
        counter.multiplications != 7 || counter.additions != 18 ||
        counter.recursiveCalls != 8) {
        std::cerr << "Strassen 2x2: ket qua hoac bo dem sai.\n";
        return 1;
    }

    std::mt19937 rng(42);
    std::uniform_int_distribution<int> dist(-100, 100);
    int comparisons = 0;
    for (int n : {1, 2, 3, 4, 5, 7, 8, 9, 16, 17, 32, 33, 64}) {
        for (int trial = 0; trial < 3; ++trial) {
            Matrix left = createMatrix(n);
            Matrix right = createMatrix(n);
            for (int i = 0; i < n; ++i) {
                for (int j = 0; j < n; ++j) {
                    left[i][j] = dist(rng);
                    right[i][j] = dist(rng);
                }
            }
            const Matrix reference = referenceMultiply(left, right);
            for (int cutoff : {1, 2, 8, 32, 64}) {
                if (strassenMultiply(left, right, cutoff) != reference) {
                    std::cerr << "Sai ket qua: n=" << n << ", lan=" << trial + 1
                              << ", cutoff=" << cutoff << '\n';
                    return 1;
                }
                ++comparisons;
            }
        }
    }

    std::cout << "OK: vi du 2x2, bo dem va " << comparisons << " lan doi chieu ngau nhien.\n";
    return 0;
}
