#include <matrix.h>

#include <cstddef>
#include <limits>
#include <stdexcept>

namespace {

Matrix extractBlock(const Matrix& source, int startRow, int startColumn, int size) {
    Matrix block = createMatrix(size);
    for (int i = 0; i < size; ++i) {
        for (int j = 0; j < size; ++j) {
            block[i][j] = source[startRow + i][startColumn + j];
        }
    }
    return block;
}

// Nhan ba vong lap cho cac khoi co cap <= cutoff.
Matrix multiplySmall(const Matrix& A, const Matrix& B, OpCounter* counter) {
    const int n = static_cast<int>(A.size());
    Matrix C = createMatrix(n);

    for (int i = 0; i < n; ++i) {
        // Gan tich voi k = 0 roi cong don cac tich con lai.
        for (int j = 0; j < n; ++j) {
            C[i][j] = A[i][0] * B[0][j];
        }
        for (int k = 1; k < n; ++k) {
            const long long a = A[i][k];
            for (int j = 0; j < n; ++j) {
                C[i][j] += a * B[k][j];
            }
        }
    }

    if (counter != nullptr) {
        const long long cells = 1LL * n * n;
        counter->multiplications += cells * n;
        counter->additions += cells * (n - 1);
        counter->assignments += cells * n;
    }
    return C;
}

Matrix strassenRecursive(const Matrix& A, const Matrix& B, int cutoff, OpCounter* counter) {
    const int n = static_cast<int>(A.size());
    if (counter != nullptr) {
        ++counter->recursiveCalls;  // Tinh ca loi goi dau tien.
        ++counter->comparisons;     // So sanh n voi cutoff.
    }
    if (n <= cutoff) {
        return multiplySmall(A, B, counter);
    }

    const int half = n / 2;
    const Matrix A11 = extractBlock(A, 0, 0, half);
    const Matrix A12 = extractBlock(A, 0, half, half);
    const Matrix A21 = extractBlock(A, half, 0, half);
    const Matrix A22 = extractBlock(A, half, half, half);
    const Matrix B11 = extractBlock(B, 0, 0, half);
    const Matrix B12 = extractBlock(B, 0, half, half);
    const Matrix B21 = extractBlock(B, half, 0, half);
    const Matrix B22 = extractBlock(B, half, half, half);

    // Bay tich khoi cua Strassen. Cac ham cong/tru trong matrix.h tu cap nhat bo dem.
    const Matrix M1 = strassenRecursive(addMatrix(A11, A22, counter),
                                        addMatrix(B11, B22, counter), cutoff, counter);
    const Matrix M2 = strassenRecursive(addMatrix(A21, A22, counter), B11, cutoff, counter);
    const Matrix M3 = strassenRecursive(A11, subMatrix(B12, B22, counter), cutoff, counter);
    const Matrix M4 = strassenRecursive(A22, subMatrix(B21, B11, counter), cutoff, counter);
    const Matrix M5 = strassenRecursive(addMatrix(A11, A12, counter), B22, cutoff, counter);
    const Matrix M6 = strassenRecursive(subMatrix(A21, A11, counter),
                                        addMatrix(B11, B12, counter), cutoff, counter);
    const Matrix M7 = strassenRecursive(subMatrix(A12, A22, counter),
                                        addMatrix(B21, B22, counter), cutoff, counter);

    // Ghep bon khoi C11, C12, C21, C22 truc tiep vao C.
    Matrix C = createMatrix(n);
    for (int i = 0; i < half; ++i) {
        for (int j = 0; j < half; ++j) {
            C[i][j] = M1[i][j] + M4[i][j] - M5[i][j] + M7[i][j];
            C[i][j + half] = M3[i][j] + M5[i][j];
            C[i + half][j] = M2[i][j] + M4[i][j];
            C[i + half][j + half] = M1[i][j] - M2[i][j] + M3[i][j] + M6[i][j];
        }
    }

    if (counter != nullptr) {
        const long long blockCells = 1LL * half * half;
        counter->additions += 8 * blockCells;     // 3 + 1 + 1 + 3 khi ghep.
        counter->assignments += 12 * blockCells;  // Tach 8 khoi va ghep 4 khoi.
    }
    return C;
}

}  // namespace

Matrix strassenMultiply(const Matrix& A, const Matrix& B, int cutoff, OpCounter* counter) {
    if (cutoff < 1) {
        throw std::invalid_argument("cutoff must be at least 1");
    }
    const std::size_t n = A.size();
    if (B.size() != n) {
        throw std::invalid_argument("A and B must be square matrices of the same size");
    }
    // nextPowerOfTwo trong matrix.h tra ve int.
    constexpr int maxPaddedSize = std::numeric_limits<int>::max() / 2 + 1;
    if (n > static_cast<std::size_t>(maxPaddedSize)) {
        throw std::length_error("matrix size is too large to pad to a power of two");
    }
    for (std::size_t i = 0; i < n; ++i) {
        if (A[i].size() != n || B[i].size() != n) {
            throw std::invalid_argument("A and B must be square matrices of the same size");
        }
    }
    if (n == 0) {
        return {};
    }

    const int size = static_cast<int>(n);
    // Nhan co dien duoc ngay tren kich thuoc goc neu da dat cutoff.
    const int paddedSize = size <= cutoff ? size : nextPowerOfTwo(size);
    if (paddedSize == size) {
        return strassenRecursive(A, B, cutoff, counter);
    }

    const Matrix paddedA = padMatrix(A, paddedSize);
    const Matrix paddedB = padMatrix(B, paddedSize);
    const Matrix paddedC = strassenRecursive(paddedA, paddedB, cutoff, counter);
    if (counter != nullptr) {
        counter->assignments += 3LL * size * size;  // Chep A, B khi dem va C khi cat.
    }
    return unpadMatrix(paddedC, size);
}
