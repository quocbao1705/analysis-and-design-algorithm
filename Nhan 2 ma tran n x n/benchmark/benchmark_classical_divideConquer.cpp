#include "matrix.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <filesystem>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <map>
#include <random>
#include <string>
#include <tuple>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

static constexpr int RUNS_PER_SIZE = 5;
static constexpr int HYBRID_CUTOFF = 64;
static const vector<int> SIZES = {4, 8, 16, 32, 64, 128, 192, 256};

struct MeasurementSummary {
    int paddedSize = 0;
    vector<long long> timesNs;
    OpCounter counts;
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

static Matrix generateRandomMatrix(int n, mt19937& rng) {
    uniform_int_distribution<int> dist(-100, 100);
    Matrix M = createMatrix(n);
    for (int i = 0; i < n; ++i) {
        for (int j = 0; j < n; ++j) {
            M[i][j] = dist(rng);
        }
    }
    return M;
}

static double computeSampleStdDev(const vector<long long>& values, long double mean) {
    if (values.size() < 2) return 0.0;
    long double sqDiffSum = 0.0;
    for (long long v : values) {
        const long double diff = static_cast<long double>(v) - mean;
        sqDiffSum += diff * diff;
    }
    return sqrt(static_cast<double>(sqDiffSum / static_cast<long double>(values.size() - 1)));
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
    summary << "algorithm,n,cutoff,padded_n,runs,mean_time_ns,std_time_ns,"
               "median_time_ns,min_time_ns,max_time_ns,multiplications,"
               "additions,assignments,comparisons,recursive_calls\n";

    for (auto& entry : measurements) {
        const string& algorithm = get<0>(entry.first);
        const int n = get<1>(entry.first);
        const int cutoff = get<2>(entry.first);
        MeasurementSummary& stats = entry.second;
        vector<long long>& times = stats.timesNs;
        sort(times.begin(), times.end());

        long double sum = 0;
        for (long long time : times) sum += time;
        const long double mean = times.empty() ? 0 : sum / times.size();
        const double stdDev = computeSampleStdDev(times, mean);
        const long long median = times.empty() ? 0 : times[times.size() / 2];

        summary << algorithm << ',' << n << ',';
        if (cutoff > 0) summary << cutoff;
        summary << ',' << stats.paddedSize << ',' << times.size() << ','
                << fixed << setprecision(2) << static_cast<double>(mean) << ','
                << stdDev << ',' << median << ','
                << (times.empty() ? 0 : times.front()) << ','
                << (times.empty() ? 0 : times.back()) << ','
                << stats.counts.multiplications << ','
                << stats.counts.additions << ','
                << stats.counts.assignments << ','
                << stats.counts.comparisons << ','
                << stats.counts.recursiveCalls << '\n';
    }
}

template <typename MultiplyFn>
static bool benchmarkAlgorithm(const string& algorithmName,
                               int n,
                               int cutoff,
                               int paddedSize,
                               const Matrix& reference,
                               MultiplyFn&& multiplyFn,
                               ofstream& raw,
                               map<tuple<string, int, int>, MeasurementSummary>& measurements) {
    // Chay am mot lan truoc khi do, khong ghi vao CSV.
    OpCounter noCount(false);
    const Matrix warmup = multiplyFn(noCount);
    if (!areMatricesEqual(warmup, reference)) {
        cerr << "Ket qua warm-up khong khop voi co dien (" << algorithmName
             << ", n=" << n << ", cutoff=" << cutoff << ")\n";
        return false;
    }

    // Dem so phep toan co ban o mot luot rieng de khong anh huong thoi gian do.
    OpCounter counts;
    const Matrix counted = multiplyFn(counts);
    if (!areMatricesEqual(counted, reference)) {
        cerr << "Ket qua dem phep toan khong hop le (" << algorithmName
             << ", n=" << n << ", cutoff=" << cutoff << ")\n";
        return false;
    }

    auto& summary = measurements[make_tuple(algorithmName, n, cutoff)];
    summary.paddedSize = paddedSize;
    summary.counts = counts;

    for (int run = 1; run <= RUNS_PER_SIZE; ++run) {
        const auto start = Clock::now();
        Matrix result = multiplyFn(noCount);
        const auto stop = Clock::now();
        const long long elapsedNs =
            chrono::duration_cast<chrono::nanoseconds>(stop - start).count();
        const bool correct = areMatricesEqual(result, reference);

        writeRawRow(raw, algorithmName, n, run, cutoff, paddedSize, elapsedNs, counts, correct);
        summary.timesNs.push_back(elapsedNs);
        if (!correct) {
            cerr << "Ket qua sai (" << algorithmName << ", n=" << n
                 << ", cutoff=" << cutoff << ", lan " << run << ")\n";
            return false;
        }
    }
    return true;
}

static int runScaleBenchmark() {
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
        const int strassenHybridPadded = n <= HYBRID_CUTOFF ? n : paddedSize;

        if (!benchmarkAlgorithm(
                "classical", n, 0, n, reference,
                [&](OpCounter& c) { return classicalMultiply(A, B, c); },
                raw, measurements)) {
            return 1;
        }

        if (!benchmarkAlgorithm(
                "divide_conquer", n, 1, paddedSize, reference,
                [&](OpCounter& c) { return divideConquerMultiply(A, B, 1, c); },
                raw, measurements)) {
            return 1;
        }

        if (!benchmarkAlgorithm(
                "divide_conquer_hybrid", n, HYBRID_CUTOFF, paddedSize, reference,
                [&](OpCounter& c) { return divideConquerMultiply(A, B, HYBRID_CUTOFF, c); },
                raw, measurements)) {
            return 1;
        }

        if (!benchmarkAlgorithm(
                "strassen", n, 1, paddedSize, reference,
                [&](OpCounter& c) { return strassenMultiply(A, B, 1, c); },
                raw, measurements)) {
            return 1;
        }

        if (!benchmarkAlgorithm(
                "strassen_hybrid", n, HYBRID_CUTOFF, strassenHybridPadded, reference,
                [&](OpCounter& c) { return strassenMultiply(A, B, HYBRID_CUTOFF, c); },
                raw, measurements)) {
            return 1;
        }

        cout << "[scale] Da benchmark n=" << n << " (" << RUNS_PER_SIZE
             << " lan x 5 cau hinh giai thuat).\n"
             << flush;
    }

    raw.close();
    ofstream summary("results/benchmark_classical_divideConquer_summary.csv");
    if (!summary.is_open()) {
        cerr << "Khong tao duoc file CSV benchmark tong hop.\n";
        return 1;
    }
    writeSummary(summary, measurements);

    cout << "Hoan tat scale: " << SIZES.size() << " bo du lieu x " << RUNS_PER_SIZE
         << " lan.\n"
         << "  CSV tho     : results/benchmark_classical_divideConquer_raw.csv\n"
         << "  CSV tong hop: results/benchmark_classical_divideConquer_summary.csv\n";
    return 0;
}

static int runCutoffBenchmark() {
    ofstream raw("results/benchmark_strassen_cutoff_raw.csv");
    if (!raw.is_open()) {
        cerr << "Khong tao duoc file CSV cutoff tho.\n";
        return 1;
    }
    raw << "algorithm,n,run,cutoff,padded_n,time_ns,multiplications,additions,"
           "assignments,comparisons,recursive_calls,correct\n";

    map<tuple<string, int, int>, MeasurementSummary> measurements;

    struct CutoffTarget {
        int n;
        bool fromFile;
        vector<int> cutoffs;
    };

    const vector<CutoffTarget> targets = {
        {128, true, {1, 2, 4, 8, 16, 32, 64, 128}},
        {256, true, {1, 2, 4, 8, 16, 32, 64, 128, 256}},
        {512, false, {8, 16, 32, 64, 128, 256, 512}},
    };

    mt19937 rng(42);  // Seed co dinh cho n=512 de tai lap ket qua.

    for (const auto& target : targets) {
        Matrix A, B;
        if (target.fromFile) {
            const string path = matrixFilePath(target.n);
            if (!readMatrixPair(path, A, B)) return 1;
            if (!hasExpectedSize(A, target.n) || !hasExpectedSize(B, target.n)) {
                cerr << "Kich thuoc du lieu khong khop voi n=" << target.n << "\n";
                return 1;
            }
        } else {
            A = generateRandomMatrix(target.n, rng);
            B = generateRandomMatrix(target.n, rng);
        }

        const Matrix reference = classicalMultiply(A, B);
        if (!benchmarkAlgorithm(
                "classical", target.n, 0, target.n, reference,
                [&](OpCounter& c) { return classicalMultiply(A, B, c); },
                raw, measurements)) {
            return 1;
        }

        for (int cutoff : target.cutoffs) {
            const int paddedSize = target.n <= cutoff ? target.n : nextPowerOfTwo(target.n);
            if (!benchmarkAlgorithm(
                    "strassen", target.n, cutoff, paddedSize, reference,
                    [&](OpCounter& c) { return strassenMultiply(A, B, cutoff, c); },
                    raw, measurements)) {
                return 1;
            }
        }

        cout << "[cutoff] Da khao sat cutoff cho Strassen tai n=" << target.n << ".\n" << flush;
    }

    raw.close();
    ofstream summary("results/benchmark_strassen_cutoff_summary.csv");
    if (!summary.is_open()) {
        cerr << "Khong tao duoc file CSV cutoff tong hop.\n";
        return 1;
    }
    writeSummary(summary, measurements);

    cout << "Hoan tat khao sat cutoff:\n"
         << "  CSV tho     : results/benchmark_strassen_cutoff_raw.csv\n"
         << "  CSV tong hop: results/benchmark_strassen_cutoff_summary.csv\n";
    return 0;
}

int main(int argc, char** argv) {
    namespace fs = std::filesystem;
    fs::create_directories("results");

    const string mode = argc > 1 ? argv[1] : "all";
    if (mode == "scale") {
        return runScaleBenchmark();
    }
    if (mode == "cutoff") {
        return runCutoffBenchmark();
    }
    if (mode == "all") {
        if (runScaleBenchmark() != 0) return 1;
        return runCutoffBenchmark();
    }

    cerr << "Cach dung: " << argv[0] << " [all|scale|cutoff]\n";
    return 2;
}
