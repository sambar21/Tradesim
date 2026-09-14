CXX = g++
CXXFLAGS = -std=c++17 -O2 -Wall -Wextra -pedantic
TARGET = main
SOURCES = main.cpp Market.cpp OrderBook.cpp
OBJECTS = $(SOURCES:.cpp=.o)
THREAD_TARGET = threaded
THREAD_SOURCES = threaded_main.cpp threaded/ThreadedEngine.cpp OrderBook.cpp
NATIVE_TARGET = native-benchmark
NATIVE_SOURCES = native_benchmark.cpp Market.cpp OrderBook.cpp threaded/ThreadedEngine.cpp

$(TARGET): $(OBJECTS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJECTS)

$(THREAD_TARGET): $(THREAD_SOURCES)
	$(CXX) $(CXXFLAGS) -pthread -o $@ $(THREAD_SOURCES)

$(NATIVE_TARGET): $(NATIVE_SOURCES)
	$(CXX) $(CXXFLAGS) -pthread -o $@ $(NATIVE_SOURCES)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJECTS) $(TARGET)

.PHONY: clean threaded native-benchmark
