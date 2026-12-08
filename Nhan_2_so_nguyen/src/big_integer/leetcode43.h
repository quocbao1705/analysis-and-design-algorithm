// leetcode43.h — LeetCode 43 "Multiply Strings", giải bằng nhân cổ điển O(n*m).
// Nộp lên LeetCode: LeetCode chỉ nhận một file, nên dán nội dung big_integer.h,
// classical.cpp (bỏ dòng #include "big_integer.h") rồi class Solution bên dưới vào cùng một file.
#pragma once

#include <string>

#include "big_integer.h"

class Solution {
public:
    std::string multiply(std::string num1, std::string num2) {
        big_integer::Num p = big_integer::classical_multiply(big_integer::from_string(num1),
                                                             big_integer::from_string(num2));
        return big_integer::to_string(p);
    }
};
