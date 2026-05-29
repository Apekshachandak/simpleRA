# *****************************************************
# Variables to control Makefile operation

CXX = g++
CXXFLAGS = -g -I .

SRC := $(wildcard *.cpp)
OBJS = $(SRC:.cpp=.o)

EXEC_DIR = ./executors
EXEC_SRC := $(wildcard $(EXEC_DIR)/*.cpp)
EXEC_OBJS = $(EXEC_SRC:.cpp=.o)

# ****************************************************
# Targets needed to bring the executable up to date

all: server

server: $(OBJS) $(EXEC_OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $(OBJS) $(EXEC_OBJS)

clean:
	rm -f *.o *~
	rm -f $(EXEC_DIR)/*.o $(EXEC_DIR)/*~
	rm -f server
	rm -f log
	rm -f ../data/temp/*

# Rule for main directory files
%.o: %.cpp global.h
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Rule for executor directory files (Fixed the typo here)
$(EXEC_DIR)/%.o: $(EXEC_DIR)/%.cpp global.h
	$(CXX) $(CXXFLAGS) -c $< -o $@