#include "matrix.h"

#include <fstream>
#include <string>
#include <vector>

using namespace std;

static bool isSquareMatrixOfSize(const Matrix& matrix, int n) {
    if ((int)matrix.size() != n) return false;
    for (const auto& row : matrix) {
        if ((int)row.size() != n) return false;
    }
    return true;
}

int main() {
    int passed = 0;
    int total = 0;

    cout << "=== Kiem tra vi du 2x2 ===\n";
    const Matrix A2 = {{1, 2}, {3, 4}};
    const Matrix B2 = {{5, 6}, {7, 8}};
    const Matrix expected2 = {{19, 22}, {43, 50}};
    const Matrix result2 = classicalMultiply(A2, B2);
    ++total;
    if (areMatricesEqual(result2, expected2)) {
        ++passed;
        cout << "[PASS] classicalMultiply voi ma tran 2x2\n";
    } else {
        cout << "[FAIL] classicalMultiply voi ma tran 2x2\n";
    }

    cout << "Tich hai ma tran 2x2:\n";
    printMatrix(result2);

    cout << "\n=== Chay co dien tren 8 file du lieu ===\n";
    const vector<int> sizes = {4, 8, 16, 32, 64, 128, 192, 256};
    for (int n : sizes) {
        const string filename = "matrix_n" + to_string(n) + ".txt";
        const string nestedPath = "data/matrix/" + filename;
        const string rootPath = "data/" + filename;
        const string path = ifstream(nestedPath).good() ? nestedPath : rootPath;
        Matrix A, B;
        if (!readMatrixPair(path, A, B)) return 1;

        const Matrix result = classicalMultiply(A, B);
        ++total;
        if (isSquareMatrixOfSize(result, n)) {
            ++passed;
            cout << "[PASS] classicalMultiply doc " << path
                 << " va tao ket qua " << n << "x" << n << "\n";
        } else {
            cout << "[FAIL] Ket qua sai kich thuoc voi " << path << "\n";
        }
    }

    cout << "\nTong ket: " << passed << "/" << total << " test PASS.\n";
    return passed == total ? 0 : 1;
}
