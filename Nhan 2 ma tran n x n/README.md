# Nhân 2 ma trận vuông n × n

Phần bài toán nhân hai ma trận vuông `n × n` (Đề 11 - Phân tích và Thiết kế Thuật toán), cài đặt và đối chiếu 3 giải thuật bằng C++17:
1. **Nhân cổ điển (`classicalMultiply`)**: độ phức tạp `Θ(n³)`.
2. **Chia để trị 8 phép nhân (`divideConquerMultiply`)**: độ phức tạp `Θ(n³)`, hỗ trợ phiên bản thuần (`cutoff = 1`) và phiên bản lai (`cutoff > 1` chuyển về `classicalMultiply`).
3. **Thuật toán Strassen (`strassenMultiply`)**: độ phức tạp `Θ(n^(log₂ 7)) ≈ Θ(n^2.807)`, hỗ trợ phiên bản thuần (`cutoff = 1`) và phiên bản lai (`cutoff > 1` chuyển về `multiplySmall`).

## Cấu trúc thư mục

```text
Nhan 2 ma tran n x n/
├── .vscode/
│   └── tasks.json                  # Cấu hình biên dịch và chạy các tác vụ trong VS Code
├── src/
│   ├── matrix/matrix.h             # Khai báo Matrix, OpCounter, NO_COUNT và hàm tiện ích
│   ├── classical.cpp               # Giải thuật nhân ma trận cổ điển
│   ├── divideConquer.cpp           # Giải thuật chia để trị 8 phép nhân (hỗ trợ cutoff)
│   └── strassen.cpp                # Giải thuật Strassen thuần và Strassen lai
├── test/
│   ├── classical_test.cpp          # Kiểm thử nhân cổ điển (ví dụ 2x2 + 8 tệp dữ liệu)
│   ├── divideConquer_test.cpp      # Kiểm thử chia để trị đối chiếu với nhân cổ điển
│   └── test_strassen.cpp           # Kiểm thử Strassen và bộ đếm (2x2 + 195 lượt ngẫu nhiên)
├── benchmark/
│   └── benchmark_matrix.cpp        # Đo thời gian, đếm phép toán và kiểm chứng đúng/sai
├── data/
│   └── matrix_n{4,8,16,32,64,128,192,256}.txt
│                                   # 8 bộ dữ liệu đầu vào tạo ngẫu nhiên sẵn
├── results/
│   ├── benchmark_matrix_raw.csv    # Dữ liệu đo chi tiết từng lần chạy (305 lượt)
│   └── benchmark_matrix_summary.csv# Tổng hợp trung bình, độ lệch chuẩn, trung vị, số phép toán
└── leetcode/
    └── leetcode_509_fibonacci.cpp  # Bài toán mở rộng: LeetCode 509 (Fibonacci bằng nhân ma trận 2x2)
```

## Môi trường & Yêu cầu

- **Hệ điều hành:** Windows 11 Home (64-bit)
- **Trình biên dịch:** `g++ 16.2.0` (MSYS2 UCRT64), chuẩn `C++17`, cờ tối ưu `-O2`
- **Thư viện:** Thư viện chuẩn C++17 (không cần cài thêm thư viện bên ngoài)

Kiểm tra nhanh trình biên dịch:

```powershell
g++ --version
```

## Hướng dẫn biên dịch và chạy

Mở terminal tại thư mục `Nhan 2 ma tran n x n`.

### 1. Chạy bộ kiểm thử tính đúng (3 giải thuật)

```powershell
# Kiểm thử Nhân cổ điển (9/9 PASS)
g++ -std=c++17 -Wall -Wextra -O2 -Isrc/matrix test/classical_test.cpp src/classical.cpp -o test/classical_test.exe
.\test\classical_test.exe

# Kiểm thử Chia để trị 8 phép nhân (10/10 PASS)
g++ -std=c++17 -Wall -Wextra -O2 -Isrc/matrix test/divideConquer_test.cpp src/classical.cpp src/divideConquer.cpp -o test/divideConquer_test.exe
.\test\divideConquer_test.exe

# Kiểm thử Strassen (ví dụ 2x2, OpCounter và 195 lượt đối chiếu ngẫu nhiên)
g++ -std=c++17 -Wall -Wextra -O2 -Isrc/matrix test/test_strassen.cpp src/strassen.cpp -o test/test_strassen.exe
.\test\test_strassen.exe
```

### 2. Chạy thực nghiệm đo thời gian và số phép toán

```powershell
g++ -std=c++17 -Wall -Wextra -O2 -Isrc/matrix benchmark/benchmark_matrix.cpp src/classical.cpp src/divideConquer.cpp src/strassen.cpp -o benchmark/benchmark_matrix.exe
.\benchmark\benchmark_matrix.exe
```

- Chương trình đọc 8 bộ dữ liệu `n = 4, 8, 16, 32, 64, 128, 192, 256` trong `data/` và sinh dữ liệu `n = 512` với `mt19937` (`seed = 42`).
- Mỗi cấu hình được chạy khởi động 1 lượt, đếm phép toán 1 lượt riêng (bật `OpCounter`), rồi đo thời gian 5 lần bằng `std::chrono::steady_clock` (tắt đếm với `NO_COUNT`) và đối chiếu kết quả với `classicalMultiply`.
- Kết quả được xuất ra `results/benchmark_matrix_raw.csv` và `results/benchmark_matrix_summary.csv` (61 cấu hình × 5 lần = 305 lượt đo).

### 3. Chạy bài toán mở rộng (LeetCode 509)

```powershell
g++ -std=c++17 -Wall -Wextra -O2 leetcode/leetcode_509_fibonacci.cpp -o leetcode/leetcode_509_fibonacci.exe
.\leetcode\leetcode_509_fibonacci.exe
```
