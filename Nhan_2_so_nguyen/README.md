# Nhân 2 số nguyên — phần của Project_Algorithm

Phần này gồm 2 giải thuật: **nhân cổ điển** `Θ(n²)` và **Karatsuba** `Θ(n^1.585)` (có phiên bản lai với ngưỡng cutoff).
Thư mục này chạy độc lập (có CMakeLists riêng). Phần nhân ma trận do thành viên 3 làm riêng; khi gộp vào Project_Algorithm, chép `src/big_integer`, `tests/test_integer.cpp`, `benchmark/*_integer.*`, `data`, `results` và các đích trong CMakeLists vào cây chung.

## Cấu trúc

```
Nhân 2 số nguyên/
├── src/big_integer/
│   ├── big_integer.h      Khai báo, kiểu Num, hàm tiện ích (from_string, to_string, add, sub), bộ đếm phép toán
│   ├── classical.cpp      Nhân cổ điển
│   ├── karatsuba.cpp      Karatsuba (có tham số cutoff)
│   └── leetcode43.h       Lời giải LeetCode 43 (Multiply Strings) dựa trên nhân cổ điển
├── tests/test_integer.cpp Kiểm thử đúng đắn: đọc data/*.txt, so với đáp án
├── benchmark/
│   ├── benchmark_integer.cpp  Đo thời gian + số phép nhân limb (scale / cutoff / crossover)
│   └── plot_integer.py        Vẽ đồ thị từ CSV, tính độ dốc log-log và hằng số c
├── data/
│   ├── gen_tests.py       Sinh bộ test (seed cố định = 20261204) với đáp án tính bằng Python
│   └── *.txt              known_small.txt + 40 tệp n<size>_<loại>_<k>.txt
├── results/
│   ├── integer_results.csv    Số liệu thô (n, loại dữ liệu, giải thuật, thời gian, số phép toán)
│   ├── cutoff_results.csv, crossover_results.csv
│   └── *.png, fit_summary.txt Đồ thị và số liệu fit
├── main.cpp               Chạy theo định dạng SPOJ MUL
├── CMakeLists.txt
└── README.md
```

## Biên dịch và chạy

Yêu cầu: trình biên dịch C++17, CMake ≥ 3.16, Python 3 (đồ thị cần thêm `matplotlib`).

```bash
cmake -S . -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build

cmake --build build --target run_tests       # sinh dữ liệu + chạy kiểm thử   (chụp màn hình phần này)
cmake --build build --target run_benchmark   # đo thời gian + vẽ đồ thị        (ghi vào results/)
ctest --test-dir build                       # chạy kiểm thử qua CTest
```

Lưu ý: phải build **Release** khi đo thời gian. Trên Windows/Visual Studio dùng `--config Release`.

Chạy tay từng chương trình:

```bash
./build/test_integer data                           # kiểm thử
./build/benchmark_integer scale data results/integer_results.csv
./build/benchmark_integer cutoff results/cutoff_results.csv
./build/benchmark_integer crossover results/crossover_results.csv
python3 benchmark/plot_integer.py
printf "2\n123 456\n99999 99999\n" | ./build/main            # Karatsuba (mặc định)
printf "2\n123 456\n99999 99999\n" | ./build/main classical  # nhân cổ điển
```

## Bộ test

Mỗi tệp trong `data/` có dạng: dòng 1 là số ca `T`; mỗi ca gồm 3 dòng `a`, `b`, `đáp án`.
Tên tệp `n<size>_<loại>_<k>.txt`, trong đó `size` là số chữ số mỗi thừa số, loại là:

| Loại | Nội dung |
|---|---|
| `random` | hai số ngẫu nhiên (3 bộ mỗi mức) |
| `worst`  | hai số toàn chữ số 9 (mọi phép nhân sinh nhớ nhiều nhất) |
| `best`   | `10^(n-1)` nhân số ngẫu nhiên (hầu hết limb bằng 0) |

8 mức `size`: 100, 500, 1000, 5000, 10000, 20000, 50000, 100000 → 5 bộ mỗi mức. `known_small.txt` có 10 ca nhỏ với đáp án viết tay
(số 0, số có chữ số 0 ở đầu, `999×999`, ...). Sinh lại bằng `python3 data/gen_tests.py` (seed cố định nên ra y hệt).

## Ánh xạ với đề

| Link | Giải thuật | Nằm ở đâu |
|---|---|---|
| LeetCode 43 – Multiply Strings | nhân cổ điển | `src/big_integer/leetcode43.h` |
| SPOJ MUL – Fast Multiplication | Karatsuba | `main.cpp` |

Nộp LeetCode: chỉ nhận một file, nên dán `big_integer.h`, `classical.cpp` (bỏ dòng `#include "big_integer.h"`) và class `Solution` vào cùng một file.

## Quy ước cài đặt

- Số lưu trong `std::vector<long long>`, mỗi phần tử ("limb") là 4 chữ số thập phân (cơ số 10⁴), limb thấp ở đầu vector.
- "Phép toán cơ bản" trong thực nghiệm = số phép nhân hai limb (`g_basic_ops`).
- `cutoff` tính theo limb (1 limb = 4 chữ số). Mặc định 32 limb = 128 chữ số. Tối thiểu 2.
