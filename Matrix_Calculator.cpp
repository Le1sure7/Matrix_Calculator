#ifdef MATRIX_CALCULATOR_CONSOLE
#include "Matrix_Console.h"

#include <iostream>

int main() {
    return matrix_calculator::RunConsole(std::cin, std::cout);
}
#else
#include "Matrix_Front.h"

int WINAPI WinMain(HINSTANCE instance, HINSTANCE, LPSTR, int show) {
    return matrix_calculator::Frontend::Run(instance, show);
}
#endif
