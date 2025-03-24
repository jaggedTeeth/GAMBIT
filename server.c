#include "begasep.h"

#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <sys/types.h>
#include <unistd.h>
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

static int handleOpen(BEGASEP header, size_t size)
{
    if (header.Client_Id != 0 && header.Len != size)
        return 0;
}

static int handleMsg(int i, char *buffer)
{
    int retVal = recv(i, buffer, sizeof(buffer), 0);
    BEGASEP header = {};

    if (retVal < 0)
        if (errno != EWOULDBLOCK)
            perror("  recv() failed");
    if (retVal == 0)
        return 0;
    memcpy((void *)&header, buffer, 4);
    printf("%i, %i, %li %li", header.Ver, header.Len, header.Type, header.Client_Id);
    switch (header.Type)
    {
    case BEGASEP_OPEN:
        handleOpen(header, retVal);
        break;
    case BEGASEP_BET:
        // handleBet();
        break;
    default:
        // retVal = 0;
        break;
    }

    return retVal;
};

int main(void)
{
    BEGASEP_TYPE clientStatus[BEGASEP_NUM_CLIENTS];
    uint64_t clientBet[BEGASEP_NUM_CLIENTS];
    uint64_t WinningNumber = 0;
    int sd = -1, sdconn = -1;
    int rc, on = 1, rcdsize = BUFFER_LENGTH;
    char buffer[BUFFER_LENGTH];
    struct sockaddr_in6 serveraddr, clientaddr;
    int addrlen = sizeof(clientaddr);
    char str[INET6_ADDRSTRLEN];

    int i, len;
    int listen_sd, max_sd, new_sd;
    int desc_ready, end_server = FALSE;
    int close_conn;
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
                                end_server = true;
                            }
                            break;
                        }
                        printf("  New incoming connection - %d %d\n", new_sd, i);
                        FD_SET(new_sd, &master_set);
                        if (new_sd > max_sd)
                            max_sd = new_sd;
                    } while (new_sd != -1);
                }
                else
                {
                    printf("  Descriptor %d is readable\n", i);
                    do
                    {
                        rc = handleMsg(i, buffer);
                        if (rc < 0)
                            if (errno != EWOULDBLOCK)
                                perror("  recv() failed");
                        if (rc == 0)
                            printf("  Connection closed\n");
                        len = rc;
                        printf("  %d bytes received\n", len);
                        BEGASEP header = {};
                        rc = send(i, (void *)&header, 4, 0);
                        if (rc < 0)
                        {
                            perror("  send() failed");
                            close_conn = true;
                            break;
                        }

                    } while (false);
                    if (false)
                    {
                        close(i);
                        FD_CLR(i, &master_set);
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
}