#include <errno.h>
#include <stdio.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>
#include <arpa/inet.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <time.h>
#include "begasep.h"

/**
 * Setup socket address structure based on IP address type
 * Returns socket file descriptor on success, -1 on failure
 */
static int setup_connection(const char *server_ip, void **addr_ptr, socklen_t *addr_len)
{
    static struct sockaddr_in addr_v4;
    static struct sockaddr_in6 addr_v6;
    int family;

    memset(&addr_v4, 0, sizeof(addr_v4));
    memset(&addr_v6, 0, sizeof(addr_v6));

    // Try IPv4 first
    if (inet_pton(AF_INET, server_ip, &addr_v4.sin_addr) == 1)
    {
        family = AF_INET;
        addr_v4.sin_family = AF_INET;
        addr_v4.sin_port = htons(PORT);
        *addr_ptr = &addr_v4;
        *addr_len = sizeof(addr_v4);
    }
    // Try IPv6
    else if (inet_pton(AF_INET6, server_ip, &addr_v6.sin6_addr) == 1)
    {
        family = AF_INET6;
        addr_v6.sin6_family = AF_INET6;
        addr_v6.sin6_port = htons(PORT);
        *addr_ptr = &addr_v6;
        *addr_len = sizeof(addr_v6);
    }
    else
    {
        perror("Invalid address or address not supported");
        return -1;
    }

    int client_fd = socket(family, SOCK_STREAM, 0);
    if (client_fd < 0)
    {
        perror("Socket creation failed");
        return -1;
    }

    if (connect(client_fd, (struct sockaddr *)*addr_ptr, *addr_len) < 0)
    {
        perror("Connect failed");
        close(client_fd);
        return -1;
    }

    return client_fd;
}

/**
 * Send OPEN message to server and receive ACCEPT response
 * Returns client_id on success, 0 on failure
 */
static uint16_t send_open_message(int client_fd, uint32_t *lower_range, uint32_t *upper_range)
{
    unsigned char buffer[BUFFER_SIZE] = {};

    // Send BEGASEP_OPEN message
    OPEN_MSG open_msg = {};
    open_msg.header.Ver_Len = (1 << 4) | (sizeof(OPEN_MSG) & 0x0F); // Ver=1, Len=size
    open_msg.header.Type = BEGASEP_OPEN;
    open_msg.header.Client_Id = 0; // Must be 0 for OPEN message

    if (send(client_fd, &open_msg, sizeof(OPEN_MSG), 0) < 0)
    {
        perror("Failed to send OPEN message");
        return 0;
    }

    // Receive BEGASEP_ACCEPT message
    ssize_t bytes_received = recv(client_fd, buffer, sizeof(ACCEPT_MSG), 0);
    if (bytes_received != sizeof(ACCEPT_MSG))
    {
        printf("Failed to receive ACCEPT message or connection rejected\n");
        return 0;
    }

    const ACCEPT_MSG *accept_msg = (ACCEPT_MSG *)buffer;
    uint16_t client_id = ntohs(accept_msg->header.Client_Id);
    *lower_range = ntohl(accept_msg->lowerRange);
    *upper_range = ntohl(accept_msg->upperRange);

    return client_id;
}

/**
 * Send BET message with a random number in the given range
 * Returns the bet number on success, 0 on failure
 */
static uint32_t send_bet_message(int client_fd, uint16_t client_id, uint32_t lower_range, uint32_t upper_range)
{
    // Send BEGASEP_BET message
    BET_MSG bet_msg = {};
    bet_msg.header.Ver_Len = (1 << 4) | (sizeof(BET_MSG) & 0x0F); // Ver=1, Len=size
    bet_msg.header.Type = BEGASEP_BET;
    bet_msg.header.Client_Id = htons(client_id);

    // Choose random number in range
    uint32_t bet_number = lower_range + (rand() % (upper_range - lower_range + 1));
    bet_msg.betNo = htonl(bet_number);

    if (send(client_fd, &bet_msg, sizeof(BET_MSG), 0) < 0)
    {
        perror("Failed to send BET message");
        return 0;
    }

    return bet_number;
}

/**
 * Wait for and process RESULT message from server
 */
static void receive_result_message(int client_fd, uint16_t client_id, uint32_t bet_number)
{
    unsigned char buffer[BUFFER_SIZE] = {};

    // Wait for BEGASEP_RESULT message
    ssize_t bytes_received = recv(client_fd, buffer, sizeof(RESULT_MSG), 0);
    if (bytes_received == sizeof(RESULT_MSG))
    {
        RESULT_MSG *result_msg = (RESULT_MSG *)buffer;
        uint32_t winning_number = ntohl(result_msg->winningNo);

        if (result_msg->result == 1)
        {
            printf("Client %u WON with bet %u! Winning number: %u\n",
                   client_id, bet_number, winning_number);
        }
        else
        {
            printf("Client %u lost. Bet: %u, Winning number: %u\n",
                   client_id, bet_number, winning_number);
        }
    }
    else
    {
        printf("Failed to receive RESULT message\n");
    }
}

int main(int argc, char *argv[])
{
    char serverIp[] = "127.0.0.1";
    if (argc >= 2)
    {
        strcpy(serverIp, argv[1]);
    }

    srand(time(NULL) + getpid());

    void *addrPtr;
    socklen_t addrLen;
    uint32_t lower_range, upper_range;
    uint16_t client_id;
    uint32_t bet_number;

    // Setup connection to server
    int client_fd = setup_connection(serverIp, &addrPtr, &addrLen);
    if (client_fd < 0)
    {
        exit(EXIT_FAILURE);
    }

    // Send OPEN message and receive ACCEPT response
    client_id = send_open_message(client_fd, &lower_range, &upper_range);
    if (client_id == 0)
    {
        close(client_fd);
        exit(EXIT_FAILURE);
    }

    printf("Connected as client %u. Betting range: %u - %u\n",
           client_id, lower_range, upper_range);

    // Send BET message
    bet_number = send_bet_message(client_fd, client_id, lower_range, upper_range);
    if (bet_number == 0)
    {
        close(client_fd);
        exit(EXIT_FAILURE);
    }

    printf("Client %u placed bet on number: %u\n", client_id, bet_number);

    // Receive and process RESULT message
    receive_result_message(client_fd, client_id, bet_number);

    close(client_fd);
    return 0;
}
