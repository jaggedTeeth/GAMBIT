#ifndef BEGASEP_H
# define BEGASEP_H

#include <stdio.h>
#include <stdint.h>
#include <limits.h>

#define BEGASEP_NUM_CLIENTS  40
#define BEGASEP_NUM_MIN      0xe0ffff00
#define BEGASEP_NUM_MAX      0xe0ffffaa
#define PORT 8080
#define BUFFER_SIZE 1024

typedef enum {
    BEGASEP_OPEN = 1,
    BEGASEP_ACCEPT = 2,
    BEGASEP_BET = 3,
    BEGASEP_RESULT = 4
} BEGASEP_TYPE;


typedef struct BEGASEP{
    uint8_t Ver : 3;
    uint8_t Len : 5;
    uint8_t Type;
    uint16_t Client_Id;
} BEGASEP;




#endif