#include "matrix.h"

using namespace std;

// Ham phu: Cat ra 1 khoi con kich thuoc half x half tu vi tri (rowOffset, colOffset)
static Matrix getSubMatrix(const Matrix& M, int rowOffset, int colOffset, int half, OpCounter& counter) {
    Matrix sub = createMatrix(half);
    for (int i = 0; i < half; ++i) {
        for (int j = 0; j < half; ++j) {
            sub[i][j] = M[rowOffset + i][colOffset + j];
        }
    }
    if (counter.enabled) {
        counter.assignments += 1LL * half * half;
    }
    return sub;
}

// Ham phu: Ghep 4 khoi con C11, C12, C21, C22 vao lai ma tran ket qua C
static void joinSubMatrices(Matrix& C, const Matrix& C11, const Matrix& C12,
                            const Matrix& C21, const Matrix& C22, OpCounter& counter) {
    int half = (int)C11.size();
    for (int i = 0; i < half; ++i) {
        for (int j = 0; j < half; ++j) {
            C[i][j]               = C11[i][j];
            C[i][j + half]        = C12[i][j];
            C[i + half][j]        = C21[i][j];
            C[i + half][j + half] = C22[i][j];
        }
    }
    if (counter.enabled) {
        counter.assignments += 4LL * half * half;
    }
}

// Ham de quy Chia de tri 8 phep nhan (luc nay kich thuoc da la 2^k)
static Matrix divideConquerRec(const Matrix& A, const Matrix& B, int cutoff, OpCounter& counter) {
    int n = (int)A.size();
    if (counter.enabled) counter.recursiveCalls++;

    // Truong hop co so: ma tran 1x1 thi nhan 2 so truc tiep
    if (counter.enabled) counter.comparisons++;
    if (n == 1) {
        Matrix C = createMatrix(1);
        C[0][0] = A[0][0] * B[0][0];
        if (counter.enabled) {
            counter.multiplications++;
            counter.assignments++;
        }
        return C;
    }

    // Phien ban lai: neu kich thuoc <= cutoff thi chuyen sang Co dien
    if (counter.enabled) counter.comparisons++;
    if (n <= cutoff) {
        return classicalMultiply(A, B, counter);
    }

    int half = n / 2;

    // 1. CHIA: Tach A va B thanh 4 ma tran con half x half
    Matrix A11 = getSubMatrix(A, 0,    0,    half, counter);
    Matrix A12 = getSubMatrix(A, 0,    half, half, counter);
    Matrix A21 = getSubMatrix(A, half, 0,    half, counter);
    Matrix A22 = getSubMatrix(A, half, half, half, counter);

    Matrix B11 = getSubMatrix(B, 0,    0,    half, counter);
    Matrix B12 = getSubMatrix(B, 0,    half, half, counter);
    Matrix B21 = getSubMatrix(B, half, 0,    half, counter);
    Matrix B22 = getSubMatrix(B, half, half, half, counter);

    // 2. TRI: 8 loi goi de quy nhan cac khoi con
    Matrix P1 = divideConquerRec(A11, B11, cutoff, counter);
    Matrix P2 = divideConquerRec(A12, B21, cutoff, counter);
    Matrix P3 = divideConquerRec(A11, B12, cutoff, counter);
    Matrix P4 = divideConquerRec(A12, B22, cutoff, counter);
    Matrix P5 = divideConquerRec(A21, B11, cutoff, counter);
    Matrix P6 = divideConquerRec(A22, B21, cutoff, counter);
    Matrix P7 = divideConquerRec(A21, B12, cutoff, counter);
    Matrix P8 = divideConquerRec(A22, B22, cutoff, counter);

    // 3. GOP: 4 phep cong ma tran con va ghep thanh C
    Matrix C11 = addMatrix(P1, P2, counter);
    Matrix C12 = addMatrix(P3, P4, counter);
    Matrix C21 = addMatrix(P5, P6, counter);
    Matrix C22 = addMatrix(P7, P8, counter);

    Matrix C = createMatrix(n);
    joinSubMatrices(C, C11, C12, C21, C22, counter);
    return C;
}

// Ham chinh duoc khai bao trong matrix.h
Matrix divideConquerMultiply(const Matrix& A, const Matrix& B, int cutoff, OpCounter& counter) {
    int n = (int)A.size();
    int paddedSize = nextPowerOfTwo(n);

    // Neu n da la luy thua cua 2 thi chay luon
    if (paddedSize == n) {
        return divideConquerRec(A, B, cutoff, counter);
    }

    // Neu n khong phai luy thua cua 2 (vi du 192): don them so 0 -> chay -> cat lai
    Matrix Apad = padMatrix(A, paddedSize);
    Matrix Bpad = padMatrix(B, paddedSize);
    Matrix Cpad = divideConquerRec(Apad, Bpad, cutoff, counter);
    return unpadMatrix(Cpad, n);
}