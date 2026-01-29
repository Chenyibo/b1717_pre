CC = clang
CFLAGS = -Wall -Wpedantic -Werror -Wextra

all: httpserver

httpserver: httpserver.o requests.o asgn2_helper_funcs.o
	$(CC) -o httpserver httpserver.o requests.o asgn2_helper_funcs.o

asgn2_helper_funcs.o: asgn2_helper_funcs.c asgn2_helper_funcs.h
	$(CC) $(CFLAGS) -c asgn2_helper_funcs.c

httpserver.o: httpserver.c
	$(CC) $(CFLAGS) -c httpserver.c

requests.o: requests.c requests.h
	$(CC) $(CFLAGS) -c requests.c

clean:
	rm -f httpserver httpserver.o requests.o test*.txt asgn2_helper_funcs.o download.txt new.txt

format:
	clang-format -i -style=file *.[ch]