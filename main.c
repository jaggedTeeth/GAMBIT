/*
** selectserver.c -- a cheezy multiperson chat server
*/

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <netdb.h>

#include "begasep.h"

#define PORT "9034" // port we're listening on

// get sockaddr, IPv4 or IPv6:
int main(void)
{
    printf("%i", sizeof(BEGASEP));
    printf("%i", sizeof(BET_MSG));
    printf("%i", sizeof(ACCEPT_MSG));
    printf("%i", sizeof(RESULT_MSG));
}