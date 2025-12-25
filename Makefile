# Makefile for Linux_27DR_RFSOC Project

# Compiler settings
CC = gcc
CFLAGS = -Wall -Wextra -g -D_GNU_SOURCE -I./rflib
LDFLAGS = -lpthread

# 源文件列表
SRCS = main.c hw_access.c sysmon.c uart.c uart_control.c rfdc_init.c clock_config.c i2c.c gpio_control.c \
       rflib/xrfdc.c rflib/xrfdc_g.c rflib/xrfdc_mts.c rflib/xrfdc_sinit.c rflib/mmap_io.c rflib/xrfdc_mixer.c

# Object files
OBJS = $(SRCS:.c=.o)

# Executable name
TARGET = rfsoc_control

# Default target
all: $(TARGET)

# 修复时钟偏移问题的伪目标
fix-clock:
	touch *.c *.h
	@echo "Clock skew fixed! Run 'make clean' then 'make' to rebuild."

# Link the executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $^ $(LDFLAGS)

# Compile source files to object files
%.o: %.c
	$(CC) $(CFLAGS) -c -o $@ $<

# Clean target
clean:
	rm -f $(OBJS) $(TARGET)

# Phony targets
.PHONY: all clean