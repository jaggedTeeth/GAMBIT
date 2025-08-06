#ifndef BEGASEP_H
#define BEGASEP_H

#include <stdint.h>

#define BEGASEP_NUM_CLIENTS 40
#define BEGASEP_NUM_MIN 0xe0ffff00
#define BEGASEP_NUM_MAX 0xe0ffffaa
#define PORT 2222
#define BUFFER_SIZE 20

typedef enum
{
    BEGASEP_OPEN = 1,
    BEGASEP_ACCEPT = 2,
    BEGASEP_BET = 3,
    BEGASEP_RESULT = 4
} BEGASEP_TYPE;

typedef struct BEGASEP
{
    uint8_t Ver_Len;    // Ver (4 bits) + Len (4 bits)
    uint8_t Type;
    uint16_t Client_Id;
} __attribute__((packed)) BEGASEP;

typedef struct OPEN_MSG
{
    BEGASEP header;
} __attribute__((packed)) OPEN_MSG;

typedef struct ACCEPT_MSG
{
    BEGASEP header;
    uint32_t lowerRange;
    uint32_t upperRange;
} __attribute__((packed)) ACCEPT_MSG;

typedef struct BET_MSG
{
    BEGASEP header;
    uint32_t betNo;
} __attribute__((packed)) BET_MSG;

typedef struct RESULT_MSG
{
    BEGASEP header;
    uint8_t result;
    uint32_t winningNo;
} __attribute__((packed)) RESULT_MSG;

#endif