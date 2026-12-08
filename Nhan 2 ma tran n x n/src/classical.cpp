#include "matrix.h"

Matrix classicalMultiply(const Matrix& A, const Matrix& B, OpCounter& counter) {
    int n = (int)A.size();
    Matrix C = createMatrix(n);

    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            long long sum = 0;
            for (int k = 0; k < n; ++k) {
                sum += A[i][k] * B[k][j];

                if (counter.enabled) {
                    counter.comparisons++;      // So sanh k < n
                    counter.multiplications++;  // A[i][k] * B[k][j]
                    counter.additions++;        // sum + ...
                    counter.assignments++;      // Gan lai sum
                }
            }
            C[i][j] = sum;

            if (counter.enabled) {
                counter.comparisons += 2;   // So sanh j < n va lan kiem tra thoat vong k
                counter.assignments += 2;   // Gan sum = 0 va C[i][j] = sum
            }
        }
        if (counter.enabled) {
            counter.comparisons += 2;       // So sanh i < n va lan kiem tra thoat vong j
        }
    }
    if (counter.enabled) counter.comparisons++; // Lan kiem tra thoat vong i

    return C;
}