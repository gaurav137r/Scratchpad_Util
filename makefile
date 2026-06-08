CC = gcc
# This command turns your XML + PNG into a .c file the compiler understands
RESOURCES = resources.c
CFLAGS = $(shell pkg-config --cflags gtk4)
LIBS = $(shell pkg-config --libs gtk4)
TARGET = scratchpad
SRC = scratchpad.c $(RESOURCES)

all: $(TARGET)

# Rule to generate the resource C file
$(RESOURCES): resources.xml icon.png
	glib-compile-resources resources.xml --target=$(RESOURCES) --generate-source

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $(TARGET) $(SRC) $(LIBS)

clean:
	rm -f $(TARGET) $(RESOURCES)
