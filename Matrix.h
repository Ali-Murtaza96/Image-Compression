#ifndef MATRIX_H
#define MATRIX_H

#include <iostream>
#include <cstdlib>

using namespace std;

template <typename T>
class Matrix {
protected:
    int rows;
    int cols;
    T* data;

public:
    Matrix(int r, int c) : rows(r), cols(c) {
        data = new T[r * c]();
    }

    Matrix() : rows(0), cols(0), data(nullptr) {}

    Matrix(const Matrix<T>& other) : rows(other.rows), cols(other.cols) {
        if (rows * cols > 0) {
            data = new T[rows * cols];
            for (int i = 0; i < rows * cols; i++) data[i] = other.data[i];
        } else data = nullptr;
    }

    Matrix<T>& operator=(const Matrix<T>& other) {
        if (this == &other) return *this;
        delete[] data;
        rows = other.rows;
        cols = other.cols;
        if (rows * cols > 0) {
            data = new T[rows * cols];
            for (int i = 0; i < rows * cols; i++) data[i] = other.data[i];
        } else data = nullptr;
        return *this;
    }

    ~Matrix() { delete[] data; }

    int getRows() const { return rows; }
    int getCols() const { return cols; }

    T& operator()(int i, int j) {
        if (i < 0 || i >= rows || j < 0 || j >= cols) {
            cerr << "Matrix: index out of range\n"; exit(1);
        }
        return data[i * cols + j];
    }

    const T& operator()(int i, int j) const {
        if (i < 0 || i >= rows || j < 0 || j >= cols) {
            cerr << "Matrix: index out of range\n"; exit(1);
        }
        return data[i * cols + j];
    }

    Matrix<T> operator+(const Matrix<T>& other) const {
        if (rows != other.rows || cols != other.cols) { cerr << "Dimension mismatch\n"; exit(1); }
        Matrix<T> result(rows, cols);
        for (int i = 0; i < rows * cols; i++) result.data[i] = data[i] + other.data[i];
        return result;
    }

    Matrix<T> operator-(const Matrix<T>& other) const {
        if (rows != other.rows || cols != other.cols) { cerr << "Dimension mismatch\n"; exit(1); }
        Matrix<T> result(rows, cols);
        for (int i = 0; i < rows * cols; i++) result.data[i] = data[i] - other.data[i];
        return result;
    }

    Matrix<T> operator*(T scalar) const {
        Matrix<T> result(rows, cols);
        for (int i = 0; i < rows * cols; i++) result.data[i] = data[i] * scalar;
        return result;
    }

    Matrix<T> operator*(const Matrix<T>& other) const {
        if (cols != other.rows) { cerr << "Inner dimensions must match\n"; exit(1); }
        Matrix<T> result(rows, other.cols);
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < other.cols; j++)
                for (int k = 0; k < cols; k++)
                    result(i, j) = result(i, j) + (*this)(i, k) * other(k, j);
        return result;
    }

    Matrix<T> transpose() const {
        Matrix<T> result(cols, rows);
        for (int i = 0; i < rows; i++)
            for (int j = 0; j < cols; j++)
                result(j, i) = (*this)(i, j);
        return result;
    }

    long long sizeInBytes() const { return (long long)rows * cols * sizeof(T); }
};
#endif