#include <iostream>
#include <cstdio>
#include <cerrno>
#include <string>
#include <vector>
#include <chrono>
#include <thread>
#include <cstddef>

#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

// 1. Set a socket to non-blocking mode
bool setNonBlocking(int fd)
{
    int flags = fcntl(fd, F_GETFL, 0);

    if (flags == -1)
        return false;

    return fcntl(fd, F_SETFL,
                 flags | O_NONBLOCK) != -1;
}

// 2. Check whether an operation would block
bool wouldBlock()
{
    return errno == EAGAIN ||
           errno == EWOULDBLOCK;
}

// 3. Store the state of each client
struct Client
{
    int fd;
    std::string pending;
    bool idleReported = false;
};

// 4. Handle one client without blocking
bool handleClient(Client& client)
{
    // Read only when previous data has been sent
    if (client.pending.empty())
    {
        char buffer[1024];

        ssize_t n = recv(
            client.fd,
            buffer,
            sizeof(buffer),
            0
        );

        if (n > 0)
        {
            client.pending.assign(
                buffer,
                static_cast<std::size_t>(n)
            );

            std::cout << "Received " << n
                      << " bytes from fd "
                      << client.fd << '\n';
        }
        else if (n == 0)
        {
            return false;
        }
        else
        {
            if (errno == EINTR)
                return true;

            if (wouldBlock())
            {
                // Report only once to avoid repeated logs
                if (!client.idleReported)
                {
                    std::cout << "fd " << client.fd
                              << ": no data, skip (EAGAIN)"
                              << std::endl;

                    client.idleReported = true;
                }

                return true;
            }

            perror("recv");
            return false;
        }
    }

    // Try sending the pending data
    ssize_t n = send(
        client.fd,
        client.pending.data(),
        client.pending.size(),
        MSG_NOSIGNAL
    );

    if (n > 0)
    {
        client.pending.erase(
            0,
            static_cast<std::size_t>(n)
        );

        return true;
    }

    if (n < 0)
    {
        if (errno == EINTR || wouldBlock())
            return true;

        perror("send");
    }

    return false;
}

int main()
{
    // 5. Create the listening socket
    int listenfd = socket(
        AF_INET, SOCK_STREAM, 0
    );

    if (listenfd < 0)
    {
        perror("socket");
        return 1;
    }

    // 6. Allow address reuse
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

    // 7. Set listenfd to non-blocking mode
    if (!setNonBlocking(listenfd))
    {
        perror("fcntl listenfd");
        close(listenfd);
        return 1;
    }

    // 8. Configure the server address
    sockaddr_in addr{};

    addr.sin_family = AF_INET;
    addr.sin_port = htons(8080);
    addr.sin_addr.s_addr =
        htonl(INADDR_LOOPBACK);

    if (bind(
            listenfd,
            reinterpret_cast<sockaddr*>(&addr),
            sizeof(addr)) < 0)
    {
        perror("bind");
        close(listenfd);
        return 1;
    }

    // 9. Start listening
    if (listen(listenfd, 128) < 0)
    {
        perror("listen");
        close(listenfd);
        return 1;
    }

    std::cout
        << "Non-blocking server listening on 127.0.0.1:8080"
        << std::endl;

    // 10. Manage multiple clients
    std::vector<Client> clients;

    while (true)
    {
        // Try accepting a new connection
        int connfd = accept(
            listenfd, nullptr, nullptr
        );

        if (connfd >= 0)
        {
            if (!setNonBlocking(connfd))
            {
                perror("fcntl connfd");
                close(connfd);
            }
            else
            {
                clients.push_back(
                    {connfd, "", false}
                );

                std::cout << "Client connected. fd = "
                          << connfd << std::endl;
            }
        }
        else if (errno != EINTR && !wouldBlock())
        {
            perror("accept");
            break;
        }

        // 11. Check every connected client
        for (auto it = clients.begin();
             it != clients.end(); )
        {
            if (!handleClient(*it))
            {
                std::cout << "Connection closed. fd = "
                          << it->fd << std::endl;

                close(it->fd);

                it = clients.erase(it);
            }
            else
            {
                ++it;
            }
        }

        // 12. Reduce CPU usage during polling
        std::this_thread::sleep_for(
            std::chrono::milliseconds(10)
        );
    }

    // 13. Release resources on loop exit
    for (const auto& client : clients)
        close(client.fd);

    close(listenfd);

    return 1;
}