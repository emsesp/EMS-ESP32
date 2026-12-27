// fake network for test/test_api/test_telnet.h, which is the only one to include it

#pragma once

#include <Printable.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <unistd.h>

#include <map>
#include <memory>
#include <string>

#include <lwip/sockets.h>

#ifndef TCP_KEEPIDLE
#define TCP_KEEPIDLE TCP_KEEPALIVE // macOS
#endif

namespace telnet_stubs {

// one end of a real socket pair, so select() works on it. Shared, as copies of a WiFiClient share the socket.
struct Connection {
    int                sockets[2] = {-1, -1};
    std::string        in;  // from the user
    std::string        out; // to the user
    bool               open = true;
    std::map<int, int> options;

    Connection() {
        if (socketpair(AF_UNIX, SOCK_STREAM, 0, sockets) == 0) {
            fcntl(sockets[0], F_SETFL, O_NONBLOCK);
        }
    }
    ~Connection() {
        ::close(sockets[0]);
        ::close(sockets[1]);
    }

    // the user's side stops reading
    void fill() {
        const char data[1024] = {0};
        while (::send(sockets[0], data, sizeof(data), 0) > 0) {
        }
    }
};

struct Address : public Printable {
    size_t printTo(Print & p) const override {
        return p.print("10.0.0.1");
    }
};

class Client {
  public:
    Client() = default;
    explicit Client(std::shared_ptr<Connection> connection)
        : connection_(std::move(connection)) {
    }

    explicit operator bool() {
        return connected();
    }
    bool connected() {
        return connection_ && connection_->open;
    }
    int fd() const {
        return connection_ && connection_->open ? connection_->sockets[0] : -1;
    }
    int read() {
        if (!connected() || connection_->in.empty()) {
            return -1;
        }
        const uint8_t c = connection_->in.front();
        connection_->in.erase(0, 1);
        return c;
    }
    size_t write(const uint8_t * data, size_t size) {
        if (!connected()) {
            return 0;
        }
        connection_->out.append(reinterpret_cast<const char *>(data), size);
        return size;
    }
    size_t println(const char * text) {
        const std::string line = std::string(text) + "\r\n";
        return write(reinterpret_cast<const uint8_t *>(line.data()), line.size());
    }
    void stop() {
        if (connection_) {
            connection_->open = false;
        }
    }
    int setNoDelay(bool) {
        return 0;
    }
    int setOption(int option, int * value) {
        connection_->options[option] = *value;
        return 0;
    }
    Address remoteIP() const {
        return {};
    }
    uint16_t remotePort() const {
        return 1234;
    }

  private:
    std::shared_ptr<Connection> connection_;
};

inline std::shared_ptr<Connection> incoming; // the next connection to accept

class Server {
  public:
    explicit Server(uint16_t) {
    }
    void begin() {
    }
    Client accept() {
        return Client(std::move(incoming));
    }
};

} // namespace telnet_stubs
