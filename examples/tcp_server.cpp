#include <iostream>
#include <cstdio>
#include <cerrno>
#include <cstddef>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

// Send all bytes to the peer
bool sendAll(int fd, const char* data, size_t size)
{
    size_t total = 0;

    while (total < size)
    {
        ssize_t n = send(
            fd,
            data + total,
            size - total,
            MSG_NOSIGNAL
        );

        if (n < 0 && errno == EINTR)
        {
            continue;
        }

        if (n <= 0)
        {
            return false;
        }

        total += static_cast<size_t>(n);
    }

    return true;
}

int main()
{
    // 1. Create a TCP socket
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);

    if (listenfd < 0)
    {
        perror("socket");
        return 1;
    }

    // 2. Allow address reuse
    int opt = 1;

    if (setsockopt(
            listenfd,
            SOL_SOCKET,
            SO_REUSEADDR,
            &opt,
            sizeof(opt)) < 0)
    {
        perror("setsockopt");
        close(listenfd);
        return 1;
    }

    // 3. Configure the server address
    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // 4. Bind the socket
    if (bind(
            listenfd,
            reinterpret_cast<sockaddr*>(&serverAddr),
            sizeof(serverAddr)) < 0)
    {
        perror("bind");
        close(listenfd);
        return 1;
    }

    // 5. Start listening
    if (listen(listenfd, 128) < 0)
    {
        perror("listen");
        close(listenfd);
        return 1;
    }

    std::cout << "Server listening on 127.0.0.1:8080"
              << std::endl;

    // 6. Accept clients continuously
    while (true)
    {
        int connfd = accept(
            listenfd, nullptr, nullptr
        );

        if (connfd < 0)
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("accept");
            break;
        }

        std::cout << "Client connected. fd = "
                  << connfd << std::endl;

        char buffer[1024];

        // 7. Receive and echo data
        while (true)
        {
            ssize_t n = recv(
                connfd,
                buffer,
                sizeof(buffer),
                0
            );

            if (n > 0)
            {
                std::cout << "Received: ";
                std::cout.write(buffer, n);
                std::cout << std::endl;

                if (!sendAll(
                        connfd,
                        buffer,
                        static_cast<size_t>(n)))
                {
                    perror("send");
                    break;
                }
            }
            else if (n == 0)
            {
                std::cout << "Client finished sending."
                          << std::endl;
                break;
            }
            else
            {
                if (errno == EINTR)
                {
                    continue;
                }

                perror("recv");
                break;
            }
        }

        // 8. Close only the connected socket
        close(connfd);

        std::cout << "Connection closed."
                  << std::endl;
    }

    // 9. Close the listening socket
    close(listenfd);

    return 0;
}