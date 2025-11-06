#pragma once

#include <ctime>
#include <iomanip>
#include <sstream>
#include <iostream>
#include <string>

namespace inza {
class Timestamp {
    time_t secsinceepoch_;          // 一个整数表示从现在到1970年过去的秒数

public:
    Timestamp();                    // 默认是当前时间
    Timestamp(time_t sec);          // 一个整数表示需要初始化的事件

    static Timestamp now();         // 返回当前时间戳对象

    time_t toInt() const;           // 返回整数表示时间
    std::string toString() const;   // 字符串格式的时间
    int operator-(const Timestamp& b) const;    // 返回两段时间的差距

    friend std::ostream& operator<<(std::ostream& out, const Timestamp& timestamp);
};

};