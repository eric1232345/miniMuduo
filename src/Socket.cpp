#include "minimuduo/Socket.h"
#include "minimuduo/InetAddress.h"

#include <sys/socket.h>
#include <unistd.h>
#include <cerrno>
#include <system_error>
#include <utility>

namespace minimuduo {

// Create a non-blocking TCP socket
Socket::Socket()
    : fd_(::socket(
        AF_INET,
        SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
        0
    ))
{
    if (fd_ < 0)
        throw std::system_error(
            errno,
            std::generic_category(),
            "socket"
        );
}

// Release the owned fd
Socket::~Socket()
{
    if (fd_ >= 0)
        ::close(fd_);
}

// Move constructor
Socket::Socket(Socket&& other) noexcept
    : fd_(std::exchange(other.fd_, -1))
{
}

// Move assignment
Socket& Socket::operator=(Socket&& other) noexcept
{
    if (this != &other)
    {
        if (fd_ >= 0)
            ::close(fd_);

        fd_ = std::exchange(other.fd_, -1);
    }

    return *this;
}

// Allow address reuse
void Socket::setReuseAddr(bool on)
{
    int opt = on ? 1 : 0;

    if (::setsockopt(
            fd_,
            SOL_SOCKET,
            SO_REUSEADDR,
            &opt,
            sizeof(opt)
        ) < 0)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "setsockopt"
        );
    }
}

// Bind the socket to an address
void Socket::bindAddress(
    const InetAddress& address
)
{
    if (::bind(
            fd_,
            reinterpret_cast<const sockaddr*>(
                &address.addr()
            ),
            sizeof(sockaddr_in)
        ) < 0)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "bind"
        );
    }
}

// Start listening
void Socket::listen()
{
    if (::listen(fd_, SOMAXCONN) < 0)
        throw std::system_error(
            errno,
            std::generic_category(),
            "listen"
        );
}

// Accept a new connection
int Socket::accept(InetAddress& peerAddress)
{
    sockaddr_in peer{};

    socklen_t len = sizeof(peer);

    int connfd = ::accept4(
        fd_,
        reinterpret_cast<sockaddr*>(&peer),
        &len,
        SOCK_NONBLOCK | SOCK_CLOEXEC
    );

    if (connfd >= 0)
    {
        peerAddress = InetAddress(peer);
    }

    return connfd;
}

}