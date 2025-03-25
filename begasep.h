#ifndef BEGASEP_H
#define BEGASEP_H

#include <stdio.h>
#include <stdint.h>
#include <limits.h>

#define BEGASEP_NUM_CLIENTS 40
#define BEGASEP_NUM_MIN 0xe0ffff00
#define BEGASEP_NUM_MAX 0xe0ffffaa
#define PORT 8080
#define BUFFER_SIZE 1024

typedef enum
{
    BEGASEP_OPEN = 0,
    BEGASEP_ACCEPT = 1,
    BEGASEP_BET = 2,
    BEGASEP_RESULT = 3
} BEGASEP_TYPE;

typedef struct BEGASEP
{
    uint8_t Ver : 3;
    uint8_t Len : 5;
    uint8_t Type;
    uint16_t Client_Id;
} BEGASEP;

typedef struct OPEN_MSG
{
    BEGASEP header;
} OPEN_MSG;

typedef struct ACCEPT_MSG
{
    BEGASEP header;
    uint32_t upperRange;
    uint32_t lowerRange;
} ACCEPT_MSG;

typedef struct BET_MSG
{
    BEGASEP header;
    uint32_t betNo;
} BET_MSG;

#pragma pack(1)
typedef struct RESULT_MSG
{
    BEGASEP header;
    uint8_t result;
    uint32_t winningNo;
} RESULT_MSG;
#pragma pack()

#endif