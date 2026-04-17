# ============================================================
#  SRMS Makefile — Works on Windows (MinGW) and Linux
# ============================================================

CXX      = g++
CXXFLAGS = -std=c++17 -O2 -Wall
TARGET   = srms
SQLITE   = sqlite3/sqlite3.c

# Windows: link with ws2_32 (WinSock2 for HTTP server)
ifeq ($(OS), Windows_NT)
    TARGET  := srms.exe
    LDFLAGS := -lws2_32
    MKDIR   := if not exist data mkdir data
else
    LDFLAGS :=
    MKDIR   := mkdir -p data
endif

.PHONY: all run clean setup

all: $(TARGET)

$(TARGET): main.cpp $(SQLITE) src/student.h src/database.h src/server.h
	$(CXX) $(CXXFLAGS) -o $(TARGET) main.cpp $(SQLITE) $(LDFLAGS)
	@echo Build successful: $(TARGET)

run: $(TARGET)
	$(MKDIR)
	./$(TARGET)

clean:
	-rm -f srms srms.exe
	@echo Cleaned.

setup:
	@echo Run setup.bat (Windows) or download sqlite3.h/.c to sqlite3/ manually.
