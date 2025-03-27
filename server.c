
#include "server.h"

static ssize_t handleMsg(const int listen, const int i, char *buffer, BEGASEP_TYPE *clientStatus, uint32_t *clientBet)
{
    int id = i - listen - 1;
    ssize_t retVal = recv(i, buffer, sizeof(buffer), 0);
    BEGASEP header = {};
    memcpy(&header, buffer, 4);
    if (retVal < 0)
        if (errno != EWOULDBLOCK)
            perror("  recv() failed");
    if (retVal == 0)
        return 0;
    switch (header.Type)
    {
        case BEGASEP_OPEN:
            if (!handleOpen(id, i, header, retVal, clientStatus))
                retVal = 0;
        break;
        case BEGASEP_BET:
            if (!handleBet(id, i, buffer, retVal, clientStatus, clientBet))
                retVal = 0;
        break;
        default:
            retVal = 0;
        break;
    }
    return retVal;
};

static int handleOpen(const int id, const int i, const BEGASEP header, const size_t size, BEGASEP_TYPE *clientStatus)
{
    ACCEPT_MSG msg;
    msg.header.Ver = 1;
    msg.header.Client_Id = id;
    msg.header.Type = BEGASEP_ACCEPT;
    msg.header.Len = sizeof(ACCEPT_MSG);
    msg.lowerRange = BEGASEP_NUM_MIN;
    msg.upperRange = BEGASEP_NUM_MAX;
    if (header.Client_Id != 0 || header.Len != size || *clientStatus != header.Type) {
        *clientStatus = BEGASEP_OPEN;
        return 0;
    }
    *clientStatus = BEGASEP_BET;
    send(i, (void *)&msg, msg.header.Len, 0);
    return (msg.header.Len);
}

static int handleBet(const int id, const int i, const char *buffer, const size_t size, BEGASEP_TYPE *clientStatus, uint32_t *clientBet)
{
    BET_MSG msg;
    memcpy((void *)&msg, buffer, sizeof(BET_MSG));
    if (msg.header.Client_Id != id || msg.header.Len != size || *clientStatus != msg.header.Type || BEGASEP_NUM_MIN > msg.betNo || msg.betNo > BEGASEP_NUM_MAX)
        return 0;
    *clientStatus = BEGASEP_RESULT;
    *clientBet = msg.betNo;
    return 1;
}

static void handleResult(const int id, const int i, const uint32_t Winning, BEGASEP_TYPE *clientStatus, const uint32_t *clientBet)
{
    RESULT_MSG msg;
    msg.header.Len = sizeof(RESULT_MSG);
    msg.header.Type = BEGASEP_RESULT;
    msg.header.Ver = 1;
    msg.winningNo = Winning;

        msg.header.Client_Id = id;

        if (*clientStatus == BEGASEP_RESULT)
        {
            if (*clientBet == Winning)
            {
                msg.result = 1;
                printf("client id:%i won with no: %u\n", id, Winning);
            }
            else {
                msg.result = 0;
            }
            send(i, (void *)&msg, msg.header.Len, 0);
            *clientStatus = BEGASEP_OPEN;
        }
};

int main(int argc, char *argv[])
{
    signal(SIGPIPE, SIG_IGN);
    srand ( time(NULL) );
    BEGASEP_TYPE clientStatus[BEGASEP_NUM_CLIENTS] = {};
    uint32_t clientBet[BEGASEP_NUM_CLIENTS] = {};
    int on = 1;
    struct sockaddr_in6 serverAddr;

    uint32_t WinningNumber = 0;
    int connections = 0;
    int listenFd, newFd;
    struct timeval timeout;
    fd_set masterSet, workingSet;

    if ((listenFd = socket(AF_INET6, SOCK_STREAM, 0)) < 0)
    {
        perror("socket() failed");
        exit(-1);
    }

    if (setsockopt(listenFd, SOL_SOCKET, SO_REUSEADDR,
                   (char *)&on, sizeof(on)) < 0)
    {
        perror("setsockopt(SO_REUSEADDR) failed");
        exit(-1);
    }

    int rc = ioctl(listenFd, FIONBIO, (char *) &on);
    if (rc < 0)
    {
        perror("ioctl() failed");
        close(listenFd);
        exit(-1);
    }

    memset(&serverAddr, 0, sizeof(serverAddr));
    serverAddr.sin6_family = AF_INET6;
    serverAddr.sin6_port = htons(PORT);
    serverAddr.sin6_addr = in6addr_any;

    if (bind(listenFd,
             (struct sockaddr *)&serverAddr,
             sizeof(serverAddr)) < 0)
    {
        perror("bind() failed");
        exit(-1);
    }

    if (listen(listenFd, 100) < 0)
    {
        perror("listen() failed");
        exit(-1);
    }
    FD_ZERO(&masterSet);
    int max = listenFd;
    FD_SET(listenFd, &masterSet);

    time_t startTime = time(nullptr);
    while (true)
    {
        timeout.tv_sec = 0;
        timeout.tv_usec = 1;
        memcpy(&workingSet, &masterSet, sizeof(masterSet));
        rc = select(max + 1, &workingSet, nullptr, nullptr, &timeout);
        if (rc < 0)
        {
            break;
        }
        int desc_ready = rc;
        for (int i = listenFd; i <= max && desc_ready > 0; ++i)
        {
            if (FD_ISSET(i, &workingSet))
            {
                desc_ready -= 1;
                if (i == listenFd)
                {
                    do
                    {
                        newFd = accept(listenFd, nullptr, nullptr);
                        if (newFd < 0)
                        {
                            if (errno != EWOULDBLOCK)
                            {
                                perror("  accept() failed");
                            }
                            break;
                        }
                        if (connections > 40)
                        {
                            shutdown(newFd, SHUT_RDWR);
                            close(newFd);
                        }
                        else
                        {
                            // printf("  New incoming connection - %d \n", newFd);
                            FD_SET(newFd, &masterSet);
                            connections++;
                            if (newFd > max)
                                max = newFd;
                        }
                    } while (newFd != -1 && connections < 40);
                }
                else
                {
                    char buffer[BUFFER_SIZE];
                    // printf("  Descriptor %d is readable\n", i);
                    rc = handleMsg(listenFd, i, buffer, &clientStatus[i - listenFd - 1], &clientBet[i - listenFd - 1]);
                    if (rc <= 0)
                    {
                        shutdown(i, SHUT_RDWR);
                        close(i);
                        FD_CLR(i, &masterSet);
                        connections--;
                        clientStatus[i - 1] = BEGASEP_OPEN;
                        if (i == max)
                        {
                            while (FD_ISSET(max, &masterSet) == false)
                                max -= 1;
                        }
                    }
                }
            }
        }
        const time_t currentTime = time(nullptr);
        if ((connections > 1) && (currentTime - startTime  >= 15))
        {
            WinningNumber = BEGASEP_NUM_MIN + rand() % (BEGASEP_NUM_MAX - BEGASEP_NUM_MIN + 1);
            for (int i = listenFd + 1; i < max; ++i) {
                handleResult(i - listenFd - 1, i, WinningNumber, &clientStatus[i - listenFd - 1], &clientBet[i - listenFd - 1]);
                shutdown(i, SHUT_RDWR);
                close(i);
                FD_CLR(i, &masterSet);
                connections--;
            }
            max = listenFd;
            startTime = time(nullptr);
        }
    }
}