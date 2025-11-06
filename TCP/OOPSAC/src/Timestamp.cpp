#include "Timestamp.h"
/**
class Timestamp {
    time_t secsinceepoch_;          // 一个整数表示从现在到1970年过去的秒数

public:
    Timestamp();                    // 默认是当前时间
    Timestamp(time_t sec);          // 一个整数表示需要初始化的事件

    static Timestamp now();         // 返回当前时间戳对象

    time_t toInt() const;           // 返回整数表示时间
    std::string toString() const;   // 字符串格式的时间

    friend std::ostream& operator<<(std::ostream& out, const Timestamp& timestamp);
};
*/

namespace inza {
// 默认是当前时间
Timestamp::Timestamp() {
    secsinceepoch_ = time(0);
}  

// 一个整数表示需要初始化的事件               
Timestamp::Timestamp(time_t sec) : secsinceepoch_(sec) {}  

// 返回当前时间戳对象
Timestamp Timestamp::now() {
    return Timestamp();
}

// 返回整数表示时间
time_t Timestamp::toInt() const {
    return secsinceepoch_;
} 
// 字符串格式的时间        
std::string Timestamp::toString() const {
    char buf[32] = {0};
    tm* tm_time = localtime(&secsinceepoch_);
    snprintf(buf, 32, "%4d-%02d-%02d%02d:%02d:%02d",
        tm_time->tm_year + 1900,
        tm_time->tm_mon + 1,
        tm_time->tm_mday,
        tm_time->tm_hour,
        tm_time->tm_min,
        tm_time->tm_sec
    );
    return buf;
}

// 返回两段时间的差距
int Timestamp::operator-(const Timestamp& b) const {
    return secsinceepoch_ - b.secsinceepoch_;
}

std::ostream& operator<<(std::ostream& out, const Timestamp& timestamp) {
    out << timestamp.toString();
    return out;
}

}