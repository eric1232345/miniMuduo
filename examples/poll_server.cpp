#include <iostream>
#include <cstdio>
#include <cerrno>
#include <string>
#include <vector>
#include <cstddef>

#include <fcntl.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>
#include <poll.h>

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
        << "Poll server listening on 127.0.0.1:8080"
        << std::endl;

    // 10. Manage multiple clients
std::vector<Client> clients;

while (true)
{
    // 11. Build the pollfd array
    std::vector<pollfd> pollfds;

    // Monitor the listening socket
    pollfds.push_back(
        {listenfd, POLLIN, 0}
    );

    // Monitor all connected sockets
    for (const auto& client : clients)
    {
        short events = client.pending.empty()
                       ? POLLIN
                       : POLLOUT;

        pollfds.push_back(
            {client.fd, events, 0}
        );
    }

    // 12. Wait for ready events
    int ready = poll(
        pollfds.data(),
        pollfds.size(),
        -1
    );

    if (ready < 0)
    {
        if (errno == EINTR)
            continue;

        perror("poll");
        break;
    }

    // Check the listening socket
    if (pollfds[0].revents &
        (POLLERR | POLLHUP | POLLNVAL))
    {
        std::cerr << "Listening socket error."
                  << std::endl;
        break;
    }

    // 13. Process existing clients
    // Traverse backwards to safely erase clients
    for (std::size_t i = clients.size();
         i > 0; --i)
    {
        Client& client = clients[i - 1];

        short events = pollfds[i].revents;

        if (events == 0)
            continue;

        bool keepConnection = true;

        if (events & (POLLERR | POLLNVAL))
        {
            keepConnection = false;
        }
        else if (events &
                 (POLLIN | POLLOUT | POLLHUP))
        {
            keepConnection = handleClient(client);
        }

        if (!keepConnection)
        {
            std::cout << "Connection closed. fd = "
                      << client.fd << std::endl;

            close(client.fd);

            clients.erase(
                clients.begin() + (i - 1)
            );
        }
    }

    // 14. Accept new connections
    if (pollfds[0].revents & POLLIN)
    {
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
    }
}

    // 13. Release resources on loop exit
    for (const auto& client : clients)
        close(client.fd);

    close(listenfd);

    return 1;
}