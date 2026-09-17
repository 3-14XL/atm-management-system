CC ?= cc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic
objects = src/main.o src/system.o src/auth.o

atm: $(objects)
	$(CC) $(CFLAGS) -o $@ $(objects)

$(objects): src/header.h

.PHONY: clean

clean:
	rm -f $(objects) atm
