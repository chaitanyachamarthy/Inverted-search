CC     = gcc
CFLAGS = -Wall -Wextra
TARGET = inverted_search
OBJS   = main.o data_base.o

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) -o $@ $(OBJS)

%.o: %.c data_base.h
	$(CC) $(CFLAGS) -c $< -o $@

run: $(TARGET)
	./$(TARGET) file1.txt file2.txt

clean:
	$(RM) $(OBJS) $(TARGET) $(TARGET).exe

.PHONY: all run clean
