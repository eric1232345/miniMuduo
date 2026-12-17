#pragma once

#include <netinet/in.h>
#include <cstdint>
#include <string>

namespace minimuduo {

class InetAddress {
public:
    InetAddress(
        const std::string& ip = "0.0.0.0",
        std::uint16_t port = 0
    );

    explicit InetAddress(
        const sockaddr_in& addr
    ) noexcept
        : addr_(addr)
    {
    }

    const sockaddr_in& addr() const
    {
        return addr_;
    }

    std::string toIpPort() const;

private:
    sockaddr_in addr_{};
};

}