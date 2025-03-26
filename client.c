#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "begasep.h"
#include <time.h>

#define BUFFER_SIZE 20

int main(int argc, char *argv[])
{
    char serverIp[] = "127.0.0.1";
    if (argc >= 2) {
        strcpy(serverIp, argv[1]);
    }
    unsigned char buffer[BUFFER_SIZE] = {};

    // Detect if the server address is IPv4 or IPv6
    struct sockaddr_in server_addr_v4;
    struct sockaddr_in6 server_addr_v6;
    void *addr_ptr;
    socklen_t addr_len;
    int family;

    memset(&server_addr_v4, 0, sizeof(server_addr_v4));
    memset(&server_addr_v6, 0, sizeof(server_addr_v6));

    if (inet_pton(AF_INET, serverIp, &server_addr_v4.sin_addr) == 1)
    {
        // It's an IPv4 address
        family = AF_INET;
        server_addr_v4.sin_family = AF_INET;
        server_addr_v4.sin_port = htons(PORT);
        addr_ptr = &server_addr_v4;
        addr_len = sizeof(server_addr_v4);
    }
    else if (inet_pton(AF_INET6, serverIp, &server_addr_v6.sin6_addr) == 1)
    {
        // It's an IPv6 address
        family = AF_INET6;
        server_addr_v6.sin6_family = AF_INET6;
        server_addr_v6.sin6_port = htons(PORT);
        addr_ptr = &server_addr_v6;
        addr_len = sizeof(server_addr_v6);
    }
    else
    {
        perror("Invalid address or address not supported");
        exit(EXIT_FAILURE);
    }

    // Create the appropriate socket
    int client_fd = socket(family, SOCK_STREAM, 0);
    if (client_fd < 0)
    {
        perror("Socket creation failed");
        exit(EXIT_FAILURE);
    }

    // Connect to server
    if (connect(client_fd, (struct sockaddr *)addr_ptr, addr_len) < 0)
    {
        perror("Connect failed");
        close(client_fd);
        exit(EXIT_FAILURE);
    }

    // printf("Connected to server\n");

    // Send and receive data
    while (1) {
        srand(getpid());
        BEGASEP header;
        header.Client_Id = 0;
        header.Len = 4;
        header.Type = BEGASEP_OPEN;
        header.Ver = 1;
        OPEN_MSG msg = {};
        msg.header = header;
        send(client_fd, &msg, msg.header.Len, 0);
        printf("msg send\n");
        ssize_t bytes_received = recv(client_fd, buffer, sizeof(ACCEPT_MSG), 0);
        if (bytes_received <= 0)
            break;
        ACCEPT_MSG* accept_msg = (ACCEPT_MSG*)buffer;
        header.Client_Id= accept_msg->header.Client_Id;
        header.Type=BEGASEP_BET;
        header.Len=sizeof(BET_MSG);

        BET_MSG bet_msg = {};
        bet_msg.header = header;
        bet_msg.betNo =  accept_msg->lowerRange + rand() % (accept_msg->upperRange - accept_msg->lowerRange + 1);
        printf("%u\n", bet_msg.betNo);
        send(client_fd, &bet_msg, bet_msg.header.Len, 0);
        bytes_received = -1;
        // while (bytes_received <= 0)
        // {
            bytes_received = recv(client_fd, buffer, sizeof(RESULT_MSG), 0);
        //         if (errno != EWOULDBLOCK)
        //             break;
        // }
        RESULT_MSG *result_msg = (RESULT_MSG*)buffer;
        printf("result: %u\n", result_msg->result);
        if (result_msg->result == 1)
            printf("%u won with %u!\n", header.Client_Id, result_msg->winningNo);
    }
    printf("end\n");
    close(client_fd);
    return 0;
}
