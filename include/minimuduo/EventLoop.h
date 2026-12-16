#pragma once

#include "minimuduo/EPollPoller.h"

namespace minimuduo {

class Channel;

class EventLoop {
public:
    void loop();

    void quit()
    {
        quit_ = true;
    }

    void updateChannel(Channel* channel);

private:
    EPollPoller poller_;

    bool quit_ = false;
};

}