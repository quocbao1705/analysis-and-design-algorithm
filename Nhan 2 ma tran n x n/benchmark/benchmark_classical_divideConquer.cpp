#include "matrix.h"

#include <algorithm>
#include <chrono>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <string>
#include <tuple>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

static constexpr int RUNS_PER_SIZE = 5;
static const vector<int> SIZES = {4, 8, 16, 32, 64, 128, 192, 256};

struct MeasurementSummary {
    vector<long long> timesNs;
};

static bool fileExists(const string& path) {
    ifstream file(path);
    return file.good();
}

static string matrixFilePath(int n) {
    const string filename = "matrix_n" + to_string(n) + ".txt";
    const string nestedPath = "data/matrix/" + filename;
    const string rootPath = "data/" + filename;
    return fileExists(nestedPath) ? nestedPath : rootPath;
}

static bool hasExpectedSize(const Matrix& matrix, int n) {
    if ((int)matrix.size() != n) return false;
    for (const auto& row : matrix) {
        if ((int)row.size() != n) return false;
    }
    return true;
}

static void writeRawRow(ofstream& raw, const string& algorithm, int n, int run,
                        int cutoff, int paddedSize, long long timeNs,
                        const OpCounter& counts, bool correct) {
    raw << algorithm << ',' << n << ',' << run << ',';
    if (cutoff > 0) raw << cutoff;
    raw << ',' << paddedSize << ',' << timeNs << ','
        << counts.multiplications << ',' << counts.additions << ','
        << counts.assignments << ',' << counts.comparisons << ','
        << counts.recursiveCalls << ',' << (correct ? "true" : "false") << '\n';
}

static void writeSummary(ofstream& summary,
                         map<tuple<string, int, int>, MeasurementSummary>& measurements) {
    summary << "algorithm,n,cutoff,runs,mean_time_ns,median_time_ns,min_time_ns,max_time_ns\n";

    for (auto& entry : measurements) {
        const string& algorithm = get<0>(entry.first);
        const int n = get<1>(entry.first);
        const int cutoff = get<2>(entry.first);
        vector<long long>& times = entry.second.timesNs;
        sort(times.begin(), times.end());

        long double sum = 0;
        for (long long time : times) sum += time;
        const long double mean = times.empty() ? 0 : sum / times.size();
        const long long median = times.empty() ? 0 : times[times.size() / 2];

        summary << algorithm << ',' << n << ',';
        if (cutoff > 0) summary << cutoff;
        summary << ',' << times.size() << ',' << static_cast<double>(mean) << ','
                << median << ',' << (times.empty() ? 0 : times.front()) << ','
                << (times.empty() ? 0 : times.back()) << '\n';
    }
}

int main() {
    namespace fs = std::filesystem;
    fs::create_directories("results");

    ofstream raw("results/benchmark_classical_divideConquer_raw.csv");
    if (!raw.is_open()) {
        cerr << "Khong tao duoc file CSV benchmark tho.\n";
        return 1;
    }
    raw << "algorithm,n,run,cutoff,padded_n,time_ns,multiplications,additions,"
           "assignments,comparisons,recursive_calls,correct\n";

    map<tuple<string, int, int>, MeasurementSummary> measurements;

    for (int n : SIZES) {
        const string path = matrixFilePath(n);
        Matrix A, B;
        if (!readMatrixPair(path, A, B)) return 1;
        if (!hasExpectedSize(A, n) || !hasExpectedSize(B, n)) {
            cerr << "Kich thuoc du lieu khong khop voi n=" << n << " trong " << path << "\n";
            return 1;
        }

        const Matrix reference = classicalMultiply(A, B);
        const int paddedSize = nextPowerOfTwo(n);

        // Chay am mot lan truoc khi do, khong ghi ket qua am vao CSV.
        OpCounter noCount(false);
        Matrix warmupClassic = classicalMultiply(A, B, noCount);
        Matrix warmupDivideConquer = divideConquerMultiply(A, B, 1, noCount);
        if (!areMatricesEqual(warmupClassic, reference) ||
            !areMatricesEqual(warmupDivideConquer, reference)) {
            cerr << "Ket qua warm-up khong khop voi co dien tai n=" << n << "\n";
            return 1;
        }

        OpCounter classicCounts;
        const Matrix countedClassic = classicalMultiply(A, B, classicCounts);
        if (!areMatricesEqual(countedClassic, reference)) {
            cerr << "Ket qua co dien khong hop le tai n=" << n << "\n";
            return 1;
        }

        for (int run = 1; run <= RUNS_PER_SIZE; ++run) {
            const auto start = Clock::now();
            Matrix result = classicalMultiply(A, B, noCount);
            const auto stop = Clock::now();
            const long long elapsedNs = chrono::duration_cast<chrono::nanoseconds>(stop - start).count();
            const bool correct = areMatricesEqual(result, reference);

            writeRawRow(raw, "classical", n, run, 0, n, elapsedNs,
                        classicCounts, correct);
            measurements[make_tuple("classical", n, 0)].timesNs.push_back(elapsedNs);
            if (!correct) {
                cerr << "Ket qua co dien sai tai n=" << n << ", lan " << run << "\n";
                return 1;
            }
        }

        OpCounter divideCounts;
        const Matrix countedDivide = divideConquerMultiply(A, B, 1, divideCounts);
        if (!areMatricesEqual(countedDivide, reference)) {
            cerr << "Ket qua chia de tri khong hop le tai n=" << n << "\n";
            return 1;
        }

        for (int run = 1; run <= RUNS_PER_SIZE; ++run) {
            const auto start = Clock::now();
            Matrix result = divideConquerMultiply(A, B, 1, noCount);
            const auto stop = Clock::now();
            const long long elapsedNs = chrono::duration_cast<chrono::nanoseconds>(stop - start).count();
            const bool correct = areMatricesEqual(result, reference);

            writeRawRow(raw, "divide_conquer", n, run, 1, paddedSize,
                        elapsedNs, divideCounts, correct);
            measurements[make_tuple("divide_conquer", n, 1)].timesNs.push_back(elapsedNs);
            if (!correct) {
                cerr << "Ket qua chia de tri sai tai n=" << n << ", lan " << run << "\n";
                return 1;
            }
        }

        cout << "Da benchmark n=" << n << " (" << RUNS_PER_SIZE
             << " lan moi giai thuat).\n";
    }

    raw.close();
    ofstream summary("results/benchmark_classical_divideConquer_summary.csv");
    if (!summary.is_open()) {
        cerr << "Khong tao duoc file CSV benchmark tong hop.\n";
        return 1;
    }
    writeSummary(summary, measurements);

    cout << "Hoan tat: " << SIZES.size() << " bo du lieu x " << RUNS_PER_SIZE
         << " lan x 2 giai thuat.\n"
         << "CSV tho: results/benchmark_classical_divideConquer_raw.csv\n"
         << "CSV tong hop: results/benchmark_classical_divideConquer_summary.csv\n";
    return 0;
}
