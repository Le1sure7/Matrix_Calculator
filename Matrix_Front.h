#ifndef MATRIX_CALCULATOR_FRONT_H
#define MATRIX_CALCULATOR_FRONT_H

#include "Matrix.h"
#include "resource.h"

#include <windows.h>
#include <cstdlib>

namespace matrix_calculator {

class Frontend {
public:
    static int Run(HINSTANCE instance, int show) {
        Frontend app;
        WNDCLASSEXA window_class{};
        window_class.cbSize = sizeof(window_class);
        window_class.lpfnWndProc = WindowProc;
        window_class.hInstance = instance;
        window_class.hIcon = LoadIconA(instance, MAKEINTRESOURCEA(IDI_MATRIX));
        window_class.hIconSm = static_cast<HICON>(LoadImageA(
            instance, MAKEINTRESOURCEA(IDI_MATRIX), IMAGE_ICON,
            GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED));
        window_class.hCursor = LoadCursor(nullptr, IDC_ARROW);
        window_class.hbrBackground = GetSysColorBrush(COLOR_BTNFACE);
        window_class.lpszClassName = "MatrixCalculatorWindow";
        if (!RegisterClassExA(&window_class) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
            return EXIT_FAILURE;
        }

        HWND window = CreateWindowExA(0, window_class.lpszClassName, "Matrix Calculator",
                                     WS_OVERLAPPEDWINDOW, CW_USEDEFAULT, CW_USEDEFAULT,
                                     820, 560, nullptr, nullptr, instance, &app);
        if (!window) {
            return EXIT_FAILURE;
        }
        ShowWindow(window, show);

        MSG message{};
        int status;
        while ((status = GetMessageA(&message, nullptr, 0, 0)) > 0) {
            if (!IsDialogMessageA(window, &message)) {
                TranslateMessage(&message);
                DispatchMessageA(&message);
            }
        }
        return status == 0 ? static_cast<int>(message.wParam) : EXIT_FAILURE;
    }

private:
    enum ControlId {
        AddButton = 101, CalculateButton, OperationList, MatrixAList, MatrixInput,
        MatrixBList, FirstRowInput, SecondRowInput, ValueInput, MatrixOutput, StatusLabel
    };
    enum Operation { Transpose, Add, Subtract, Multiply, Scale, Power, SwapRows, ScaleRow, AddRows };

    static LRESULT CALLBACK WindowProc(HWND window, UINT message, WPARAM wparam, LPARAM lparam) {
        if (message == WM_NCCREATE) {
            const auto* create = reinterpret_cast<const CREATESTRUCTA*>(lparam);
            auto* app = static_cast<Frontend*>(create->lpCreateParams);
            app->window_ = window;
            SetWindowLongPtrA(window, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(app));
        }
        auto* app = reinterpret_cast<Frontend*>(GetWindowLongPtrA(window, GWLP_USERDATA));
        if (!app) {
            return DefWindowProcA(window, message, wparam, lparam);
        }

        switch (message) {
            case WM_CREATE: {
                app->CreateControls();
                RECT client{};
                GetClientRect(window, &client);
                app->Layout(client.right, client.bottom);
                return 0;
            }
            case WM_GETMINMAXINFO: {
                auto* limits = reinterpret_cast<MINMAXINFO*>(lparam);
                limits->ptMinTrackSize = {740, 480};
                return 0;
            }
            case WM_SIZE:
                if (wparam != SIZE_MINIMIZED) {
                    app->Layout(LOWORD(lparam), HIWORD(lparam));
                }
                return 0;
            case WM_COMMAND:
                app->OnCommand(LOWORD(wparam), HIWORD(wparam));
                return 0;
            case WM_DESTROY:
                PostQuitMessage(0);
                return 0;
            default:
                return DefWindowProcA(window, message, wparam, lparam);
        }
    }

    HWND Control(const char* type, const char* text, DWORD style = 0, int id = -1, DWORD border = 0) {
        HWND control = CreateWindowExA(border, type, text, WS_CHILD | WS_VISIBLE | style,
                                        0, 0, 0, 0, window_, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)),
                                        nullptr, nullptr);
        SendMessageA(control, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(DEFAULT_GUI_FONT)), FALSE);
        return control;
    }

    void CreateControls() {
        const DWORD dropdown = WS_TABSTOP | WS_VSCROLL | CBS_DROPDOWNLIST;
        const DWORD multiline = WS_TABSTOP | WS_VSCROLL | WS_HSCROLL | ES_MULTILINE | ES_AUTOVSCROLL | ES_AUTOHSCROLL;

        input_label_ = Control("STATIC", "Matrix input");
        input_hint_ = Control("STATIC", "One row per line. Separate elements with spaces or commas.");
        input_ = Control("EDIT", "", multiline | ES_WANTRETURN, MatrixInput, WS_EX_CLIENTEDGE);
        add_ = Control("BUTTON", "Add matrix", WS_TABSTOP | BS_PUSHBUTTON, AddButton);

        operation_label_ = Control("STATIC", "Operation");
        operation_ = Control("COMBOBOX", "", dropdown, OperationList);
        for (const char* name : {"Transpose", "Add (A + B)", "Subtract (A - B)", "Multiply (A x B)",
                                 "Multiply by a scalar", "Raise to a power", "Swap rows", "Scale a row",
                                 "Add a multiple of one row to another"}) {
            SendMessageA(operation_, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(name));
        }
        SendMessageA(operation_, CB_SETCURSEL, Transpose, 0);

        left_label_ = Control("STATIC", "Matrix A");
        left_ = Control("COMBOBOX", "", dropdown, MatrixAList);
        right_label_ = Control("STATIC", "Matrix B");
        right_ = Control("COMBOBOX", "", dropdown, MatrixBList);
        first_row_label_ = Control("STATIC", "Row 1");
        first_row_ = Control("EDIT", "1", WS_TABSTOP | ES_AUTOHSCROLL, FirstRowInput, WS_EX_CLIENTEDGE);
        second_row_label_ = Control("STATIC", "Row 2");
        second_row_ = Control("EDIT", "2", WS_TABSTOP | ES_AUTOHSCROLL, SecondRowInput, WS_EX_CLIENTEDGE);
        value_label_ = Control("STATIC", "Factor");
        value_ = Control("EDIT", "", WS_TABSTOP | ES_AUTOHSCROLL, ValueInput, WS_EX_CLIENTEDGE);
        calculate_ = Control("BUTTON", "Calculate", WS_TABSTOP | BS_PUSHBUTTON, CalculateButton);

        output_label_ = Control("STATIC", "Selected matrix");
        output_ = Control("EDIT", "", multiline | ES_READONLY, MatrixOutput, WS_EX_CLIENTEDGE);
        SendMessageA(output_, WM_SETFONT, reinterpret_cast<WPARAM>(GetStockObject(ANSI_FIXED_FONT)), FALSE);
        status_ = Control("STATIC", "", 0, StatusLabel);
        UpdateFields();
        EnableWindow(calculate_, FALSE);
        SetFocus(input_);
    }

    void Layout(int width, int height) const {
        constexpr int margin = 18;
        constexpr int gap = 26;
        const int column = (width - 2 * margin - gap) / 2;
        const int operation_x = margin;
        const int input_x = operation_x + column + gap;
        constexpr int label_width = 76;
        const int field_x = operation_x + label_width;
        const int field_width = column - label_width;
        const int row2_x = field_x + field_width / 2;

        MoveWindow(operation_label_, operation_x, 24, label_width, 20, TRUE);
        MoveWindow(operation_, field_x, 20, field_width, 220, TRUE);
        MoveWindow(left_label_, operation_x, 65, label_width, 20, TRUE);
        MoveWindow(left_, field_x, 61, field_width, 200, TRUE);
        MoveWindow(right_label_, operation_x, 106, label_width, 20, TRUE);
        MoveWindow(right_, field_x, 102, field_width, 200, TRUE);
        MoveWindow(first_row_label_, operation_x, 106, label_width, 20, TRUE);
        MoveWindow(first_row_, field_x, 102, 52, 24, TRUE);
        MoveWindow(second_row_label_, row2_x, 106, 48, 20, TRUE);
        MoveWindow(second_row_, row2_x + 52, 102, 52, 24, TRUE);
        MoveWindow(value_label_, operation_x, 147, label_width, 20, TRUE);
        MoveWindow(value_, field_x, 143, field_width, 24, TRUE);
        MoveWindow(calculate_, field_x, 204, 110, 28, TRUE);

        MoveWindow(input_label_, input_x, 18, column, 20, TRUE);
        MoveWindow(input_hint_, input_x, 39, column, 32, TRUE);
        MoveWindow(input_, input_x, 70, column, 122, TRUE);
        MoveWindow(add_, input_x, 204, 110, 28, TRUE);

        MoveWindow(output_label_, margin, 254, width - 2 * margin, 20, TRUE);
        MoveWindow(output_, margin, 278, width - 2 * margin, height - 330, TRUE);
        MoveWindow(status_, margin, height - 44, width - 2 * margin, 32, TRUE);
    }

    void UpdateFields() const {
        const LRESULT operation = SendMessageA(operation_, CB_GETCURSEL, 0, 0);
        const bool binary = operation == Add || operation == Subtract || operation == Multiply;
        const bool rows = operation == SwapRows || operation == ScaleRow || operation == AddRows;
        const bool two_rows = operation == SwapRows || operation == AddRows;
        const bool value = operation == Scale || operation == Power || operation == ScaleRow || operation == AddRows;
        ShowWindow(right_label_, binary ? SW_SHOW : SW_HIDE);
        ShowWindow(right_, binary ? SW_SHOW : SW_HIDE);
        ShowWindow(first_row_label_, rows ? SW_SHOW : SW_HIDE);
        ShowWindow(first_row_, rows ? SW_SHOW : SW_HIDE);
        ShowWindow(second_row_label_, two_rows ? SW_SHOW : SW_HIDE);
        ShowWindow(second_row_, two_rows ? SW_SHOW : SW_HIDE);
        ShowWindow(value_label_, value ? SW_SHOW : SW_HIDE);
        ShowWindow(value_, value ? SW_SHOW : SW_HIDE);
        SetWindowTextA(value_label_, operation == Power ? "Exponent" : "Factor");
    }

    void OnCommand(int id, int notification) {
        if (id == OperationList && notification == CBN_SELCHANGE) {
            UpdateFields();
            SetWindowTextA(status_, "");
        } else if (id == MatrixAList && notification == CBN_SELCHANGE) {
            ShowMatrix();
            SetWindowTextA(status_, "");
        } else if ((id == AddButton || id == CalculateButton) && notification == BN_CLICKED) {
            try {
                if (id == AddButton) {
                    std::istringstream input(ReadText(input_));
                    Store(Matrix::Read(input));
                    SetWindowTextA(status_, "Matrix added.");
                } else {
                    Store(Calculate());
                    SetWindowTextA(status_, "Result added to the matrix list.");
                }
            } catch (const std::invalid_argument& error) {
                SetWindowTextA(status_, error.what());
            }
        }
    }

    static std::string ReadText(HWND control) {
        const int length = GetWindowTextLengthA(control);
        std::string text(length + 1, '\0');
        text.resize(GetWindowTextA(control, text.data(), length + 1));
        return text;
    }

    const Matrix& SelectedMatrix(HWND control) const {
        const LRESULT selection = SendMessageA(control, CB_GETCURSEL, 0, 0);
        if (selection == CB_ERR) {
            throw std::invalid_argument("Choose a matrix first.");
        }
        return matrices_[selection];
    }

    Matrix Calculate() const {
        const Matrix& left = SelectedMatrix(left_);
        const auto factor = [this] { return ParseNumber<double>(ReadText(value_), "Enter a valid factor."); };
        const auto row = [](HWND field) { return ParseNumber<int>(ReadText(field), "Enter a whole row number."); };
        switch (SendMessageA(operation_, CB_GETCURSEL, 0, 0)) {
            case Transpose: return left.Trans();
            case Add: return left + SelectedMatrix(right_);
            case Subtract: return left - SelectedMatrix(right_);
            case Multiply: return left * SelectedMatrix(right_);
            case Scale: return left * factor();
            case Power: return left ^ ParseNumber<int>(ReadText(value_), "Enter a non-negative integer exponent.");
            case SwapRows: return left.RowTransform(1, row(first_row_), row(second_row_));
            case ScaleRow: return left.RowTransform(2, row(first_row_), 0, factor());
            case AddRows: return left.RowTransform(3, row(first_row_), row(second_row_), factor());
            default: throw std::invalid_argument("Choose an operation.");
        }
    }

    void Store(Matrix matrix) {
        matrices_.push_back(std::move(matrix));
        const Matrix& stored = matrices_.back();
        const std::string label = "#" + std::to_string(matrices_.size()) + "  (" +
                                  std::to_string(stored.Rows()) + " x " + std::to_string(stored.Columns()) + ")";
        for (HWND control : {left_, right_}) {
            SendMessageA(control, CB_ADDSTRING, 0, reinterpret_cast<LPARAM>(label.c_str()));
        }
        SendMessageA(left_, CB_SETCURSEL, matrices_.size() - 1, 0);
        if (matrices_.size() == 1) {
            SendMessageA(right_, CB_SETCURSEL, 0, 0);
        }
        EnableWindow(calculate_, TRUE);
        ShowMatrix();
    }

    void ShowMatrix() const {
        const auto index = SendMessageA(left_, CB_GETCURSEL, 0, 0);
        if (index == CB_ERR) {
            return;
        }
        const Matrix& matrix = matrices_[index];
        std::ostringstream output;
        output << "Matrix #" << index + 1 << " (" << matrix.Rows() << " x " << matrix.Columns() << ")\n\n";
        matrix.Print(output);
        std::string text;
        for (char character : output.str()) {
            if (character == '\n') {
                text.push_back('\r');
            }
            text.push_back(character);
        }
        SetWindowTextA(output_, text.c_str());
    }

    HWND window_ = nullptr;
    HWND input_label_{}, input_hint_{}, input_{}, add_{};
    HWND operation_label_{}, operation_{}, left_label_{}, left_{}, right_label_{}, right_{};
    HWND first_row_label_{}, first_row_{}, second_row_label_{}, second_row_{}, value_label_{}, value_{}, calculate_{};
    HWND output_label_{}, output_{}, status_{};
    std::vector<Matrix> matrices_;
};

}  // namespace matrix_calculator

#endif
