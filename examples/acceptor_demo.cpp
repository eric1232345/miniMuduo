#include "minimuduo/EventLoop.h"
#include "minimuduo/Acceptor.h"
#include "minimuduo/InetAddress.h"

#include <iostream>
#include <exception>

using namespace minimuduo;

int main()
{
    try
    {
        EventLoop loop;

        InetAddress address(
            "127.0.0.1",
            8080
        );

        Acceptor acceptor(&loop, address);

        int accepted = 0;

        acceptor.setNewConnectionCallback(
            [&](Socket connection,
                const InetAddress& peer)
            {
                std::cout
                    << "New connection: fd = "
                    << connection.fd()
                    << ", peer = "
                    << peer.toIpPort()
                    << std::endl;

                ++accepted;

                if (accepted == 2)
                    loop.quit();
            }
        );

        acceptor.listen();

        std::cout
            << "Listening on "
            << address.toIpPort()
            << std::endl;

        loop.loop();

        std::cout
            << "Acceptor demo completed."
            << std::endl;
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';

        return 1;
    }

    return 0;
}