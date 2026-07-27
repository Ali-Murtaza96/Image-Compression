#ifndef IMAGE_H
#define IMAGE_H

#include "Matrix.h"
#include <string>
#include <fstream>
#include <iostream>

using namespace std;

static int intSqrt(int n) {
    if (n < 0) return 0;
    int res = 0;
    int bit = 1 << 30;
    while (bit > n) bit >>= 2;
    while (bit != 0) {
        if (n >= res + bit) {
            n -= res + bit;
            res = (res >> 1) + bit;
        } else {
            res >>= 1;
        }
        bit >>= 2;
    }
    return res;
}

struct Pixel {
    unsigned char r, g, b;

    Pixel() : r(0), g(0), b(0) {}
    Pixel(unsigned char r, unsigned char g, unsigned char b) : r(r), g(g), b(b) {}

    Pixel operator+(const Pixel& o) const {
        int nr = r + o.r;
        int ng = g + o.g;
        int nb = b + o.b;
        return { (unsigned char)(nr > 255 ? 255 : nr),
                (unsigned char)(ng > 255 ? 255 : ng),
                (unsigned char)(nb > 255 ? 255 : nb) };
    }

    Pixel operator-(const Pixel& o) const {
        int nr = r - o.r;
        int ng = g - o.g;
        int nb = b - o.b;
        return { (unsigned char)(nr < 0 ? 0 : nr),
                (unsigned char)(ng < 0 ? 0 : ng),
                (unsigned char)(nb < 0 ? 0 : nb) };
    }

    Pixel operator*(double s) const {
        int nr = (int)(r * s);
        int ng = (int)(g * s);
        int nb = (int)(b * s);
        if (nr > 255) nr = 255; if (nr < 0) nr = 0;
        if (ng > 255) ng = 255; if (ng < 0) ng = 0;
        if (nb > 255) nb = 255; if (nb < 0) nb = 0;
        return { (unsigned char)nr, (unsigned char)ng, (unsigned char)nb };
    }

    Pixel operator*(const Pixel& o) const {
        return { (unsigned char)((r * o.r) / 255),
                (unsigned char)((g * o.g) / 255),
                (unsigned char)((b * o.b) / 255) };
    }

    bool operator==(const Pixel& o) const { return r == o.r && g == o.g && b == o.b; }
    bool operator!=(const Pixel& o) const { return !(*this == o); }
};

class Image {
private:
    Matrix<Pixel> pixels;
    int width, height;

    static unsigned char clamp(int v) {
        if (v < 0) return 0;
        if (v > 255) return 255;
        return (unsigned char)v;
    }

public:
    Image() : pixels(0, 0), width(0), height(0) {}
    Image(int w, int h) : pixels(h, w), width(w), height(h) {}

    bool load(const string& filename);
    bool save(const string& filename) const;

    Pixel getPixel(int x, int y) const { return pixels(y, x); }
    void setPixel(int x, int y, Pixel p) { pixels(y, x) = p; }

    int getWidth() const { return width; }
    int getHeight() const { return height; }
    long long sizeInBytes() const { return (long long)width * height * 3; }

    Image toGrayscale() const {
        Image result(width, height);
        for (int y = 0; y < height; y++) {
            for (int x = 0; x < width; x++) {
                Pixel p = getPixel(x, y);
                unsigned char gray = (unsigned char)(0.299 * p.r + 0.587 * p.g + 0.114 * p.b);
                result.setPixel(x, y, { gray, gray, gray });
            }
        }
        return result;
    }

    Image adjustBrightness(int delta) const {
        Image result(width, height);
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++) {
                Pixel p = getPixel(x, y);
                result.setPixel(x, y, { clamp(p.r + delta), clamp(p.g + delta), clamp(p.b + delta) });
            }
        return result;
    }

    Image adjustContrast(double factor) const {
        Image result(width, height);
        for (int y = 0; y < height; y++)
            for (int x = 0; x < width; x++) {
                Pixel p = getPixel(x, y);
                result.setPixel(x, y, { clamp((int)(128 + factor * (p.r - 128))),
                                       clamp((int)(128 + factor * (p.g - 128))),
                                       clamp((int)(128 + factor * (p.b - 128))) });
            }
        return result;
    }

    Image edgeDetection() const {
        int Gx[3][3] = { {-1, 0, 1}, {-2, 0, 2}, {-1, 0, 1} };
        int Gy[3][3] = { {-1, -2, -1}, {0, 0, 0}, {1, 2, 1} };
        Image result(width, height);

        for (int y = 1; y < height - 1; y++) {
            for (int x = 1; x < width - 1; x++) {
                int gxR = 0, gyR = 0, gxG = 0, gyG = 0, gxB = 0, gyB = 0;
                for (int ky = -1; ky <= 1; ky++) {
                    for (int kx = -1; kx <= 1; kx++) {
                        Pixel p = getPixel(x + kx, y + ky);
                        gxR += Gx[ky + 1][kx + 1] * p.r; gyR += Gy[ky + 1][kx + 1] * p.r;
                        gxG += Gx[ky + 1][kx + 1] * p.g; gyG += Gy[ky + 1][kx + 1] * p.g;
                        gxB += Gx[ky + 1][kx + 1] * p.b; gyB += Gy[ky + 1][kx + 1] * p.b;
                    }
                }
                result.setPixel(x, y, { clamp(intSqrt(gxR * gxR + gyR * gyR)),
                                       clamp(intSqrt(gxG * gxG + gyG * gyG)),
                                       clamp(intSqrt(gxB * gxB + gyB * gyB)) });
            }
        }
        return result;
    }

    Image sharpen() const {
        int kernel[3][3] = { {0, -1, 0}, {-1, 5, -1}, {0, -1, 0} };
        Image result(width, height);
        for (int y = 1; y < height - 1; y++) {
            for (int x = 1; x < width - 1; x++) {
                int r = 0, g = 0, b = 0;
                for (int ky = -1; ky <= 1; ky++) {
                    for (int kx = -1; kx <= 1; kx++) {
                        Pixel p = getPixel(x + kx, y + ky);
                        r += kernel[ky + 1][kx + 1] * p.r;
                        g += kernel[ky + 1][kx + 1] * p.g;
                        b += kernel[ky + 1][kx + 1] * p.b;
                    }
                }
                result.setPixel(x, y, { clamp(r), clamp(g), clamp(b) });
            }
        }
        return result;
    }

    Image scale(double scaleX, double scaleY) const {
        int newW = (int)(width * scaleX);
        int newH = (int)(height * scaleY);
        Image result(newW, newH);
        for (int y = 0; y < newH; y++) {
            for (int x = 0; x < newW; x++) {
                int srcX = (int)(x / scaleX);
                int srcY = (int)(y / scaleY);
                if (srcX >= width) srcX = width - 1;
                if (srcY >= height) srcY = height - 1;
                result.setPixel(x, y, getPixel(srcX, srcY));
            }
        }
        return result;
    }

    Image cropToAspectRatio(double targetRatio) const {
        int newW = width;
        int newH = height;
        double currentRatio = (double)width / height;

        if (currentRatio > targetRatio) {
            newW = (int)(height * targetRatio);
        } else if (currentRatio < targetRatio) {
            newH = (int)(width / targetRatio);
        }

        if (newW <= 0) newW = 1;
        if (newH <= 0) newH = 1;

        int offsetX = (width - newW) / 2;
        int offsetY = (height - newH) / 2;

        Image result(newW, newH);
        for (int y = 0; y < newH; y++) {
            for (int x = 0; x < newW; x++) {
                result.setPixel(x, y, getPixel(x + offsetX, y + offsetY));
            }
        }
        return result;
    }
};

inline bool Image::load(const string& filename) {
    ifstream file(filename, ios::binary);
    if (!file) return false;
    string magic; file >> magic;
    if (magic != "P6") return false;
    string line; getline(file, line);
    while (file.peek() == '#') getline(file, line);
    int maxVal; file >> width >> height >> maxVal; file.get();
    pixels = Matrix<Pixel>(height, width);
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            unsigned char buf[3];
            file.read(reinterpret_cast<char*>(buf), 3);
            pixels(y, x) = { buf[0], buf[1], buf[2] };
        }
    return true;
}

inline bool Image::save(const string& filename) const {
    ofstream file(filename, ios::binary);
    if (!file) return false;
    file << "P6\n" << width << " " << height << "\n255\n";
    for (int y = 0; y < height; y++)
        for (int x = 0; x < width; x++) {
            Pixel p = pixels(y, x);
            file.put(p.r); file.put(p.g); file.put(p.b);
        }
    return true;
}
#endif