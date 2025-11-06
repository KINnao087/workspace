#include <arpa/inet.h>
#include <fcntl.h>
#include <poll.h>
#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <cstdio>
#include <cstring>
#include <string>
#include <signal.h>

// 将 fd 设为非阻塞
int set_nonblock(int fd) {
    int fl = fcntl(fd, F_GETFL, 0);
    if (fl < 0) return -1;
    return fcntl(fd, F_SETFL, fl | O_NONBLOCK);
}

// 非阻塞 connect（无限等待，直到成功或出现致命错误）
int nb_connect_forever(int fd, const sockaddr* sa, socklen_t slen) {
    for (;;) {
        if (::connect(fd, sa, slen) == 0) return 0;
        if (errno != EINPROGRESS) {
            // 立即错误（如 ECONNREFUSED），等待就绪再检查
        }
        pollfd pfd{fd, POLLOUT, 0};
        int rc = ::poll(&pfd, 1, -1); // 无限等待写就绪
        if (rc < 0) {
            if (errno == EINTR) continue; // 信号打断，重来
            return -1;
        }
        int err = 0; socklen_t len = sizeof(err);
        if (getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &len) < 0) return -1;
        if (err == 0) return 0;      // 连接成功
        errno = err;
        // 这里决定“是否无限重试连接”：
        // 若你希望遇到拒绝也继续等，注释掉下面 return，再循环即可。
        // 为了“无限等待直到连上”，我们小睡一下继续重试：
        ::sleep(1);
        // 继续下一轮 poll/getsockopt，直到连接成功
    }
}

// 写满 n 字节（无限等待，直到写完或错误）
ssize_t write_all_forever(int fd, const void* buf, size_t n) {
    const char* p = static_cast<const char*>(buf);
    size_t left = n;
    while (left) {
        ssize_t w = ::send(fd, p, left, MSG_NOSIGNAL);
        if (w > 0) { p += w; left -= w; continue; }
        if (w < 0 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
            pollfd pfd{fd, POLLOUT, 0};
            if (::poll(&pfd, 1, -1) < 0) {
                if (errno == EINTR) continue;
                return -1;
            }
            continue;
        }
        return -1; // 其他错误（如 EPIPE/ECONNRESET）
    }
    return n;
}

// 读满 n 字节（无限等待，直到读完或错误/对端关闭）
ssize_t read_n_forever(int fd, void* buf, size_t n) {
    char* p = static_cast<char*>(buf);
    size_t left = n;
    while (left) {
        ssize_t r = ::recv(fd, p, left, 0);
        if (r > 0) { p += r; left -= r; continue; }
        if (r == 0) return 0; // 对端关闭
        if (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR) {
            pollfd pfd{fd, POLLIN, 0};
            if (::poll(&pfd, 1, -1) < 0) {
                if (errno == EINTR) continue;
                return -1;
            }
            continue;
        }
        return -1; // 其他错误
    }
    return n;
}

int main() {
    // 避免 SIGPIPE
    ::signal(SIGPIPE, SIG_IGN);

    const char* ip = "127.0.0.1";
    uint16_t port = 8080;

    int fd = ::socket(AF_INET, SOCK_STREAM, 0);
    if (fd < 0) { perror("socket"); return 1; }
    set_nonblock(fd);

    sockaddr_in sa{};
    sa.sin_family = AF_INET;
    sa.sin_port = htons(port);
    if (::inet_pton(AF_INET, ip, &sa.sin_addr) != 1) { perror("inet_pton"); return 1; }

    if (nb_connect_forever(fd, (sockaddr*)&sa, sizeof(sa)) != 0) {
        perror("connect");
        return 1;
    }
    std::printf("connected to %s:%u\n", ip, port);

    // 示例：循环发送并持续接收回显
    const std::string payload = "hello";
    uint32_t len = payload.size(); // 若服务端用网络序，则用 htonl(len)/ntohl
    // 持续发送 10 次
    for (int i = 0; i < 10; ++i) {
        if (write_all_forever(fd, &len, 4) != 4) { perror("send len"); return 1; }
        if (write_all_forever(fd, payload.data(), payload.size()) != (ssize_t)payload.size()) {
            perror("send body"); return 1;
        }
    }

    // 持续接收直到服务器关闭（或出错）
    for (;;) {
        uint32_t rlen = 0;
        ssize_t hr = read_n_forever(fd, &rlen, 4);
        if (hr == 0) {                 // 服务器关闭
            std::fprintf(stderr, "server closed\n");
            break;
        }
        if (hr < 0) {
            std::perror("recv len");
            break;
        }
        std::string buf(rlen, '\0');
        ssize_t br = read_n_forever(fd, &buf[0], rlen);
        if (br == 0) {
            std::fprintf(stderr, "server closed (mid-frame)\n");
            break;
        }
        if (br < 0) {
            std::perror("recv body");
            break;
        }
        std::printf("len=%u recv=%s\n", rlen, std::string(buf.data(), rlen).c_str());
    }

    ::close(fd);
    return 0;
}