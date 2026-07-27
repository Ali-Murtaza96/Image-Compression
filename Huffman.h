#ifndef HUFFMAN_H
#define HUFFMAN_H

#include <string>
#include <fstream>
#include <iostream>

using namespace std;

struct HuffNode {
    unsigned char symbol;
    int freq;
    HuffNode* left;
    HuffNode* right;
    bool isLeaf;

    HuffNode(unsigned char s, int f) : symbol(s), freq(f), left(nullptr), right(nullptr), isLeaf(true) {}
    HuffNode(int f, HuffNode* l, HuffNode* r) : symbol(0), freq(f), left(l), right(r), isLeaf(false) {}
    ~HuffNode() { delete left; delete right; }
};

class MinHeap {
private:
    HuffNode* data[256];
    int count;

    void heapifyUp(int index) {
        while (index > 0) {
            int parent = (index - 1) / 2;
            if (data[index]->freq < data[parent]->freq) {
                HuffNode* temp = data[index];
                data[index] = data[parent];
                data[parent] = temp;
                index = parent;
            } else break;
        }
    }

    void heapifyDown(int index) {
        while (2 * index + 1 < count) {
            int left = 2 * index + 1;
            int right = 2 * index + 2;
            int smallest = index;

            if (data[left]->freq < data[smallest]->freq) smallest = left;
            if (right < count && data[right]->freq < data[smallest]->freq) smallest = right;

            if (smallest != index) {
                HuffNode* temp = data[index];
                data[index] = data[smallest];
                data[smallest] = temp;
                index = smallest;
            } else break;
        }
    }

public:
    MinHeap() : count(0) {}
    void push(HuffNode* node) {
        data[count] = node;
        heapifyUp(count);
        count++;
    }
    HuffNode* pop() {
        if (count == 0) return nullptr;
        HuffNode* minNode = data[0];
        data[0] = data[count - 1];
        count--;
        heapifyDown(0);
        return minNode;
    }
    int size() const { return count; }
};

class NodeStack {
public:
    HuffNode* data[512];
    int topIdx;
    NodeStack() : topIdx(-1) {}
    void push(HuffNode* n) { data[++topIdx] = n; }
    HuffNode* pop() { return data[topIdx--]; }
    bool isEmpty() const { return topIdx == -1; }
};

struct CodeFrame {
    HuffNode* node;
    string code;
};

class CodeStack {
public:
    CodeFrame data[512];
    int topIdx;
    CodeStack() : topIdx(-1) {}
    void push(HuffNode* n, const string& c) {
        topIdx++;
        data[topIdx].node = n;
        data[topIdx].code = c;
    }
    CodeFrame pop() { return data[topIdx--]; }
    bool isEmpty() const { return topIdx == -1; }
};

class HuffmanCoder {
private:
    HuffNode* root;
    string codeTable[256];

    void buildCodes(HuffNode* rootNode) {
        for (int i = 0; i < 256; i++) codeTable[i] = "";
        if (!rootNode) return;

        if (rootNode->isLeaf) {
            codeTable[rootNode->symbol] = "0";
            return;
        }

        CodeStack stack;
        stack.push(rootNode, "");

        while (!stack.isEmpty()) {
            CodeFrame frame = stack.pop();
            HuffNode* node = frame.node;

            if (node->isLeaf) {
                codeTable[node->symbol] = frame.code;
            } else {
                if (node->right) stack.push(node->right, frame.code + "1");
                if (node->left) stack.push(node->left, frame.code + "0");
            }
        }
    }

    void serializeTree(HuffNode* node, ofstream& file) const {
        if (!node) return;
        NodeStack stack;
        stack.push(node);
        while (!stack.isEmpty()) {
            HuffNode* curr = stack.pop();
            if (curr->isLeaf) {
                file.put(1); file.put((char)curr->symbol);
            } else {
                file.put(0);
                if (curr->right) stack.push(curr->right);
                if (curr->left) stack.push(curr->left);
            }
        }
    }

    HuffNode* deserializeTree(ifstream& file) {
        char flag;
        if (!file.get(flag)) return nullptr;

        if (flag == 1) {
            char sym; file.get(sym);
            return new HuffNode((unsigned char)sym, 0);
        }

        HuffNode* rootNode = new HuffNode(0, nullptr, nullptr);
        NodeStack stack;
        stack.push(rootNode);

        while (!stack.isEmpty()) {
            HuffNode* curr = stack.data[stack.topIdx];

            if (!curr->left) {
                file.get(flag);
                if (flag == 1) {
                    char sym; file.get(sym);
                    curr->left = new HuffNode((unsigned char)sym, 0);
                } else {
                    curr->left = new HuffNode(0, nullptr, nullptr);
                    stack.push(curr->left);
                }
            } else if (!curr->right) {
                file.get(flag);
                if (flag == 1) {
                    char sym; file.get(sym);
                    curr->right = new HuffNode((unsigned char)sym, 0);
                } else {
                    curr->right = new HuffNode(0, nullptr, nullptr);
                    stack.push(curr->right);
                }
            } else {
                stack.pop();
            }
        }
        return rootNode;
    }

public:
    HuffmanCoder() : root(nullptr) {}
    ~HuffmanCoder() { delete root; }

    bool compress(const unsigned char* rawData, unsigned long long dataSize, const string& outFile) {
        if (dataSize == 0 || !rawData) return false;

        unsigned char* data = new unsigned char[dataSize];
        data[0] = rawData[0];
        for (unsigned long long i = 1; i < dataSize; i++) data[i] = rawData[i] - rawData[i - 1];

        int freq[256] = {0};
        for (unsigned long long i = 0; i < dataSize; i++) freq[data[i]]++;

        MinHeap pq;
        for (int i = 0; i < 256; i++) {
            if (freq[i] > 0) pq.push(new HuffNode((unsigned char)i, freq[i]));
        }

        if (pq.size() == 1) {
            root = pq.pop();
        } else {
            while (pq.size() > 1) {
                HuffNode* lo = pq.pop();
                HuffNode* hi = pq.pop();
                pq.push(new HuffNode(lo->freq + hi->freq, lo, hi));
            }
            root = pq.pop();
        }

        buildCodes(root);

        ofstream file(outFile, ios::binary);
        if (!file) {
            delete[] data;
            return false;
        }

        file.write(reinterpret_cast<const char*>(&dataSize), sizeof(unsigned long long));
        serializeTree(root, file);

        string bits = "";
        for (unsigned long long i = 0; i < dataSize; i++) bits += codeTable[data[i]];

        int padding = (8 - (int)(bits.size() % 8)) % 8;
        file.put((char)padding);

        for (size_t i = 0; i < bits.size(); i += 8) {
            string chunk = bits.substr(i, 8);
            while (chunk.size() < 8) chunk += "0";
            unsigned char byte = 0;
            for (int j = 0; j < 8; j++) if (chunk[j] == '1') byte |= (1 << (7 - j));
            file.put((char)byte);
        }

        delete[] data;
        return true;
    }

    bool decompress(const string& inFile, unsigned char*& outData, unsigned long long& outSize) {
        ifstream file(inFile, ios::binary);
        if (!file) return false;

        file.read(reinterpret_cast<char*>(&outSize), sizeof(unsigned long long));

        delete root; root = nullptr;
        root = deserializeTree(file);
        if (!root) return false;

        char padChar; file.get(padChar);
        int padding = (unsigned char)padChar;

        string bits = "";
        char byte;
        while (file.get(byte)) {
            for (int i = 7; i >= 0; i--) bits += ((byte >> i) & 1) ? '1' : '0';
        }

        if (padding > 0 && bits.size() >= (size_t)padding) bits.resize(bits.size() - padding);

        outData = new unsigned char[outSize];
        unsigned long long decodedCount = 0;

        if (root && root->isLeaf) {
            for(unsigned long long i = 0; i < outSize; i++) outData[i] = root->symbol;
            decodedCount = outSize;
        } else {
            HuffNode* cur = root;
            for (char bit : bits) {
                cur = (bit == '0') ? cur->left : cur->right;
                if (cur->isLeaf) {
                    outData[decodedCount++] = cur->symbol;
                    cur = root;
                    if (decodedCount >= outSize) break;
                }
            }
        }

        for (unsigned long long i = 1; i < outSize; i++) outData[i] = outData[i - 1] + outData[i];

        return (decodedCount == outSize);
    }

    long long compressedFileSize(const string& filename) const {
        ifstream f(filename, ios::binary | ios::ate);
        return f ? (long long)f.tellg() : -1LL;
    }
};
#endif