CC      = gcc
CFLAGS  = -std=gnu17 -Wall -Wextra -O2
TARGET  = router
SRCS    = main.c router.c net.c globals.c
OBJS    = $(SRCS:.c=.o)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^

%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f $(OBJS)

distclean: clean
	rm -f $(TARGET)

.PHONY: clean distclean
