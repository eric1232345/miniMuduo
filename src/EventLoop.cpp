#include "minimuduo/EventLoop.h"
#include "minimuduo/Channel.h"

namespace minimuduo {

void EventLoop::loop()
{
    while (!quit_)
    {
        auto active = poller_.poll(-1);

        for (Channel* channel : active)
        {
            channel->handleEvent();
        }
    }
}

void EventLoop::updateChannel(Channel* channel)
{
    poller_.updateChannel(channel);
}

}
