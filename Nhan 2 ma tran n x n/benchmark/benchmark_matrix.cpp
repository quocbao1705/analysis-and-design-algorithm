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
#include <set>
#include <sstream>
#include <string>
#include <tuple>
#include <vector>

using namespace std;
using Clock = chrono::steady_clock;

static constexpr int RUNS_PER_SIZE = 5;
static constexpr int HYBRID_CUTOFF = 64;
static const vector<int> SIZES = {4, 8, 16, 32, 64, 128, 192, 256, 512};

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

static void writeRawRow(ostream& raw, const string& algorithm, int n, int run,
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
                               ostream& raw,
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

int main(int argc, char** argv) {
    const string mode = argc > 1 ? argv[1] : "all";
    if (mode != "all" && mode != "scale" && mode != "cutoff") {
        cerr << "Cach dung: " << argv[0] << " [all|scale|cutoff]\n";
        return 2;
    }

    // Ghi rieng cac lan chay mot phan de bao toan ket qua day du.
    filesystem::path directory = "results";
    if (mode != "all") directory /= mode;
    filesystem::create_directories(directory);

    ostringstream raw;
    raw << "algorithm,n,run,cutoff,padded_n,time_ns,multiplications,additions,"
           "assignments,comparisons,recursive_calls,correct\n";
    map<tuple<string, int, int>, MeasurementSummary> measurements;

    for (int n : SIZES) {
        const bool scale = mode != "cutoff" && n != 512;
        const bool sweep = mode != "scale" && (n == 128 || n == 256 || n == 512);
        if (!scale && !sweep) continue;

        Matrix A, B;
        if (n == 512) {
            mt19937 rng(42);
            A = generateRandomMatrix(n, rng);
            B = generateRandomMatrix(n, rng);
        } else {
            const string path = matrixFilePath(n);
            if (!readMatrixPair(path, A, B)) return 1;
            if (!hasExpectedSize(A, n) || !hasExpectedSize(B, n)) {
                cerr << "Kich thuoc du lieu khong khop voi n=" << n << " trong " << path << "\n";
                return 1;
            }
        }

        const Matrix reference = classicalMultiply(A, B);
        if (!benchmarkAlgorithm(
                "classical", n, 0, n, reference,
                [&](OpCounter& c) { return classicalMultiply(A, B, c); },
                raw, measurements)) {
            return 1;
        }

        const int paddedSize = nextPowerOfTwo(n);
        set<int> strassenCutoffs;
        if (scale) {
            for (int cutoff : {1, HYBRID_CUTOFF}) {
                const string name = cutoff == 1 ? "divide_conquer" : "divide_conquer_hybrid";
                if (!benchmarkAlgorithm(
                        name, n, cutoff, paddedSize, reference,
                        [&](OpCounter& c) { return divideConquerMultiply(A, B, cutoff, c); },
                        raw, measurements)) {
                    return 1;
                }
                strassenCutoffs.insert(cutoff);
            }
        }

        // Hop cac nguong cua hai thi nghiem, moi (n, cutoff) chi do mot lan.
        if (sweep) {
            for (int cutoff = n == 512 ? 8 : 1; cutoff <= n; cutoff *= 2) {
                strassenCutoffs.insert(cutoff);
            }
        }
        for (int cutoff : strassenCutoffs) {
            const string name = cutoff == 1 ? "strassen" : "strassen_hybrid";
            const int padded = n <= cutoff ? n : paddedSize;
            if (!benchmarkAlgorithm(
                    name, n, cutoff, padded, reference,
                    [&](OpCounter& c) { return strassenMultiply(A, B, cutoff, c); },
                    raw, measurements)) {
                return 1;
            }
        }
        cout << "Da benchmark n=" << n << '\n' << flush;
    }

    ofstream rawFile(directory / "benchmark_matrix_raw.csv");
    ofstream summary(directory / "benchmark_matrix_summary.csv");
    rawFile << raw.str();
    writeSummary(summary, measurements);
    rawFile.close();
    summary.close();
    if (!rawFile || !summary) {
        cerr << "Khong ghi duoc ket qua benchmark vao " << directory << '\n';
        return 1;
    }
    cout << "Da ghi " << measurements.size() << " cau hinh x " << RUNS_PER_SIZE
         << " lan vao " << directory << '\n';
    return 0;
}
