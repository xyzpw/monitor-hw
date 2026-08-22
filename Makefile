GXX = g++
TARGET = monitorhw
SOURCES = src/*.cc
CFLAGS = -Wall -std=c++20 -Iinclude -o $(TARGET)

$(TARGET): $(SOURCES)
	$(GXX) $(CFLAGS) $(SOURCES)
