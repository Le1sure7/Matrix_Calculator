# Matrix Calculator

## Windows frontend

Open `dist/Matrix_Calculator.exe` on Windows to run the portable build. It uses only Windows system DLLs.

To rebuild it with MinGW-w64 and C++17, run these commands from the project directory.

```powershell
New-Item -ItemType Directory -Path dist -Force
windres resource.rc -O coff -o resource.o
g++ -std=c++17 -O2 -static -s Matrix_Calculator.cpp resource.o -mwindows -lgdi32 -o dist/Matrix_Calculator.exe
.\dist\Matrix_Calculator.exe
```

The build embeds `assets/icon.ico` in the executable. To change the icon, replace the multi-size ICO and rebuild. The original artwork is in `assets/icon.png`.

Enter one matrix row per line, with elements separated by spaces or commas. Click **Add matrix**, select an operation and its operands, then click **Calculate**. Each result is saved under a new matrix number and can be used in another calculation.

The window supports transpose, addition, subtraction, matrix multiplication, scalar multiplication, non-negative integer powers, and elementary row transformations. Row numbers start at 1. Naming, inversion, determinant, rank, LU decomposition, and Gaussian elimination are unfinished.

`Matrix.h` is the calculation library. `Matrix_Front.h` provides the Win32 window through `matrix_calculator::Frontend::Run`. Both are header-only.

## Console

```powershell
g++ -std=c++17 -DMATRIX_CALCULATOR_CONSOLE Matrix_Calculator.cpp -o Matrix_Console.exe
.\Matrix_Console.exe
```

Use `/read` followed by the matrix rows and `/finish` on its own line. Use the assigned matrix numbers with `/transpose 1`, `/cal 1 + 2`, `/cal 1 - 2`, `/cal 1 @ 2`, `/cal 1 ^ 2`, and `/cal 2 * 1`. The last command multiplies matrix 1 by the integer 2. Use `/end` to quit. A backslash can also be used as the command prefix.
