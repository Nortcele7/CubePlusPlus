CubePlusPlus - Rubik's Cube Solver
==================================

This project simulates, manipulates, and solves Rubik's Cubes using advanced algorithms (Kociemba, Krof) and provides interactive and automatic solving modes.

---

## Setup Instructions

### 1. Prerequisites
- Windows or Linux laptop
- C++ compiler (e.g., g++, clang, or MSVC)
- Make utility (for building with Makefile)
- (Optional) OpenGL libraries for graphical visualization

---

## Libraries Used and How to Download Them

### 1. C++ Compiler
- **Windows:**  
  - Install MinGW (g++) from https://www.mingw-w64.org/ or Visual Studio (MSVC) from https://visualstudio.microsoft.com/
- **Linux:**  
  - Install g++:  
    ```sh
    sudo apt update
    sudo apt install build-essential
    ```

### 2. Make Utility
- **Windows:**  
  - Install from Chocolatey:  
    ```sh
    choco install make
    ```
  - Or use MinGW/MSYS2 which includes `make`.
- **Linux:**  
  - Usually pre-installed. If not:  
    ```sh
    sudo apt install make
    ```

### 3. OpenGL (Optional, for viewer_gl)
- **Windows:**  
  - Install freeglut and OpenGL development libraries:
    - Download freeglut: http://freeglut.sourceforge.net/
    - Add the include and lib folders to your compiler paths.
    - For MSVC, install via vcpkg:
      ```sh
      vcpkg install freeglut
      ```
    - For MinGW, download and copy DLLs to your project folder.
- **Linux:**  
  - Install OpenGL and GLUT:
    ```sh
    sudo apt install libgl1-mesa-dev freeglut3-dev
    ```

### How to Link OpenGL (If Using Viewer)
- Add `-lGL -lglut -lGLU` to your g++ command:
  ```sh
  g++ -std=c++11 -Iinclude src/cube.cpp src/algo_kociemba.cpp src/viewer_gl.cpp interactive_solver.cpp -o interactive_solver.exe -lGL -lglut -lGLU
  ```

### 2. Clone the Repository
Clone the project to your laptop:
```sh
git clone https://github.com/Nortcele7/CubePlusPlus.git
```

### 3. Build the Project
Open a terminal in the project folder and run:
```sh
make
```
This will build the executables (`interactive_solver.exe`, `solver.exe`).

If you are on Windows and don't have `make`, you can compile manually:
```sh
g++ -std=c++11 -Iinclude src/cube.cpp src/algo_kociemba.cpp src/viewer_gl.cpp interactive_solver.cpp -o interactive_solver.exe
```

### 4. Run the Solver
To run the interactive solver:
```sh
./interactive_solver.exe -i
```
To run the automatic solver:
```sh
./interactive_solver.exe
```

### 5. Controls (Interactive Mode)
- U, D, F, B, L, R: Rotate faces
- Ctrl + key: Counter-clockwise rotation
- SPACE: Solve current cube state
- ESC: Exit
- I: Toggle interactive mode

---

## Project Structure
- `src/` - Source code files
- `include/` - Header files
- `interactive_solver.cpp` - Main interactive program
- `Makefile` - Build instructions
- `README.md` - Project documentation

---

## Troubleshooting
- If you get missing library errors, ensure you have a C++ compiler and Make installed.
- For graphics (viewer_gl), you may need OpenGL libraries (optional).

---

## More Info
- For algorithm details, see `src/algo_kociemba.cpp` and `src/algo_krof.cpp`.
- For cube logic, see `src/cube.cpp` and `include/cube.h`.

---

Happy Solving!
