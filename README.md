# GAMBIT - GAMe Betting Interactive Terminal 

A client-server implementation of the GAMBIT that enables multiple clients to participate in a number guessing betting game.

## Overview

This project implements a custom protocol for a betting game where:
- Clients connect to a server and place bets on numbers within a specified range
- The server manages multiple concurrent clients (up to 40)
- Betting rounds occur with random winning numbers
- Results are communicated back to all participating clients

## Protocol Details

The GAMBIT protocol uses a binary message format with the following message types:

### Message Types
- **OPEN** (1): Client requests to join the game
- **ACCEPT** (2): Server accepts client and provides betting range
- **BET** (3): Client places a bet on a number
- **RESULT** (4): Server announces the winning number and results

### Message Structure
All messages start with a common header:
```c
typedef struct GAMBIT {
    uint8_t Ver_Len;    // Version (4 bits) + Length (4 bits)
    uint8_t Type;       // Message type
    uint16_t Client_Id; // Unique client identifier
} GAMBIT;
```

### Configuration
- **Port**: 2222
- **Max Clients**: 40
- **Number Range**: 0xe0ffff00 to 0xe0ffffaa
- **Buffer Size**: 20 bytes

## Files Structure

```
├── gambit.h      # Protocol definitions and message structures
├── server.c       # Server implementation
├── server.h       # Server header file
├── client.c       # Client implementation
├── Makefile       # Build configuration
└── README.md      # This file
```

## Building the Project

### Prerequisites
- GCC compiler
- Linux/Unix environment
- Make utility

### Compilation
```bash
make all
```

This will create two executables:
- `server` - The game server
- `client` - The client application

### Individual Builds
```bash
make server    # Build only server
make client    # Build only client
```

### Clean Build
```bash
make clean     # Remove compiled files
```

## Usage

### Starting the Server
```bash
./server
```
The server will start listening on port 2222 for incoming client connections.

### Connecting Clients
```bash
./client [server_ip]
```

- If no IP is provided, defaults to localhost (127.0.0.1)
- Supports both IPv4 and IPv6 addresses
- Example: `./client 192.168.1.100`

## Game Flow

1. **Connection**: Client sends OPEN message to server
2. **Acceptance**: Server responds with ACCEPT message containing betting range
3. **Betting**: Client sends BET message with chosen number
4. **Results**: Server periodically announces results to all clients

## Technical Features

- **Concurrent Connections**: Handles up to 40 simultaneous clients
- **Protocol Compliance**: Strict adherence to GAMBIT message format
- **Network Support**: IPv4 and IPv6 compatibility
- **Error Handling**: Robust connection and message validation
- **Packed Structures**: Efficient binary protocol implementation
- **Non-blocking I/O**: Uses a non-blocking socket model with `select()` instead of multithreading

## Development

### Compiler Flags
- `-Wall -Wextra -Werror`: Strict warning and error checking
- `-std=c11`: C11 standard compliance

### Key Components
- **Message Handling**: Binary protocol parsing and generation
- **Client Management**: Connection tracking and state management
- **Betting Logic**: Random number generation and result calculation
- **Network Programming**: Socket-based TCP communication

## Testing

To test the system:
1. Start the server in one terminal
2. Launch multiple clients from different terminals
3. Observe the betting game interaction and results

## Notes

- The project uses packed structures for efficient network communication
- Client IDs are automatically assigned by the server
- The betting range is defined by `GAMBIT_NUM_MIN` and `GAMBIT_NUM_MAX`
- All network communication uses host byte order conversion where necessary
