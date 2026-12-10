#include <iostream>
#include <cstdio>
#include <string>
#include <cerrno>
#include <cstddef>

#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <unistd.h>

int main()
{
    // 1. Create a TCP socket
    int sockfd = socket(AF_INET, SOCK_STREAM, 0);

    if (sockfd < 0)
    {
        perror("socket");
        return 1;
    }

    // 2. Configure the server address
    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);

    if (inet_pton(
            AF_INET,
            "127.0.0.1",
            &serverAddr.sin_addr) != 1)
    {
        std::cerr << "Invalid server address."
                  << std::endl;
        close(sockfd);
        return 1;
    }

    // 3. Connect to the server
    if (connect(
            sockfd,
            reinterpret_cast<sockaddr*>(&serverAddr),
            sizeof(serverAddr)) < 0)
    {
        perror("connect");
        close(sockfd);
        return 1;
    }

    std::cout << "Connected to server!"
              << std::endl;

    // 4. Read a message from the user
    std::string message;

    std::cout << "Enter message: ";
    std::getline(std::cin, message);

    // Limit message size for this blocking example
    if (message.size() > 4096)
    {
        std::cerr << "Message too long."
                  << std::endl;
        close(sockfd);
        return 1;
    }

    // 5. Send all bytes
    size_t total = 0;

    while (total < message.size())
    {
        ssize_t n = send(
            sockfd,
            message.data() + total,
            message.size() - total,
            MSG_NOSIGNAL
        );

        if (n < 0 && errno == EINTR)
        {
            continue;
        }

        if (n <= 0)
        {
            perror("send");
            close(sockfd);
            return 1;
        }

        total += static_cast<size_t>(n);
    }

    // 6. Close the sending direction
    if (shutdown(sockfd, SHUT_WR) < 0)
    {
        perror("shutdown");
        close(sockfd);
        return 1;
    }

    // 7. Receive the echoed data
    char buffer[1024];

    std::cout << "Echo from server: ";

    while (true)
    {
        ssize_t n = recv(
            sockfd,
            buffer,
            sizeof(buffer),
            0
        );

        if (n > 0)
        {
            std::cout.write(buffer, n);
        }
        else if (n == 0)
        {
            break;
        }
        else
        {
            if (errno == EINTR)
            {
                continue;
            }

            perror("recv");
            close(sockfd);
            return 1;
        }
    }

    std::cout << std::endl;

    // 8. Close the socket
    close(sockfd);

    return 0;
}