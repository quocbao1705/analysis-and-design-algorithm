#!/usr/bin/env python3
"""Sinh bộ test cố định (seed cố định) cho bài nhân số nguyên lớn.

Đáp án của bộ ngẫu nhiên/tốt nhất/xấu nhất được tính bằng số nguyên của Python
(chính xác, độc lập với code C++). Bộ known_small.txt có đáp án viết tay.
"""
import os
import random
import sys

if hasattr(sys, "set_int_max_str_digits"):
    sys.set_int_max_str_digits(0)  # Python 3.11+ giới hạn đổi int<->str

SEED = 20261204
SIZES = [100, 500, 1000, 5000, 10000, 20000, 50000, 100000]  # 8 mức kích thước (số chữ số)
RANDOM_CASES = 3  # số bộ ngẫu nhiên mỗi mức; cộng thêm 1 bộ worst + 1 bộ best = 5
OUT = os.path.dirname(os.path.abspath(__file__))  # file test nằm cùng thư mục data/


def rand_num(rng, n):
    """Số ngẫu nhiên có đúng n chữ số (chữ số đầu khác 0)."""
    return str(rng.randint(1, 9)) + "".join(rng.choice("0123456789") for _ in range(n - 1))


def write_cases(path, cases):
    with open(path, "w") as f:
        f.write(f"{len(cases)}\n")
        for a, b, expected in cases:
            f.write(f"{a}\n{b}\n{expected}\n")


def write_known_small():
    # (a, b, đáp án viết tay) — kiểm tra trường hợp biên và đáp án biết trước
    known = [
        ("0", "12345", "0"),
        ("1", "1", "1"),
        ("9", "9", "81"),
        ("123", "456", "56088"),
        ("999", "999", "998001"),
        ("9999", "9999", "99980001"),
        ("1000000", "1000000", "1000000000000"),
        ("0001", "0002", "2"),
        ("12345678901234567890", "98765432109876543210",
         "1219326311370217952237463801111263526900"),
        ("99999999999999999999999999999999", "2",
         "199999999999999999999999999999998"),
    ]
    for a, b, e in known:  # đảm bảo đáp án viết tay đúng
        assert str(int(a) * int(b)) == e, (a, b)
    write_cases(os.path.join(OUT, "known_small.txt"), known)


def main():
    os.makedirs(OUT, exist_ok=True)
    write_known_small()
    rng = random.Random(SEED)
    count = 0
    for n in SIZES:
        for k in range(1, RANDOM_CASES + 1):
            a, b = rand_num(rng, n), rand_num(rng, n)
            write_cases(os.path.join(OUT, f"n{n}_random_{k}.txt"),
                        [(a, b, str(int(a) * int(b)))])
            count += 1
        a = b = "9" * n  # xấu nhất: mọi phép nhân đều sinh nhớ
        write_cases(os.path.join(OUT, f"n{n}_worst_1.txt"), [(a, b, str(int(a) * int(b)))])
        a = "1" + "0" * (n - 1)  # tốt nhất: lũy thừa 10, gần như toàn chữ số 0
        b = rand_num(rng, n)
        write_cases(os.path.join(OUT, f"n{n}_best_1.txt"), [(a, b, str(int(a) * int(b)))])
        count += 2
    print(f"Đã sinh {count} tệp test lớn + known_small.txt vào {OUT}")


if __name__ == "__main__":
    main()
