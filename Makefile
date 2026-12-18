CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -pedantic -O2
LDLIBS ?= -lm
TARGET ?= monitor
SOURCES = main.c functions.c
HEADERS = functions.h

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDLIBS)

clean:
	rm -f $(TARGET) $(TARGET).exe
