#ifndef MATRIX_CALCULATOR_CONSOLE_H
#define MATRIX_CALCULATOR_CONSOLE_H

#include "Matrix.h"

namespace matrix_calculator {

inline int RunConsole(std::istream& input, std::ostream& output) {
    std::vector<Matrix> matrices;
    const auto matrix_at = [&matrices](int index) -> const Matrix& {
        if (index < 1 || static_cast<std::size_t>(index) > matrices.size()) {
            throw std::invalid_argument("Invalid matrix number.");
        }
        return matrices[index - 1];
    };
    const auto save = [&matrices, &output](Matrix result) {
        matrices.push_back(std::move(result));
        output << "Matrix number is " << matrices.size() << '\n';
        matrices.back().Print(output);
    };

    std::string line;
    while (std::getline(input, line)) {
        std::istringstream command(line);
        char prefix;
        std::string action;
        if (!(command >> prefix >> action) || (prefix != '/' && prefix != '\\')) {
            continue;
        }

        try {
            if (action == "end") {
                break;
            }
            if (action == "read") {
                std::ostringstream contents;
                while (std::getline(input, line)) {
                    std::istringstream marker(line);
                    char marker_prefix;
                    std::string marker_action;
                    if ((marker >> marker_prefix >> marker_action) &&
                        (marker_prefix == '/' || marker_prefix == '\\') && marker_action == "finish") {
                        break;
                    }
                    contents << line << '\n';
                }
                if (!input) {
                    throw std::invalid_argument("Finish matrix input with /finish.");
                }
                std::istringstream values(contents.str());
                matrices.push_back(Matrix::Read(values));
                output << "Matrix number " << matrices.size() << " has been read.\n";
            } else if (action == "transpose") {
                int operand;
                if (!(command >> operand)) {
                    throw std::invalid_argument("Enter a matrix number.");
                }
                save(matrix_at(operand).Trans());
            } else if (action == "cal") {
                int left, right;
                char operation;
                if (!(command >> left >> operation >> right)) {
                    throw std::invalid_argument("Enter two integers separated by an operator.");
                }
                switch (operation) {
                    case '+': save(matrix_at(left) + matrix_at(right)); break;
                    case '-': save(matrix_at(left) - matrix_at(right)); break;
                    case '@': save(matrix_at(left) * matrix_at(right)); break;
                    case '^': save(matrix_at(left) ^ right); break;
                    case '*': save(left * matrix_at(right)); break;
                    default: throw std::invalid_argument("Unsupported calculation operator.");
                }
            } else {
                throw std::invalid_argument("Unsupported command.");
            }
        } catch (const std::invalid_argument& error) {
            output << "Error: " << error.what() << '\n';
        }
    }
    return 0;
}

}  // namespace matrix_calculator

#endif
