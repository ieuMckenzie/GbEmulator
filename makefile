CC = gcc
CFLAGS = -std=c11 -Wall -DGB_DOCTOR

TARGET = gb
SRCS = main.c cpu.c memory.c
OBJS = $(SRCS:.c=.o)

# Default test configuration
ROM = ../gb-test-roms/cpu_instrs/individual/01-special.gb
DOCTOR = ../gameboy-doctor/gameboy-doctor
TEST_ID = 1

# Default target: builds the emulator
all: $(TARGET)

# Link object files into the gb executable
$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJS)

# Compile individual .c files into .o files
%.o: %.c
	$(CC) $(CFLAGS) -c $< -o $@

# Run the emulator and verify the output log with gameboy-doctor
test: $(TARGET)
	-./$(TARGET) $(ROM)
	$(DOCTOR) log.txt cpu_instrs $(TEST_ID)

# Remove compiled binaries, object files, and logs
clean:
	rm -f $(OBJS) $(TARGET) log.txt

.PHONY: all test clean
