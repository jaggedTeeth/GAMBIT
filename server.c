#include "begasep.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <sys/types.h>
#include <unistd.h>
#include <inttypes.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <stdbool.h>
#include <netdb.h>
#include <string.h>
#include <sys/ioctl.h>
#include <errno.h>

#define SERVER_PORT 8080
#define BUFFER_LENGTH 250
#define FALSE 0

static int handleOpen(int i, BEGASEP header, size_t size, BEGASEP_TYPE *clientStatus)
{
    int id = i - 1;
    ACCEPT_MSG msg;
    msg.header.Ver = 1;
    msg.header.Client_Id = id;
    msg.header.Type = BEGASEP_ACCEPT;
    msg.header.Len = sizeof(ACCEPT_MSG);
    msg.lowerRange = BEGASEP_NUM_MIN;
    msg.upperRange = BEGASEP_NUM_MAX;
    if (header.Client_Id != 0 || header.Len != size || *clientStatus != header.Type)
        return 0;
    *clientStatus = BEGASEP_ACCEPT;

    send(i, (void *)&msg, msg.header.Len, 0);
    return (msg.header.Len);
}

static void handleResult(uint32_t Winning, BEGASEP_TYPE *clientStatus, uint32_t *clientBet, int *current, fd_set *master_set)
{
    RESULT_MSG msg;
    msg.header.Len = sizeof(RESULT_MSG);
    msg.header.Type = BEGASEP_RESULT;
    msg.header.Ver = 1;
    msg.winningNo = Winning;
    for (int i = 1; i <= BEGASEP_NUM_CLIENTS; i++)
    {
        msg.header.Client_Id = i;

        if (clientStatus[i] == BEGASEP_BET)
        {
            if (clientBet[i] == Winning)
            {
                msg.result = 1;
                printf("client id:%i winned with no: %u\n", i, Winning);
            }
            else
                msg.result = 0;
            send(i, (void *)&msg, msg.header.Len, 0);
            clientStatus[i] = BEGASEP_OPEN;
            close(i);
            FD_CLR(i, master_set);
            (*current)--;
        }
    }
};

static int handleBet(int i, char *buffer, size_t size, BEGASEP_TYPE *clientStatus, uint32_t *clientBet)
{
    BET_MSG msg;
    memcpy((void *)&msg, buffer, sizeof(BET_MSG));
    int id = i - 1;
    if (msg.header.Client_Id != id || msg.header.Len != size || *clientStatus != msg.header.Type || BEGASEP_NUM_MIN < msg.betNo || msg.betNo > BEGASEP_NUM_MAX)
        return 0;
    *clientStatus = BEGASEP_RESULT;
    *clientBet = msg.betNo;
    return 1;
}

static int handleMsg(int i, char *buffer, BEGASEP_TYPE *clientStatus, uint32_t *clientBet)
{
    int id = i - 1;
    int retVal = recv(i, buffer, sizeof(buffer), 0);
    BEGASEP header = {};

    if (retVal < 0)
        if (errno != EWOULDBLOCK)
            perror("  recv() failed");
    if (retVal == 0)
        return 0;
    memcpy((void *)&header, buffer, 4);
    // printf("%i, %i, %li %li", header.Ver, header.Len, header.Type, header.Client_Id);
    switch (header.Type)
    {
    case BEGASEP_OPEN:
        if (!handleOpen(id, header, retVal, clientStatus))
            retVal = 0;
        break;
    case BEGASEP_BET:
        if (!handleBet(i, buffer, retVal, clientStatus, clientBet))
            retVal = 0;
        break;
    default:
        retVal = 0;
        break;
    }

    return retVal;
};

int main(void)
{
    BEGASEP_TYPE clientStatus[BEGASEP_NUM_CLIENTS] = {};
    uint32_t clientBet[BEGASEP_NUM_CLIENTS] = {};
    int rc, on = 1;
    char buffer[BUFFER_LENGTH];
    struct sockaddr_in6 serveraddr;

    uint32_t WinningNumber = 0;
    int i, len, current_connections = 0;
    int listen_sd, max_sd, new_sd;
    int desc_ready;
    struct timeval timeout;
    fd_set master_set, working_set;

    if ((listen_sd = socket(AF_INET6, SOCK_STREAM, 0)) < 0)
    {
        perror("socket() failed");
        exit(-1);
    }

    if (setsockopt(listen_sd, SOL_SOCKET, SO_REUSEADDR,
                   (char *)&on, sizeof(on)) < 0)
    {
        perror("setsockopt(SO_REUSEADDR) failed");
        exit(-1);
    }
    rc = ioctl(listen_sd, FIONBIO, (char *)&on);
    if (rc < 0)
    {
        perror("ioctl() failed");
        close(listen_sd);
        exit(-1);
    }

    memset(&serveraddr, 0, sizeof(serveraddr));
    serveraddr.sin6_family = AF_INET6;
    serveraddr.sin6_port = htons(SERVER_PORT);
    serveraddr.sin6_addr = in6addr_any;

    if (bind(listen_sd,
             (struct sockaddr *)&serveraddr,
             sizeof(serveraddr)) < 0)
    {
        perror("bind() failed");
        exit(-1);
    }

    if (listen(listen_sd, 100) < 0)
    {
        perror("listen() failed");
        exit(-1);
    }
    FD_ZERO(&master_set);
    max_sd = listen_sd;
    FD_SET(listen_sd, &master_set);

    printf("Ready for client connect().\n");
    time_t start_time = time(NULL);
    while (true)
    {
        timeout.tv_sec = 5;
        timeout.tv_usec = 1000;
        memcpy(&working_set, &master_set, sizeof(master_set));
        printf("Waiting on select()...\n");
        rc = select(max_sd + 1, &working_set, NULL, NULL, &timeout);
        if (rc < 0)
        {
            perror("  select() failed");
            break;
        }
        if (rc == 0)
        {
            printf("  select() timed out. \n");
        }
        desc_ready = rc;
        for (i = 0; i <= max_sd && desc_ready > 0; ++i)
        {
            if (FD_ISSET(i, &working_set))
            {
                desc_ready -= 1;
                if (i == listen_sd)
                {
                    printf("  Listening socket is readable\n");
                    do
                    {
                        new_sd = accept(listen_sd, NULL, NULL);
                        if (new_sd < 0)
                        {
                            if (errno != EWOULDBLOCK)
                            {
                                perror("  accept() failed");
                            }
                            break;
                        }
                        if (current_connections > 40)
                        {
                            close(new_sd);
                        }
                        else
                        {
                            printf("  New incoming connection - %d %d\n", new_sd, i);
                            FD_SET(new_sd, &master_set);
                            current_connections++;
                            if (new_sd > max_sd)
                                max_sd = new_sd;
                        }
                    } while (new_sd != -1 || current_connections < 40);
                }
                else
                {
                    printf("  Descriptor %d is readable\n", i);
                    do
                    {
                        rc = handleMsg(i, buffer, &clientStatus[i - 1], &clientBet[i - 1]);
                        if (rc < 0)
                            if (errno != EWOULDBLOCK)
                                perror("  recv() failed");
                        if (rc == 0)
                            printf("  Connection closed\n");
                        len = rc;
                        printf("  %d bytes received\n", len);
                        if (rc < 0)
                        {
                            perror("  send() failed");
                            break;
                        }

                    } while (false);
                    if (false)
                    {
                        if (rc < 0)
                        {
                            close(i);
                            FD_CLR(i, &master_set);
                            current_connections--;
                            clientStatus[i - 1] = BEGASEP_OPEN;
                            clientBet[i - 1] = -1;
                            if (i == max_sd)
                            {
                                while (FD_ISSET(max_sd, &master_set) == false)
                                    max_sd -= 1;
                            }
                        }
                    }
                }
            }
        }
        time_t current_time = time(NULL);
        if ((current_connections > 1) && (current_time - start_time >= 15))
        {

            WinningNumber = BEGASEP_NUM_MIN + rand() % (BEGASEP_NUM_MAX - BEGASEP_NUM_MIN + 1);
            handleResult(WinningNumber, clientStatus, clientBet, &current_connections, &master_set);
            start_time = time(NULL);
        }
    }
}