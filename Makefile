CC = gcc
CFLAGS = -Wall -Wextra -Werror -I./src
LDFLAGS = -lm
SRC = src/disk_watch.c src/valid_paths.c src/exit.c src/daemon.c src/utils.c src/fanotify.c src/entropy_calc.c
OBJ = $(SRC:.c=.o)
TARGET = disk_watch

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(OBJ) -o $@ $(CFLAGS) $(LDFLAGS)

%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -f $(OBJ)

fclean: clean
	rm -f $(TARGET)

re: fclean all

.PHONY: all clean fclean re