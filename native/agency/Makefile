CC ?= cc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic -Werror

.PHONY: test clean
test: test_agency
	./test_agency

test_agency: agency.c test_agency.c agency.h
	$(CC) $(CFLAGS) -I. agency.c test_agency.c -o $@

clean:
	rm -f test_agency
