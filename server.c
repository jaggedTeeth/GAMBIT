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



static void NewConnection()
{

}


int main (void) { 

    fd_set read_fds, temp_fds;
    int max_fd, new_socket, server_fd=0;
    char buffer[1024] = {};
    struct sockaddr socket_config;
    int disable = 0;
    struct sockaddr_in6 addr;

    addr.sin6_family = AF_INET6;
    addr.sin6_port = htons(PORT);
    addr.sin6_addr = in6addr_any;

    FD_ZERO(&read_fds);
    FD_SET(server_fd, &read_fds);
    max_fd = BEGASEP_NUM_CLIENTS;
    
    if ((server_fd = socket(AF_INET6, SOCK_STREAM, 0)) < 0) 
        perror("socket failed");

    setsockopt(server_fd, IPPROTO_IPV6, IPV6_V6ONLY, &disable, sizeof(disable));
    
    if (bind(server_fd,(struct sockaddr*)&addr, sizeof(addr)) < 0) 
        perror("bind");

    if (listen(server_fd, 0) < 0) 
        perror("listen");
    while (true) {
        temp_fds = read_fds;
        if (select(max_fd + 1, &temp_fds, NULL, NULL, NULL) < 0) 
            perror("select error");

    
        for (int sockfd = 0; sockfd <= max_fd; sockfd++) {
            if (FD_ISSET(sockfd, &temp_fds)) {
                if (sockfd == server_fd) {
                    perror("we are lisening");
                } else {
                    // Handle existing connection
                    int bytes_received = recv(sockfd, buffer, sizeof(buffer), 0);
                    if (bytes_received == 0) {
                        // Connection closed
                        close(sockfd);
                        FD_CLR(sockfd, &read_fds);
                    } else {
                        // Process data
                    }
                }
            }
        }
    }
}