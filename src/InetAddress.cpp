#include "minimuduo/InetAddress.h"

#include <arpa/inet.h>
#include <cerrno>
#include <stdexcept>
#include <system_error>

namespace minimuduo {

InetAddress::InetAddress(
    const std::string& ip,
    std::uint16_t port
)
{
    addr_.sin_family = AF_INET;

    addr_.sin_port = htons(port);

    if (inet_pton(
            AF_INET,
            ip.c_str(),
            &addr_.sin_addr
        ) != 1)
    {
        throw std::invalid_argument(
            "Invalid IPv4 address: " + ip
        );
    }
}

std::string InetAddress::toIpPort() const
{
    char ip[INET_ADDRSTRLEN]{};

    if (!inet_ntop(
            AF_INET,
            &addr_.sin_addr,
            ip,
            sizeof(ip)
        ))
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "inet_ntop"
        );
    }

    return std::string(ip) + ":" +
           std::to_string(ntohs(addr_.sin_port));
}

}