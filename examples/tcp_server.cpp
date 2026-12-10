#include <iostream>
#include <cstdio>

#include <sys/socket.h>
#include <netinet/in.h>
#include <unistd.h>

int main()
{
    // 1. Create a TCP socket
    int listenfd = socket(AF_INET, SOCK_STREAM, 0);

    if (listenfd < 0)
    {
        perror("socket");
        return 1;
    }

    // 2. Configure the server address
    sockaddr_in serverAddr{};

    serverAddr.sin_family = AF_INET;
    serverAddr.sin_port = htons(8080);
    serverAddr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);

    // 3. Bind the socket
    if (bind(listenfd,
             reinterpret_cast<sockaddr*>(&serverAddr),
             sizeof(serverAddr)) < 0)
    {
        perror("bind");
        close(listenfd);
        return 1;
    }

    // 4. Start listening
    if (listen(listenfd, 128) < 0)
    {
        perror("listen");
        close(listenfd);
        return 1;
    }

    std::cout << "Server listening on port 8080"
              << std::endl;

    // 5. Accept a client connection
    int connfd = accept(listenfd, nullptr, nullptr);

    if (connfd < 0)
    {
        perror("accept");
        close(listenfd);
        return 1;
    }

    std::cout << "Client connected. fd = "
              << connfd << std::endl;

    // 6. Close the sockets
    close(connfd);
    close(listenfd);

    return 0;
}