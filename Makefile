CC = gcc
CFLAGS = -O2 -Wall -std=c11
TARGET = graph_cascade

all: $(TARGET)

$(TARGET): graph_cascade.c
	$(CC) $(CFLAGS) graph_cascade.c -o $(TARGET)

clean:
	rm -f $(TARGET)
