CC ?= gcc
CFLAGS ?= -std=c99 -Wall -Wextra -pedantic -O2 -IC_Modular/C_Modular/Headers
LDLIBS ?= -lm
TARGET ?= build/monitor
SOURCES = C_Modular/C_Modular/Source/main.c C_Modular/C_Modular/Source/calculations.c C_Modular/C_Modular/Source/dynamic_array.c C_Modular/C_Modular/Source/statistics.c
HEADERS = C_Modular/C_Modular/Headers/calculations.h C_Modular/C_Modular/Headers/dynamic_array.h C_Modular/C_Modular/Headers/statistics.h

all: $(TARGET)

$(TARGET): $(SOURCES) $(HEADERS)
	mkdir -p build
	$(CC) $(CFLAGS) $(SOURCES) -o $(TARGET) $(LDLIBS)

clean:
	rm -rf build
