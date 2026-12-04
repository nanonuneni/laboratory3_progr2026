# Compiler and flags
CXX = g++
CXXFLAGS = -std=c++17 -Wall -Wextra -O2 -I include

# Directories
SRCDIR = src
INCDIR = include
BUILDDIR = build

# Target executable
TARGET = audio_lab

# Find all .cpp files in src/
SRCS = $(wildcard $(SRCDIR)/*.cpp)
# Convert to .o files in build/
OBJS = $(patsubst $(SRCDIR)/%.cpp,$(BUILDDIR)/%.o,$(SRCS))

# Default target
all: $(TARGET)

# Link executable from object files
$(TARGET): $(OBJS)
	$(CXX) $(CXXFLAGS) -o $@ $^

# Compile .cpp to .o
$(BUILDDIR)/%.o: $(SRCDIR)/%.cpp $(INCDIR)/wav_utils.h
	@mkdir -p $(BUILDDIR)
	$(CXX) $(CXXFLAGS) -c $< -o $@

# Clean build artifacts
clean:
	rm -rf $(BUILDDIR) $(TARGET) *.wav

# Run the program
run: $(TARGET)
	./$(TARGET)

# Phony targets
.PHONY: all clean run