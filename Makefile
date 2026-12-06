CXX = g++
CXXFLAGS = -std=c++17 -Wall -O2

TARGET = app

SRCS = main.cpp geometry.cpp dcel.cpp sweep.cpp triangulation.cpp guards.cpp
OBJS = $(SRCS:.cpp=.o)

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $(TARGET) $(OBJS)

%.o: %.cpp
	$(CXX) $(CXXFLAGS) -c $< -o $@

clean:
	rm -f $(OBJS) $(TARGET)

run: $(TARGET)
	./$(TARGET)
