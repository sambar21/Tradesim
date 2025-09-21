CXX = g++
CXXFLAGS = -std=c++11 -O2 -Wall -Wextra -pedantic
TARGET = main
SOURCES = main.cpp Market.cpp OrderBook.cpp
OBJECTS = $(SOURCES:.cpp=.o)

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: clean