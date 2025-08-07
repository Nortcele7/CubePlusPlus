CXX = g++
LIBS = -lglfw3 -lopengl32 -lgdi32
INCLUDES = -Iinclude -IC:/ProgramData/chocolatey/lib/glfw3/tools/glfw-3.0.4.bin.WIN32/include
LIBPATH = -LC:/ProgramData/chocolatey/lib/glfw3/tools/glfw-3.0.4.bin.WIN32/lib-mingw
CFLAGS = -Wall -O2 -std=c++11 -pipe -DDEBUG
LFLAGS = -static-libgcc -static-libstdc++

SRCS = src/cube.cpp \
	   src/cube4.cpp \
	   src/viewer_gl.cpp \
	   src/algo_krof.cpp \
	   src/algo_kociemba.cpp

EXAMPLE_SRCS = example/solver.cpp
EXAMPLE_OBJS = $(EXAMPLE_SRCS:.cpp=.o) 

INTERACTIVE_SRCS = interactive_solver.cpp
INTERACTIVE_OBJS = $(INTERACTIVE_SRCS:.cpp=.o)

OBJS = $(SRCS:.cpp=.o) $(EXAMPLE_OBJS)
INTERACTIVE_ALL_OBJS = $(SRCS:.cpp=.o) $(INTERACTIVE_OBJS)

EXE_NAME = solver
INTERACTIVE_EXE_NAME = interactive_solver

.PHONY: clean install-deps interactive

all: install-deps example

install-deps:
	@echo "Installing OpenGL and GLFW dependencies..."
	@if command -v apt-get >/dev/null 2>&1; then \
		sudo apt-get update && sudo apt-get install -y libgl1-mesa-dev libglfw3-dev; \
	elif command -v yum >/dev/null 2>&1; then \
		sudo yum install -y mesa-libGL-devel glfw-devel; \
	elif command -v dnf >/dev/null 2>&1; then \
		sudo dnf install -y mesa-libGL-devel glfw-devel; \
	elif command -v pacman >/dev/null 2>&1; then \
		sudo pacman -S --noconfirm mesa glfw-x11; \
	elif command -v zypper >/dev/null 2>&1; then \
		sudo zypper install -y Mesa-libGL-devel libglfw3-devel; \
	elif command -v brew >/dev/null 2>&1; then \
		brew install glfw; \
	elif command -v choco >/dev/null 2>&1; then \
		choco install -y glfw3; \
	else \
		echo "Package manager not found. Please install OpenGL and GLFW manually."; \
		echo "Required packages: OpenGL development libraries, GLFW3 development libraries"; \
	fi

example: $(OBJS)
	$(CXX) $(CFLAGS) $(LFLAGS) $(LIBPATH) $(OBJS) $(LIBS) -o $(EXE_NAME)

interactive: $(INTERACTIVE_ALL_OBJS)
	$(CXX) $(CFLAGS) $(LFLAGS) $(LIBPATH) $(INTERACTIVE_ALL_OBJS) $(LIBS) -o $(INTERACTIVE_EXE_NAME)

.cpp.o:
	$(CXX) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	rm -v $(OBJS) $(EXE_NAME)
