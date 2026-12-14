#include <iostream>
#include <cstdio>
#include <cerrno>
#include <string>
#include <cstddef>

#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

#include <unordered_map>
#include <cstdint>
#include <sys/epoll.h>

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

        // 10. Create the epoll instance
    int epfd = epoll_create1(EPOLL_CLOEXEC);

    if (epfd < 0)
    {
        perror("epoll_create1");
        close(listenfd);
        return 1;
    }

    // 11. Register the listening socket
    epoll_event listenEvent{};

    listenEvent.events = EPOLLIN;
    listenEvent.data.fd = listenfd;

    if (epoll_ctl(
            epfd,
            EPOLL_CTL_ADD,
            listenfd,
            &listenEvent) < 0)
    {
        perror("epoll_ctl ADD listenfd");
        close(epfd);
        close(listenfd);
        return 1;
    }

    std::cout
        << "Epoll server listening on 127.0.0.1:8080"
        << std::endl;

    // 12. Manage client connections
    std::unordered_map<int, Client> clients;

    constexpr int MAX_EVENTS = 64;

    epoll_event activeEvents[MAX_EVENTS]{};

    // 13. Main event loop
    while (true)
    {
        int ready = epoll_wait(
            epfd,
            activeEvents,
            MAX_EVENTS,
            -1
        );

        if (ready < 0)
        {
            if (errno == EINTR)
                continue;

            perror("epoll_wait");
            break;
        }

        bool acceptReady = false;
        bool listenerFailed = false;

        // 14. Process returned events
        for (int i = 0; i < ready; ++i)
        {
            int fd = activeEvents[i].data.fd;

            std::uint32_t events =
                activeEvents[i].events;

            // Check the listening socket
            if (fd == listenfd)
            {
                if (events & (EPOLLERR | EPOLLHUP))
                {
                    listenerFailed = true;
                }
                else if (events & EPOLLIN)
                {
                    acceptReady = true;
                }

                continue;
            }

            // Find the corresponding client
            auto it = clients.find(fd);

            if (it == clients.end())
                continue;

            Client& client = it->second;

            bool wasPending =
                !client.pending.empty();

            bool keepConnection = true;

            // 15. Handle client events
            if (events & (EPOLLERR | EPOLLHUP))
            {
                keepConnection = false;
            }
            else if (events & (EPOLLIN | EPOLLOUT))
            {
                keepConnection =
                    handleClient(client);
            }

            // 16. Update the registered events
            if (keepConnection)
            {
                bool hasPending =
                    !client.pending.empty();

                if (wasPending != hasPending)
                {
                    epoll_event event{};

                    event.events = hasPending
                                   ? EPOLLOUT
                                   : EPOLLIN;

                    event.data.fd = fd;

                    if (epoll_ctl(
                            epfd,
                            EPOLL_CTL_MOD,
                            fd,
                            &event) < 0)
                    {
                        perror("epoll_ctl MOD");
                        keepConnection = false;
                    }
                }
            }

            // 17. Remove disconnected clients
            if (!keepConnection)
            {
                if (epoll_ctl(
                        epfd,
                        EPOLL_CTL_DEL,
                        fd,
                        nullptr) < 0)
                {
                    perror("epoll_ctl DEL");
                }

                close(fd);
                clients.erase(it);

                std::cout
                    << "Connection closed. fd = "
                    << fd << std::endl;
            }
        }

        if (listenerFailed)
        {
            std::cerr << "Listening socket error."
                      << std::endl;
            break;
        }

        // 18. Accept a new connection
        if (acceptReady)
        {
            int connfd = accept(
                listenfd,
                nullptr,
                nullptr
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
                    epoll_event clientEvent{};

                    clientEvent.events = EPOLLIN;
                    clientEvent.data.fd = connfd;

                    if (epoll_ctl(
                            epfd,
                            EPOLL_CTL_ADD,
                            connfd,
                            &clientEvent) < 0)
                    {
                        perror("epoll_ctl ADD client");
                        close(connfd);
                    }
                    else
                    {
                        clients.emplace(
                            connfd,
                            Client{connfd, "", false}
                        );

                        std::cout
                            << "Client connected. fd = "
                            << connfd << std::endl;
                    }
                }
            }
            else if (errno != EINTR && !wouldBlock())
            {
                perror("accept");
                break;
            }
        }
    }

    // 19. Release resources
    for (const auto& entry : clients)
    {
        close(entry.first);
    }

    close(listenfd);
    close(epfd);

    return 1;
}