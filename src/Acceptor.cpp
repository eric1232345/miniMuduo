#include "minimuduo/Acceptor.h"

#include <cerrno>
#include <exception>
#include <system_error>
#include <utility>

namespace minimuduo {

Acceptor::Acceptor(
    EventLoop* loop,
    const InetAddress& listenAddress
)
    : listenSocket_(),
      listenChannel_(loop, listenSocket_.fd())
{
    listenSocket_.setReuseAddr(true);

    listenSocket_.bindAddress(listenAddress);

    listenChannel_.setReadCallback([this]() {
        handleRead();
    });
}

// Remove the listening Channel before closing fd
Acceptor::~Acceptor() noexcept
{
    try
    {
        listenChannel_.disableAll();
    }
    catch (...)
    {
        std::terminate();
    }
}

void Acceptor::listen()
{
    listenSocket_.listen();

    listenChannel_.enableReading();
}

void Acceptor::handleRead()
{
    while (true)
    {
        InetAddress peerAddress;

        int connfd =
            listenSocket_.accept(peerAddress);

        if (connfd >= 0)
        {
            Socket connection(connfd);

            if (newConnectionCallback_)
            {
                newConnectionCallback_(
                    std::move(connection),
                    peerAddress
                );
            }

            continue;
        }

        if (errno == EINTR ||
            errno == ECONNABORTED)
        {
            continue;
        }

        if (errno == EAGAIN ||
            errno == EWOULDBLOCK)
        {
            break;
        }

        throw std::system_error(
            errno,
            std::generic_category(),
            "accept4"
        );
    }
}

}