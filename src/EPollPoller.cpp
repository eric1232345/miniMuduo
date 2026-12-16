#include "minimuduo/EPollPoller.h"
#include "minimuduo/Channel.h"

#include <sys/epoll.h>
#include <unistd.h>
#include <cerrno>
#include <system_error>
#include <stdexcept>

namespace minimuduo {

// Create the epoll instance
EPollPoller::EPollPoller()
    : epfd_(epoll_create1(EPOLL_CLOEXEC))
{
    if (epfd_ < 0)
        throw std::system_error(
            errno,
            std::generic_category(),
            "epoll_create1"
        );
}

// Release the epoll instance
EPollPoller::~EPollPoller()
{
    close(epfd_);
}

// Register, modify or remove a Channel
void EPollPoller::updateChannel(Channel* channel)
{
    int fd = channel->fd();

    auto it = channels_.find(fd);

    bool registered = it != channels_.end();

    if (registered && it->second != channel)
        throw std::logic_error(
            "fd already registered by another Channel"
        );

    if (!registered && channel->events() == 0)
        return;

    int op;

    if (channel->events() == 0)
        op = EPOLL_CTL_DEL;
    else if (!registered)
        op = EPOLL_CTL_ADD;
    else
        op = EPOLL_CTL_MOD;

    epoll_event event{};

    event.events = channel->events();
    event.data.fd = fd;

    if (epoll_ctl(
            epfd_,
            op,
            fd,
            op == EPOLL_CTL_DEL ? nullptr : &event
        ) < 0)
    {
        throw std::system_error(
            errno,
            std::generic_category(),
            "epoll_ctl"
        );
    }

    if (op == EPOLL_CTL_DEL)
        channels_.erase(fd);

    else if (op == EPOLL_CTL_ADD)
        channels_.emplace(fd, channel);
}

// Wait for ready events
std::vector<Channel*> EPollPoller::poll(int timeoutMs)
{
    constexpr int MAX_EVENTS = 64;

    epoll_event ready[MAX_EVENTS]{};

    int n = epoll_wait(
        epfd_,
        ready,
        MAX_EVENTS,
        timeoutMs
    );

    if (n < 0)
    {
        if (errno == EINTR)
            return {};

        throw std::system_error(
            errno,
            std::generic_category(),
            "epoll_wait"
        );
    }

    std::vector<Channel*> active;

    active.reserve(n);

    for (int i = 0; i < n; ++i)
    {
        auto it = channels_.find(
            ready[i].data.fd
        );

        if (it != channels_.end())
        {
            Channel* channel = it->second;

            channel->setRevents(
                ready[i].events
            );

            active.push_back(channel);
        }
    }

    return active;
}

}