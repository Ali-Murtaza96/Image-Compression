#ifndef PIPELINE_H
#define PIPELINE_H

#include "Image.h"
#include "Huffman.h"
#include <iostream>
#include <iomanip>
#include <sstream>

using namespace std;

class ImagePipeline {
private:
    Image original;
    Image processed;
    Image reconstructed;
    HuffmanCoder coder;
    string compressedFilePath;
    long long processedSize = 0;
    long long compressedSize = 0;

public:
    bool loadImage(const string& filename) { return original.load(filename); }

    void applyProcessing(bool doGray, bool doBright, int brightDelta, bool doContrast, double contFactor, bool doEdge, bool doSharpen, bool doScale, double scaleX, double scaleY, bool doAspectCrop, double aspectTarget) {
        processed = original;
        if (doGray) processed = processed.toGrayscale();
        if (doBright) processed = processed.adjustBrightness(brightDelta);
        if (doContrast) processed = processed.adjustContrast(contFactor);
        if (doEdge) processed = processed.edgeDetection();
        if (doSharpen) processed = processed.sharpen();
        if (doScale) processed = processed.scale(scaleX, scaleY);
        if (doAspectCrop) processed = processed.cropToAspectRatio(aspectTarget);

        processedSize = processed.sizeInBytes();
    }

    void saveProcessed(const string& filename) { processed.save(filename); }

    bool compress(const string& outFile) {
        compressedFilePath = outFile;
        int w = processed.getWidth(), h = processed.getHeight();
        unsigned long long size = (unsigned long long)w * h * 3;
        unsigned char* raw = new unsigned char[size];

        size_t idx = 0;
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                Pixel p = processed.getPixel(x, y);
                raw[idx++] = p.r;
                raw[idx++] = p.g;
                raw[idx++] = p.b;
            }
        }

        bool result = coder.compress(raw, size, outFile);
        delete[] raw;

        if (result) {
            compressedSize = coder.compressedFileSize(outFile);
        }

        return result;
    }

    double getCompressionRatio() const {
        if (processedSize == 0) return 0.0;
        return 100.0 * (1.0 - (double)compressedSize / processedSize);
    }

    bool decompress() {
        unsigned char* raw = nullptr;
        unsigned long long size = 0;

        if (!coder.decompress(compressedFilePath, raw, size)) return false;

        int w = processed.getWidth(), h = processed.getHeight();
        reconstructed = Image(w, h);
        size_t idx = 0;
        for (int y = 0; y < h; y++) {
            for (int x = 0; x < w; x++) {
                reconstructed.setPixel(x, y, { raw[idx], raw[idx + 1], raw[idx + 2] });
                idx += 3;
            }
        }

        delete[] raw;

        for (int y = 0; y < h; y++)
            for (int x = 0; x < w; x++)
                if (processed.getPixel(x, y) != reconstructed.getPixel(x, y)) return false;

        return true;
    }

    void saveReconstructed(const string& filename) { reconstructed.save(filename); }
};
#endif