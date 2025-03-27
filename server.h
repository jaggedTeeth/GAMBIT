
#ifndef SERVER_H
#define SERVER_H

#include <sys/types.h>
#include <unistd.h>
#include <sys/socket.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/ioctl.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/time.h>
#include <time.h>


#include "begasep.h"

static ssize_t handleMsg(const int listen, const int i, char *buffer, BEGASEP_TYPE *clientStatus, uint32_t *clientBet);
static int handleOpen(const int id, const int i, const BEGASEP header, const size_t size, BEGASEP_TYPE *clientStatus);
static int handleBet(const int id,const int i, const char *buffer, const size_t size, BEGASEP_TYPE *clientStatus, uint32_t *clientBet);
static void handleResult(const int id,const int i, const uint32_t Winning, BEGASEP_TYPE *clientStatus, const uint32_t *clientBet);
int main(int argc, char *argv[]);


#endif //SERVER_H
