#include "minimuduo/Channel.h"
#include "minimuduo/EventLoop.h"

#include <sys/epoll.h>
#include <stdexcept>

namespace minimuduo {

Channel::Channel(EventLoop* loop, int fd)
    : loop_(loop), fd_(fd)
{
}

void Channel::updateEvents(std::uint32_t events)
{
    if (events == events_)
        return;

    auto old = events_;
    events_ = events;

    try {
        loop_->updateChannel(this);
    } catch (...) {
        events_ = old;
        throw;
    }
}

void Channel::enableReading()
{
    updateEvents(events_ | EPOLLIN);
}

void Channel::disableReading()
{
    updateEvents(events_ & ~EPOLLIN);
}

void Channel::enableWriting()
{
    updateEvents(events_ | EPOLLOUT);
}

void Channel::disableWriting()
{
    updateEvents(events_ & ~EPOLLOUT);
}

void Channel::disableAll()
{
    updateEvents(0);
}

void Channel::handleEvent()
{
    if (events_ == 0)
        return;

    if ((revents_ & EPOLLERR) ||
        ((revents_ & EPOLLHUP) &&
         !(events_ & EPOLLIN)))
    {
        if (errorCallback_)
            errorCallback_();
        else
            throw std::runtime_error(
                "Channel socket error"
            );

        return;
    }

    if ((events_ & EPOLLIN) &&
        (revents_ & (EPOLLIN | EPOLLHUP)))
    {
        if (readCallback_)
            readCallback_();
    }

    if ((events_ & EPOLLOUT) &&
        (revents_ & EPOLLOUT))
    {
        if (writeCallback_)
            writeCallback_();
    }
}

}