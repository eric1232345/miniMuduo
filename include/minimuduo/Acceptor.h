#pragma once

#include "minimuduo/Socket.h"
#include "minimuduo/Channel.h"
#include "minimuduo/InetAddress.h"

#include <functional>
#include <utility>

namespace minimuduo {

class EventLoop;

class Acceptor {
public:
    using NewConnectionCallback =
        std::function<void(
            Socket,
            const InetAddress&
        )>;

    Acceptor(
        EventLoop* loop,
        const InetAddress& listenAddress
    );

    ~Acceptor() noexcept;

    void setNewConnectionCallback(
        NewConnectionCallback cb
    )
    {
        newConnectionCallback_ = std::move(cb);
    }

    void listen();

private:
    void handleRead();

    Socket listenSocket_;

    Channel listenChannel_;

    NewConnectionCallback newConnectionCallback_;
};

}