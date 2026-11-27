EXEC = simple-shell
LIBS = -lreadline
SRC = simple-shell.c

build:
	gcc -g -Wall -Wpedantic $(SRC) -o $(EXEC) $(LIBS) && chmod +x $(EXEC)

run: build
	./$(EXEC)

debug: build
	gdb $(EXEC)

clean:
	rm -f $(EXEC) *.o
