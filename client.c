#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "begasep.h"
#include <time.h>


int main(int argc, char *argv[])
{
    char serverIp[] = "127.0.0.1";
    if (argc >= 2) {
        strcpy(serverIp, argv[1]);
    }
    unsigned char buffer[BUFFER_SIZE] = {};

    struct sockaddr_in addr_v4;
    struct sockaddr_in6 addr_v6;
    void *addrPtr;
    socklen_t addrLen;
    int family;

    memset(&addr_v4, 0, sizeof(addr_v4));
    memset(&addr_v6, 0, sizeof(addr_v6));

    if (inet_pton(AF_INET, serverIp, &addr_v4.sin_addr) == 1)
    {
        family = AF_INET;
        addr_v4.sin_family = AF_INET;
        addr_v4.sin_port = htons(PORT);
        addrPtr = &addr_v4;
        addrLen = sizeof(addr_v4);
    }
    else if (inet_pton(AF_INET6, serverIp, &addr_v6.sin6_addr) == 1)
    {
        family = AF_INET6;
        addr_v6.sin6_family = AF_INET6;
        addr_v6.sin6_port = htons(PORT);
        addrPtr = &addr_v6;
        addrLen = sizeof(addr_v6);
    }
    else
    {
        perror("Invalid address or address not supported");
        exit(EXIT_FAILURE);
    }

    int client_fd = socket(family, SOCK_STREAM, 0);
    if (client_fd < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    if (connect(client_fd, (struct sockaddr *)addrPtr, addrLen) < 0)
    {
        perror("Connect failed");
        close(client_fd);
        exit(EXIT_FAILURE);
    }
    srand(getpid());
    BEGASEP header;
    header.Client_Id = 0;
    header.Len = 4;
    header.Type = BEGASEP_OPEN;
    header.Ver = 1;
    OPEN_MSG msg = {};
    msg.header = header;
    send(client_fd, &msg, msg.header.Len, 0);
    // printf("msg send\n");
    ssize_t bytes_received = recv(client_fd, buffer, sizeof(ACCEPT_MSG), 0);
    if (bytes_received <= 0)
        return 0;
    const ACCEPT_MSG* accept_msg = (ACCEPT_MSG*)buffer;
    header.Client_Id= accept_msg->header.Client_Id;
    header.Type=BEGASEP_BET;
    header.Len=sizeof(BET_MSG);

    BET_MSG bet_msg = {};
    bet_msg.header = header;
    bet_msg.betNo =  accept_msg->lowerRange + rand() % (accept_msg->upperRange - accept_msg->lowerRange + 1);
    // printf("%u\n", bet_msg.betNo);
    send(client_fd, &bet_msg, bet_msg.header.Len, 0);
    bytes_received = -1;
    while (bytes_received <= 0)
    {
        bytes_received = recv(client_fd, buffer, sizeof(buffer), 0);
        if (bytes_received > 0)
            break;
        if (bytes_received == 0)
        {
            printf("Connection closed by peer\n");
            break;
        }
        if (bytes_received == -1 && errno != EWOULDBLOCK && errno != EAGAIN)
        {
            perror("recv failed");
            break;
        }
    }
    RESULT_MSG *result_msg = (RESULT_MSG*)buffer;
        // printf("result: %u\n", result_msg->result);
    if (result_msg->result == 1)
        printf("%u won with %u!\n", header.Client_Id, result_msg->winningNo);
    close(client_fd);
    return 0;
}
