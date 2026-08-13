CXX = clang++
CXXFLAGS = -std=c++17 -Wall -O2 -Iinclude
LDFLAGS = 

ifeq ($(shell uname), Darwin)
    LDFLAGS += -framework CoreFoundation -framework IOKit
endif

SRCS = src/main.cpp src/system_metrics.cpp src/websocket_server.cpp
OBJS = $(SRCS:.cpp=.o)
TARGET = system_monitor

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) $(OBJS) -o $(TARGET) $(LDFLAGS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: all
	./$(TARGET) --port 8080 --rate 100

.PHONY: all clean run
