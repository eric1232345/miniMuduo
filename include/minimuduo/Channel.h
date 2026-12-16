#pragma once

#include <cstdint>
#include <functional>
#include <utility>

namespace minimuduo {

class EventLoop;

class Channel {
public:
    using Callback = std::function<void()>;

    Channel(EventLoop* loop, int fd);

    Channel(const Channel&) = delete;
    Channel& operator=(const Channel&) = delete;

    int fd() const { return fd_; }

    std::uint32_t events() const { return events_; }

    void setRevents(std::uint32_t events)
    {
        revents_ = events;
    }

    void setReadCallback(Callback cb)
    {
        readCallback_ = std::move(cb);
    }

    void setWriteCallback(Callback cb)
    {
        writeCallback_ = std::move(cb);
    }

    void setErrorCallback(Callback cb)
    {
        errorCallback_ = std::move(cb);
    }

    void enableReading();
    void disableReading();

    void enableWriting();
    void disableWriting();

    void disableAll();

    void handleEvent();

private:
    void updateEvents(std::uint32_t events);

    EventLoop* loop_;
    int fd_;

    std::uint32_t events_ = 0;
    std::uint32_t revents_ = 0;

    Callback readCallback_;
    Callback writeCallback_;
    Callback errorCallback_;
};

}