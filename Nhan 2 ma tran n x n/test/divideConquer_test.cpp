#include "matrix.h"

#include <fstream>
#include <string>
#include <vector>

using namespace std;

static void checkCase(const string& name, const Matrix& actual,
                      const Matrix& expected, int& passed, int& total) {
    ++total;
    if (areMatricesEqual(actual, expected)) {
        ++passed;
        cout << "[PASS] " << name << "\n";
    } else {
        cout << "[FAIL] " << name << "\n";
    }
}

int main() {
    int passed = 0;
    int total = 0;

    cout << "=== Kiem tra vi du 2x2 ===\n";
    const Matrix A2 = {{1, 2}, {3, 4}};
    const Matrix B2 = {{5, 6}, {7, 8}};
    const Matrix expected2 = {{19, 22}, {43, 50}};
    const Matrix result2 = divideConquerMultiply(A2, B2, 1);
    checkCase("Chia de tri 2x2, cutoff=1",
              result2, expected2, passed, total);
    checkCase("Chia de tri lai 2x2, cutoff=2",
              divideConquerMultiply(A2, B2, 2), expected2, passed, total);
    cout << "Tich ma tran 2x2 (chia de tri cutoff=1):\n";
    printMatrix(result2);

    cout << "\n=== Chay chia de tri tren 8 file du lieu ===\n";
    const vector<int> sizes = {4, 8, 16, 32, 64, 128, 192, 256};
    for (int n : sizes) {
        const string filename = "matrix_n" + to_string(n) + ".txt";
        const string nestedPath = "data/matrix/" + filename;
        const string rootPath = "data/" + filename;
        const string path = ifstream(nestedPath).good() ? nestedPath : rootPath;
        Matrix A, B;
        if (!readMatrixPair(path, A, B)) return 1;

        const Matrix expected = classicalMultiply(A, B);
        const Matrix result = divideConquerMultiply(A, B, 1);
        checkCase("Chia de tri cutoff=1, n=" + to_string(n),
                  result, expected, passed, total);
    }

    cout << "\nTong ket: " << passed << "/" << total << " test PASS.\n";
    return passed == total ? 0 : 1;
}
