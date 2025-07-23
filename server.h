
#ifndef SERVER_H
#define SERVER_H

#include <sys/types.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <arpa/inet.h>
#include <string.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>
#include <stdbool.h>

#include "begasep.h"

static uint16_t getNextClientId();
static int findClientByFd(int fd);
static void removeClient(int index);
static ssize_t handleMsg(int client_fd, char *buffer, ssize_t bytes_received);
static int handleOpen(int client_index, BEGASEP header, size_t size);
static int handleBet(int client_index, const char *buffer, size_t size);
static void performBettingRun();
int main(void);

#endif // SERVER_H
