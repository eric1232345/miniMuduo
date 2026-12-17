#pragma once

namespace minimuduo {

class InetAddress;

class Socket {
public:
    Socket();

    explicit Socket(int fd) noexcept
        : fd_(fd)
    {
    }

    ~Socket();

    // Disable copying
    Socket(const Socket&) = delete;
    Socket& operator=(const Socket&) = delete;

    // Allow moving
    Socket(Socket&& other) noexcept;

    Socket& operator=(Socket&& other) noexcept;

    int fd() const
    {
        return fd_;
    }

    void setReuseAddr(bool on);

    void bindAddress(
        const InetAddress& address
    );

    void listen();

    int accept(
        InetAddress& peerAddress
    );

private:
    int fd_;
};

}