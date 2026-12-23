#ifndef MATRIX_CALCULATOR_MATRIX_H
#define MATRIX_CALCULATOR_MATRIX_H

#include <algorithm>
#include <cmath>
#include <cstddef>
#include <iomanip>
#include <sstream>
#include <stdexcept>
#include <string>
#include <utility>
#include <vector>

namespace matrix_calculator {

template <typename Number>
Number ParseNumber(const std::string& text, const char* error) {
    std::istringstream input(text);
    Number value{};
    if (!(input >> value) || !(input >> std::ws).eof() || !std::isfinite(value)) {
        throw std::invalid_argument(error);
    }
    return value;
}

class Matrix {
public:
    using Values = std::vector<std::vector<double>>;

    explicit Matrix(Values values) : values_(std::move(values)) {
        if (values_.empty() || values_.front().empty()) {
            throw std::invalid_argument("Enter at least one matrix element.");
        }
        for (const auto& row : values_) {
            if (row.size() != Columns()) {
                throw std::invalid_argument("Each matrix row must have the same number of elements.");
            }
        }
    }

    static Matrix Read(std::istream& input) {
        Values values;
        std::string line;
        while (std::getline(input, line)) {
            std::replace(line.begin(), line.end(), ',', ' ');
            std::replace(line.begin(), line.end(), '|', ' ');
            std::istringstream row_input(line);
            std::vector<double> row;
            std::string element;
            while (row_input >> element) {
                row.push_back(ParseNumber<double>(element, "Enter valid numbers in the matrix."));
            }
            if (!row.empty()) {
                values.push_back(std::move(row));
            }
        }
        return Matrix(std::move(values));
    }

    std::size_t Rows() const { return values_.size(); }
    std::size_t Columns() const { return values_.empty() ? 0 : values_.front().size(); }
    const Values& Data() const { return values_; }

    void Print(std::ostream& output) const {
        std::vector<std::vector<std::string>> cells;
        std::vector<std::size_t> widths(Columns());
        for (const auto& row : values_) {
            cells.emplace_back();
            for (std::size_t column = 0; column < Columns(); ++column) {
                std::ostringstream cell;
                cell << std::setprecision(12) << row[column];
                cells.back().push_back(cell.str());
                widths[column] = (std::max)(widths[column], cells.back().back().size());
            }
        }
        for (const auto& row : cells) {
            for (std::size_t column = 0; column < Columns(); ++column) {
                if (column != 0) {
                    output << "  ";
                }
                output << std::setw(static_cast<int>(widths[column])) << row[column];
            }
            output << '\n';
        }
    }

    Matrix Trans() const {
        Values result(Columns(), std::vector<double>(Rows()));
        for (std::size_t row = 0; row < Rows(); ++row) {
            for (std::size_t column = 0; column < Columns(); ++column) {
                result[column][row] = values_[row][column];
            }
        }
        return Matrix(std::move(result));
    }

    Matrix operator+(const Matrix& other) const { return AddScaled(other, 1.0); }
    Matrix operator-(const Matrix& other) const { return AddScaled(other, -1.0); }

    Matrix operator*(const Matrix& other) const {
        if (Columns() != other.Rows()) {
            throw std::invalid_argument("Matrix A must have as many columns as matrix B has rows.");
        }
        Values result(Rows(), std::vector<double>(other.Columns()));
        for (std::size_t row = 0; row < Rows(); ++row) {
            for (std::size_t column = 0; column < other.Columns(); ++column) {
                for (std::size_t index = 0; index < Columns(); ++index) {
                    result[row][column] += values_[row][index] * other.values_[index][column];
                }
            }
        }
        return Matrix(std::move(result));
    }

    Matrix operator*(double factor) const {
        Matrix result = *this;
        for (auto& row : result.values_) {
            for (double& value : row) {
                value *= factor;
            }
        }
        return result;
    }

    friend Matrix operator*(double factor, const Matrix& matrix) {
        return matrix * factor;
    }

    Matrix operator^(int exponent) const {
        if (Rows() != Columns()) {
            throw std::invalid_argument("Matrix A must be square for exponentiation.");
        }
        if (exponent < 0) {
            throw std::invalid_argument("Enter a non-negative integer exponent.");
        }
        Values identity(Rows(), std::vector<double>(Columns()));
        for (std::size_t row = 0; row < Rows(); ++row) {
            identity[row][row] = 1.0;
        }
        Matrix result(std::move(identity));
        Matrix base = *this;
        while (exponent > 0) {
            if (exponent % 2 == 1) {
                result = result * base;
            }
            exponent /= 2;
            if (exponent > 0) {
                base = base * base;
            }
        }
        return result;
    }

    Matrix RowTransform(int type, int row1, int row2 = 0, double factor = 1.0) const {
        if (type < 1 || type > 3 || row1 < 1 || static_cast<std::size_t>(row1) > Rows() ||
            (type != 2 && (row2 < 1 || static_cast<std::size_t>(row2) > Rows())) ||
            (type == 2 && factor == 0.0) || (type == 3 && row1 == row2)) {
            throw std::invalid_argument("Invalid row transformation. Row numbers start at 1.");
        }

        Matrix result = *this;
        auto& first = result.values_[row1 - 1];
        if (type == 1) {
            first.swap(result.values_[row2 - 1]);
        } else if (type == 2) {
            for (double& value : first) {
                value *= factor;
            }
        } else {
            const auto& second = values_[row2 - 1];
            for (std::size_t column = 0; column < Columns(); ++column) {
                first[column] += factor * second[column];
            }
        }
        return result;
    }

#if 0  // Original unfinished drafts, retained outside the build.
    Matrix LU_Decomposition() {
        Matrix L, U;
        //if(n != m) { printf("Error: Matrix is not square for LU decomposition.\n"); L.IS_legal = false; U.IS_legal = false; return pair<Matrix, Matrix>(L, U); }
        L.n = n; L.m = m;
        U.n = n; U.m = m;
        L.Matx.resize(n, vector<double>(m, 0));
        U = *this;
        for(int i = 0; i < n; i++ ) {
            L.Matx[i][i] = 1;
            int tot = U.Matx[i][0];
            for(int j = i + 1; j < n; j++ ) {
                L.Matx[j][i] = U.Matx[j][i] / tot;
                U.RowTransform(3, j, i, -L.Matx[j][i]);
        }

        return pair<Matrix, Matrix>(L, U);
    }
    Matrix Gauss() {
        Matrix Result;
        Result.n = n; Result.m = m;
        Result.Matx = Matx; Result.Matx_T = Matx_T;
        return Gauss.LU_Decomposition().second;
    }
    Matrix Inverse() {
        Matrix Result, X, Y, L, U;
        if(n != m) { printf("Error: Matrix is not square for inversion.\n"); Result.IS_legal = false; return Result; }
        pair<Matrix, Matrix> LU = LU_Decomposition();
        L = LU.first; U = LU.second;
        Matrix I = IdentityMatrix(n);

        return Result;
    }
    Matrix Cofactor() {
        if (n == 1 && m == 1) return *this[0][0];
        Matrix cofactor = *this;
        if(n != m) { printf("Error: Matrix is not square for determinant calculation.\n"); Result.IS_legal = false; return Result; }

        return Result;
    }
#endif

private:
    Matrix AddScaled(const Matrix& other, double factor) const {
        if (Rows() != other.Rows() || Columns() != other.Columns()) {
            throw std::invalid_argument("Addition and subtraction require matrices of the same size.");
        }
        Matrix result = *this;
        for (std::size_t row = 0; row < Rows(); ++row) {
            for (std::size_t column = 0; column < Columns(); ++column) {
                result.values_[row][column] += factor * other.values_[row][column];
            }
        }
        return result;
    }

    Values values_;
};

}  // namespace matrix_calculator

#endif
