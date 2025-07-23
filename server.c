
#include "server.h"

typedef struct
{
    int fd;
    uint16_t client_id;
    BEGASEP_TYPE status;
    uint32_t bet_number;
    time_t connect_time;
} client_t;

static client_t clients[BEGASEP_NUM_CLIENTS];
static int client_count = 0;
static time_t last_betting_run = 0;

static uint16_t get_next_client_id()
{
    for (uint16_t i = 1; i <= BEGASEP_NUM_CLIENTS; i++)
    {
        int found = 0;
        for (int j = 0; j < BEGASEP_NUM_CLIENTS; j++)
        {
            if (clients[j].fd > 0 && clients[j].client_id == i)
            {
                found = 1;
                break;
            }
        }
        if (!found)
            return i;
    }
    return UINT16_MAX; // No available ID
}

static int find_client_by_fd(int fd)
{
    for (int i = 0; i < BEGASEP_NUM_CLIENTS; i++)
    {
        if (clients[i].fd == fd)
            return i;
    }
    return -1;
}

static void remove_client(int index)
{
    if (index >= 0 && index < BEGASEP_NUM_CLIENTS)
    {
        close(clients[index].fd);
        memset(&clients[index], 0, sizeof(client_t));
        client_count--;
    }
}

static ssize_t handleMsg(int client_fd, char *buffer, ssize_t bytes_received)
{
    if (bytes_received < 4)
        return -1; // Invalid message

    int client_index = find_client_by_fd(client_fd);
    if (client_index < 0)
        return -1;

    BEGASEP header;
    memcpy(&header, buffer, sizeof(BEGASEP));

    // Convert from network byte order
    header.Client_Id = ntohs(header.Client_Id);

    switch (header.Type)
    {
    case BEGASEP_OPEN:
        return handleOpen(client_index, header, bytes_received);
    case BEGASEP_BET:
        return handleBet(client_index, buffer, bytes_received);
    default:
        return -1; // Invalid message type
    }
}

static int handleOpen(int client_index, BEGASEP header, size_t size)
{
    uint8_t ver = (header.Ver_Len >> 4) & 0x0F;
    uint8_t len = header.Ver_Len & 0x0F;
    uint16_t client_id = ntohs(header.Client_Id);

    if (client_id != 0 || len != 4 || ver != 1 || size != 4 ||
        clients[client_index].status != BEGASEP_OPEN)
    {
        return -1;
    }

    uint16_t new_client_id = get_next_client_id();
    if (new_client_id == UINT16_MAX)
    {
        return -1; // No available client ID
    }

    clients[client_index].client_id = new_client_id;
    clients[client_index].status = BEGASEP_ACCEPT;

    ACCEPT_MSG msg;
    msg.header.Ver_Len = (1 << 4) | 12; // Ver=1, Len=12 bytes
    msg.header.Type = BEGASEP_ACCEPT;
    msg.header.Client_Id = htons(new_client_id);
    msg.lowerRange = htonl(BEGASEP_NUM_MIN);
    msg.upperRange = htonl(BEGASEP_NUM_MAX);

    return send(clients[client_index].fd, &msg, sizeof(ACCEPT_MSG), 0);
}

static int handleBet(int client_index, const char *buffer, size_t size)
{
    if (size != sizeof(BET_MSG))
        return -1;

    BET_MSG msg;
    memcpy(&msg, buffer, sizeof(BET_MSG));

    // Convert from network byte order
    msg.header.Client_Id = ntohs(msg.header.Client_Id);
    msg.betNo = ntohl(msg.betNo);

    if (msg.header.Client_Id != clients[client_index].client_id ||
        clients[client_index].status != BEGASEP_ACCEPT ||
        msg.betNo < BEGASEP_NUM_MIN || msg.betNo > BEGASEP_NUM_MAX)
    {
        return -1;
    }

    clients[client_index].status = BEGASEP_BET;
    clients[client_index].bet_number = msg.betNo;

    return 1;
}

static void perform_betting_run()
{
    uint32_t winning_number = BEGASEP_NUM_MIN +
                              (rand() % (BEGASEP_NUM_MAX - BEGASEP_NUM_MIN + 1));

    // Send results to all clients who have bet
    for (int i = 0; i < BEGASEP_NUM_CLIENTS; i++)
    {
        if (clients[i].fd > 0 && clients[i].status == BEGASEP_BET)
        {
            RESULT_MSG msg;
            msg.header.Ver_Len = (1 << 4) | (sizeof(RESULT_MSG) & 0x0F);
            msg.header.Type = BEGASEP_RESULT;
            msg.header.Client_Id = htons(clients[i].client_id);
            msg.result = (clients[i].bet_number == winning_number) ? 1 : 0;
            msg.winningNo = htonl(winning_number);

            if (msg.result == 1)
            {
                printf("Client %d won with number: %u\n",
                       clients[i].client_id, winning_number);
            }

            send(clients[i].fd, &msg, sizeof(RESULT_MSG), 0);
            remove_client(i);
        }
    }

    last_betting_run = time(NULL);
}

int main(void)
{
    signal(SIGPIPE, SIG_IGN);
    srand(time(NULL));

    // Initialize clients array
    memset(clients, 0, sizeof(clients));
    last_betting_run = time(NULL);

    int listen_fd;
    int on = 1;
    struct sockaddr_in6 server_addr;
    fd_set master_set, working_set;
    struct timeval timeout;

    // Create IPv6 socket that also accepts IPv4 connections
    if ((listen_fd = socket(AF_INET6, SOCK_STREAM, 0)) < 0)
    {
        perror("socket() failed");
        exit(EXIT_FAILURE);
    }

    // Allow socket reuse
    if (setsockopt(listen_fd, SOL_SOCKET, SO_REUSEADDR, &on, sizeof(on)) < 0)
    {
        perror("setsockopt(SO_REUSEADDR) failed");
        exit(EXIT_FAILURE);
    }

    // Disable IPv6-only mode to allow IPv4 connections
    int off = 0;
    if (setsockopt(listen_fd, IPPROTO_IPV6, IPV6_V6ONLY, &off, sizeof(off)) < 0)
    {
        perror("setsockopt(IPV6_V6ONLY) failed");
        exit(EXIT_FAILURE);
    }

    // Set non-blocking mode
    if (ioctl(listen_fd, FIONBIO, &on) < 0)
    {
        perror("ioctl() failed");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    // Bind to port 2222
    memset(&server_addr, 0, sizeof(server_addr));
    server_addr.sin6_family = AF_INET6;
    server_addr.sin6_port = htons(PORT);
    server_addr.sin6_addr = in6addr_any;

    if (bind(listen_fd, (struct sockaddr *)&server_addr, sizeof(server_addr)) < 0)
    {
        perror("bind() failed");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    if (listen(listen_fd, 32) < 0)
    {
        perror("listen() failed");
        close(listen_fd);
        exit(EXIT_FAILURE);
    }

    printf("Betting server started on port %d\n", PORT);

    FD_ZERO(&master_set);
    FD_SET(listen_fd, &master_set);
    int max_fd = listen_fd;

    while (1)
    {
        memcpy(&working_set, &master_set, sizeof(master_set));
        timeout.tv_sec = 1;
        timeout.tv_usec = 0;

        int activity = select(max_fd + 1, &working_set, NULL, NULL, &timeout);

        if (activity < 0)
        {
            perror("select() failed");
            break;
        }

        // Handle new connections
        if (FD_ISSET(listen_fd, &working_set))
        {
            int new_fd;
            while ((new_fd = accept(listen_fd, NULL, NULL)) > 0)
            {
                if (client_count >= BEGASEP_NUM_CLIENTS)
                {
                    // Server full, close connection
                    close(new_fd);
                }
                else
                {
                    // Find empty slot and add client
                    for (int i = 0; i < BEGASEP_NUM_CLIENTS; i++)
                    {
                        if (clients[i].fd == 0)
                        {
                            clients[i].fd = new_fd;
                            clients[i].status = BEGASEP_OPEN;
                            clients[i].connect_time = time(NULL);
                            client_count++;

                            FD_SET(new_fd, &master_set);
                            if (new_fd > max_fd)
                                max_fd = new_fd;
                            break;
                        }
                    }
                }
            }
        }

        // Handle client messages
        for (int i = 0; i < BEGASEP_NUM_CLIENTS; i++)
        {
            if (clients[i].fd > 0 && FD_ISSET(clients[i].fd, &working_set))
            {
                char buffer[BUFFER_SIZE];
                ssize_t bytes_received = recv(clients[i].fd, buffer, sizeof(buffer), 0);

                if (bytes_received <= 0)
                {
                    // Client disconnected
                    FD_CLR(clients[i].fd, &master_set);
                    remove_client(i);
                }
                else
                {
                    if (handleMsg(clients[i].fd, buffer, bytes_received) < 0)
                    {
                        // Protocol error, disconnect client
                        FD_CLR(clients[i].fd, &master_set);
                        remove_client(i);
                    }
                }
            }
        }

        // Check if we need to perform a betting run
        time_t current_time = time(NULL);
        if (current_time - last_betting_run >= 15)
        {
            // Check if there are clients who have bet
            int betting_clients = 0;
            for (int i = 0; i < BEGASEP_NUM_CLIENTS; i++)
            {
                if (clients[i].fd > 0 && clients[i].status == BEGASEP_BET)
                {
                    betting_clients++;
                }
            }

            if (betting_clients > 0)
            {
                perform_betting_run();

                // Update max_fd and master_set after clients are removed
                max_fd = listen_fd;
                FD_ZERO(&master_set);
                FD_SET(listen_fd, &master_set);

                for (int i = 0; i < BEGASEP_NUM_CLIENTS; i++)
                {
                    if (clients[i].fd > 0)
                    {
                        FD_SET(clients[i].fd, &master_set);
                        if (clients[i].fd > max_fd)
                            max_fd = clients[i].fd;
                    }
                }
            }
            else
            {
                last_betting_run = current_time;
            }
        }
    }

    close(listen_fd);
    return 0;
}