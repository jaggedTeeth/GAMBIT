NAME_SERVER = server

NAME_CLIENT = client

CC = gcc

PORT = 2222

HOSTNAME = localhost

CFLAGS = -Wall -Wextra -Werror -std=c11

SERVER_CFILES = server.c

CLIENT_CFILES = client.c

CFILES = $(SERVER_CFILES) $(CLIENT_CFILES)


all: $(NAME_SERVER)	$(NAME_CLIENT)

$(NAME_SERVER):
	$(CC) $(SERVER_CFILES) $(CFLAGS) -o $@

$(NAME_CLIENT):
	$(CC) $(CLIENT_CFILES) $(CFLAGS) -o $@

run-server:
	./$(NAME_SERVER)

run-client:
	./$(NAME_CLIENT) 127.0.0.1

run-many:
	seq 40 | xargs -P40 -I{} ./$(NAME_CLIENT)

run-a-lot:
	seq 600 | xargs -P600 -I{} ./$(NAME_CLIENT)	
clean:
	rm -f $(NAME_CLIENT) $(NAME_SERVER)

fclean: clean

re: fclean all
