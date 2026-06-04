CC := gcc
TARGET := main
SRCS := main.c motor.c

LIBMODBUS_PREFIX := $(HOME)/opt/libmodbus-local/usr
CFLAGS := -g -O0 -Wall -Wextra -I$(LIBMODBUS_PREFIX)/include
LDFLAGS := -L$(LIBMODBUS_PREFIX)/lib/x86_64-linux-gnu -Wl,-rpath,$(LIBMODBUS_PREFIX)/lib/x86_64-linux-gnu
LDLIBS := -lmodbus

.PHONY: all clean

all: $(TARGET)

$(TARGET): $(SRCS)
	env -u CPATH -u C_INCLUDE_PATH -u CPLUS_INCLUDE_PATH -u LIBRARY_PATH \
		$(CC) $(CFLAGS) $(SRCS) -o $@ $(LDFLAGS) $(LDLIBS)

clean:
	rm -f $(TARGET)
