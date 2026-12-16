#include "minimuduo/EventLoop.h"
#include "minimuduo/Channel.h"

#include <sys/socket.h>
#include <unistd.h>

#include <iostream>
#include <string>
#include <stdexcept>
#include <cstdio>

using namespace minimuduo;

int main()
{
    int fds[2];

    // Create two connected local sockets
    if (socketpair(
            AF_UNIX,
            SOCK_STREAM | SOCK_NONBLOCK | SOCK_CLOEXEC,
            0,
            fds
        ) < 0)
    {
        perror("socketpair");
        return 1;
    }

    int result = 0;

    try
    {
        EventLoop loop;

        Channel client(&loop, fds[0]);
        Channel server(&loop, fds[1]);

        std::string echoed;

        // Client write callback
        client.setWriteCallback([&]() {
            const char msg[] = "ping";

            if (send(
                    client.fd(),
                    msg,
                    sizeof(msg) - 1,
                    MSG_NOSIGNAL
                ) != 4)
            {
                throw std::runtime_error(
                    "demo send failed"
                );
            }

            std::cout << "Client sent: ping\n";

            client.disableWriting();
        });

        // Server read callback
        server.setReadCallback([&]() {
            char buffer[64];

            ssize_t n = recv(
                server.fd(),
                buffer,
                sizeof(buffer),
                0
            );

            if (n <= 0)
                throw std::runtime_error(
                    "demo recv failed"
                );

            std::cout << "Server received: "
                      << std::string(buffer, n)
                      << '\n';

            if (send(
                    server.fd(),
                    buffer,
                    n,
                    MSG_NOSIGNAL
                ) != n)
            {
                throw std::runtime_error(
                    "demo echo failed"
                );
            }
        });

        // Client read callback
        client.setReadCallback([&]() {
            char buffer[64];

            ssize_t n = recv(
                client.fd(),
                buffer,
                sizeof(buffer),
                0
            );

            if (n <= 0)
                throw std::runtime_error(
                    "demo recv failed"
                );

            echoed.append(buffer, n);

            if (echoed.size() >= 4)
            {
                if (echoed != "ping")
                    throw std::runtime_error(
                        "incorrect echo"
                    );

                std::cout << "Client received: "
                          << echoed << '\n';

                loop.quit();
            }
        });

        // Register interested events
        server.enableReading();

        client.enableReading();
        client.enableWriting();

        // Start the Reactor
        loop.loop();

        // Remove registered channels
        client.disableAll();
        server.disableAll();

        std::cout << "Reactor demo completed.\n";
    }
    catch (const std::exception& e)
    {
        std::cerr << e.what() << '\n';

        result = 1;
    }

    close(fds[0]);
    close(fds[1]);

    return result;
}