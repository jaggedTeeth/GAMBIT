#ifndef GAMBIT_H
#define GAMBIT_H

#include <stdint.h>

#define GAMBIT_NUM_CLIENTS 40
#define GAMBIT_NUM_MIN 0xe0ffff00
#define GAMBIT_NUM_MAX 0xe0ffffaa
#define PORT 2222
#define BUFFER_SIZE 20

typedef enum
{
    GAMBIT_OPEN = 1,
    GAMBIT_ACCEPT = 2,
    GAMBIT_BET = 3,
    GAMBIT_RESULT = 4
} GAMBIT_TYPE;

typedef struct GAMBIT
{
    uint8_t Ver_Len; // Ver (4 bits) + Len (4 bits)
    uint8_t Type;
    uint16_t Client_Id;
} __attribute__((packed)) GAMBIT;

typedef struct OPEN_MSG
{
    GAMBIT header;
} __attribute__((packed)) OPEN_MSG;

typedef struct ACCEPT_MSG
{
    GAMBIT header;
    uint32_t lowerRange;
    uint32_t upperRange;
} __attribute__((packed)) ACCEPT_MSG;

typedef struct BET_MSG
{
    GAMBIT header;
    uint32_t betNo;
} __attribute__((packed)) BET_MSG;

typedef struct RESULT_MSG
{
    GAMBIT header;
    uint8_t result;
    uint32_t winningNo;
} __attribute__((packed)) RESULT_MSG;

#endif