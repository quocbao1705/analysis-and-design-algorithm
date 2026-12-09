#ifndef MATRIX_H
#define MATRIX_H

#include <fstream>
#include <iostream>
#include <string>
#include <vector>

// Dung long long (64-bit) de tranh tran so khi nhan ma tran lon
using Matrix = std::vector<std::vector<long long>>;

// Bo dem so phep toan co ban
struct OpCounter {
    bool enabled = true;            // true: bat dem, false: tat dem (de do thoi gian thuan)
    long long comparisons = 0;      // Phep so sanh
    long long assignments = 0;      // Phep gan
    long long multiplications = 0;  // Phep nhan
    long long additions = 0;        // Phep cong / tru
    long long recursiveCalls = 0;   // So loi goi de quy

    OpCounter(bool isEnabled = true) : enabled(isEnabled) {}

    long long totalOps() const {
        return comparisons + assignments + multiplications + additions;
    }

    void reset() {
        comparisons = assignments = multiplications = additions = recursiveCalls = 0;
    }
};

// Bien mac dinh khi goi ham ma khong can dem phep toan
inline OpCounter NO_COUNT(false);

// -------------------- CAC HAM TIEN ICH CO BAN --------------------

// Tao ma tran vuong n x n toan so 0
inline Matrix createMatrix(int n) {
    return Matrix(n, std::vector<long long>(n, 0));
}

// Doc 2 ma tran A, B tu file .txt
inline bool readMatrixPair(const std::string& filepath, Matrix& A, Matrix& B) {
    std::ifstream fin(filepath);
    if (!fin.is_open()) {
        std::cerr << "Khong mo duoc file: " << filepath << "\n";
        return false;
    }

    int n = 0;
    fin >> n;
    A = createMatrix(n);
    B = createMatrix(n);

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            fin >> A[i][j];

    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            fin >> B[i][j];

    return true;
}

// So sanh 2 ma tran co giong het nhau khong (dung cho test)
inline bool areMatricesEqual(const Matrix& A, const Matrix& B) {
    if (A.size() != B.size()) return false;
    int n = (int)A.size();
    for (int i = 0; i < n; ++i) {
        if (A[i].size() != B[i].size()) return false;
        for (int j = 0; j < n; ++j) {
            if (A[i][j] != B[i][j]) return false;
        }
    }
    return true;
}

// In ma tran ra man hinh (tien kiem tra cac test nho)
inline void printMatrix(const Matrix& A) {
    for (int i = 0; i < (int)A.size(); ++i) {
        for (int j = 0; j < (int)A[i].size(); ++j) {
            std::cout << A[i][j] << (j + 1 < (int)A[i].size() ? " " : "");
        }
        std::cout << "\n";
    }
}

// Tim luy thua cua 2 nho nhat >= n (vi du: 5 -> 8, 192 -> 256)
inline int nextPowerOfTwo(int n) {
    int p = 1;
    while (p < n) p *= 2;
    return p;
}

// Don them so 0 de ma tran co kich thuoc newSize x newSize
inline Matrix padMatrix(const Matrix& A, int newSize) {
    int n = (int)A.size();
    Matrix res = createMatrix(newSize);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            res[i][j] = A[i][j];
    return res;
}

// Cat bo phan don so 0 de lay lai kich thuoc n x n ban dau
inline Matrix unpadMatrix(const Matrix& A, int n) {
    Matrix res = createMatrix(n);
    for (int i = 0; i < n; ++i)
        for (int j = 0; j < n; ++j)
            res[i][j] = A[i][j];
    return res;
}

// Cong 2 ma tran n x n
inline Matrix addMatrix(const Matrix& A, const Matrix& B, OpCounter& counter = NO_COUNT) {
    int n = (int)A.size();
    Matrix C = createMatrix(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            C[i][j] = A[i][j] + B[i][j];
        }
    }
    if (counter.enabled) {
        long long cells = 1LL * n * n;
        counter.additions += cells;
        counter.assignments += cells;
    }
    return C;
}

// Tru 2 ma tran n x n (dung chung cho Strassen sau nay)
inline Matrix subMatrix(const Matrix& A, const Matrix& B, OpCounter& counter = NO_COUNT) {
    int n = (int)A.size();
    Matrix C = createMatrix(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            C[i][j] = A[i][j] - B[i][j];
        }
    }
    if (counter.enabled) {
        long long cells = 1LL * n * n;
        counter.additions += cells;
        counter.assignments += cells;
    }
    return C;
}

// -------------------- KHAI BAO CAC GIAI THUAT --------------------

// 1. Co dien O(n^3) - cai dat trong classical.cpp
Matrix classicalMultiply(const Matrix& A, const Matrix& B, OpCounter& counter = NO_COUNT);

// 2. Chia de tri 8 phep nhan - cai dat trong divideConquer.cpp
Matrix divideConquerMultiply(const Matrix& A, const Matrix& B, int cutoff = 1, OpCounter& counter = NO_COUNT);

// 3. Strassen: cutoff = 1 cho ban thuan, cutoff > 1 cho ban lai.
// A va B phai vuong cung cap. Cac gia tri trung gian phai vua kieu long long.
Matrix strassenMultiply(const Matrix& A, const Matrix& B, int cutoff = 1, OpCounter& counter = NO_COUNT);

#endif
