CXX = g++
CXXFLAGS = -O3 -std=c++17 -Wall -Wextra
LDFLAGS = -lpcap

TARGET = cme_decoder
SRCS = CME_Decoding.cpp decode_functions.cpp useful.cpp order_book.cpp json_write.cpp
OBJS = $(SRCS:.cpp=.o)

all: json.hpp $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS) $(LDFLAGS)

%.o: %.cpp useful.hpp decode_functions.hpp order_book.hpp json.hpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

json.hpp:
	curl -L -O https://github.com/nlohmann/json/releases/download/v3.11.2/json.hpp

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
