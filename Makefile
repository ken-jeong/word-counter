C      = gcc
CFLAGS  = -O2 -Wall -std=c11
TARGET  = wordCount

$(TARGET): wordCount.c uthash.h
	$(CC) $(CFLAGS) -o $@ wordCount.c

benchCompare: research/benchCompare.c uthash.h
	$(CC) $(CFLAGS) -I. -o research/$@ research/benchCompare.c

clean:
	rm -f $(TARGET) research/benchCompare