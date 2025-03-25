NAME_SERVER = server

NAME_CLIENT = client

CC = gcc

PORT = 2020

HOSTNAME = localhost

CFLAGS = -Wall -Wextra -Werror -std=c11

SERVER_CFILES = server.c

CLIENT_CFILES = client.c

CFILES = $(SERVER_CFILES) $(CLIENT_CFILES)

OBJ := $(CFILES:%.c=%.o)


all: $(NAME_SERVER)	$(NAME_CLIENT)

$(NAME_SERVER):
	$(CC) $(SERVER_CFILES) $(CFLAGS) -o $@

$(NAME_CLIENT):
	$(CC) $(CLIENT_CFILES) $(CFLAGS) -o $@

run:
	./$(NAME_SERVER) &
	./$(NAME_CLIENT) 127.0.0.1

clean:
	rm -rf $(OBJ)

fclean:
	rm -rf $(OBJ) $(NAME_CLIENT) $(NAME_SERVER)

re: fclean all