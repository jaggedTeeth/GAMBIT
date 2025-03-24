#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include "begasep.h"

#define BUFFER_SIZE 1024

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        fprintf(stderr, "Usage: %s <server_address>\n", argv[0]);
        exit(EXIT_FAILURE);
    }

    int client_fd;
    char buffer[BUFFER_SIZE];

    // Detect if the server address is IPv4 or IPv6
    struct sockaddr_in server_addr_v4;
    struct sockaddr_in6 server_addr_v6;
    void *addr_ptr;
    socklen_t addr_len;
    int family;

    memset(&server_addr_v4, 0, sizeof(server_addr_v4));
    memset(&server_addr_v6, 0, sizeof(server_addr_v6));

    if (inet_pton(AF_INET, argv[1], &server_addr_v4.sin_addr) == 1)
    {
        // It's an IPv4 address
        family = AF_INET;
        server_addr_v4.sin_family = AF_INET;
        server_addr_v4.sin_port = htons(PORT);
        addr_ptr = &server_addr_v4;
        addr_len = sizeof(server_addr_v4);
    }
    else if (inet_pton(AF_INET6, argv[1], &server_addr_v6.sin6_addr) == 1)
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
    client_fd = socket(family, SOCK_STREAM, 0);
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

    printf("Connected to server\n");

    // Send and receive data
    while (1)
    {
        printf("Enter message: ");
        if (fgets(buffer, BUFFER_SIZE, stdin) == NULL)
        {
            break;
        }

        send(client_fd, buffer, strlen(buffer), 0);

        ssize_t bytes_received = recv(client_fd, buffer, BUFFER_SIZE, 0);
        if (bytes_received <= 0)
        {
            break;
        }

        buffer[bytes_received] = '\0'; // Null-terminate the received string
        printf("Server replied: %s, %i\n", buffer, bytes_received);
    }

    close(client_fd);
    return 0;
}