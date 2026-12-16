#pragma once

#include <unordered_map>
#include <vector>

namespace minimuduo {

class Channel;

class EPollPoller {
public:
    EPollPoller();
    ~EPollPoller();

    EPollPoller(const EPollPoller&) = delete;
    EPollPoller& operator=(const EPollPoller&) = delete;

    std::vector<Channel*> poll(int timeoutMs);

    void updateChannel(Channel* channel);

private:
    int epfd_;

    std::unordered_map<int, Channel*> channels_;
};

}