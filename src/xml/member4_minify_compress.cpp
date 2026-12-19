
#include "member4_minify_compress.hpp"
#include <cctype>
#include <cstdint>
#include <fstream>
#include <queue>
#include <sstream>
#include <vector>

namespace Member4 {

namespace {

// ---------- Shared Helpers ----------

std::string trimAndCollapseWhitespace(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    bool inSpace = false;
    for (char c : s) {
        if (std::isspace(static_cast<unsigned char>(c))) {
            if (!out.empty()) inSpace = true;
        } else {
            if (inSpace) {
                out.push_back(' ');
                inSpace = false;
            }
            out.push_back(c);
        }
    }
    return out;
}

// ---------- Huffman Structures (Built from scratch) ----------

struct HuffmanNode {
    unsigned char ch;
    uint64_t freq;
    HuffmanNode* left;
    HuffmanNode* right;

    HuffmanNode(unsigned char c, uint64_t f)
        : ch(c), freq(f), left(nullptr), right(nullptr) {}

    HuffmanNode(HuffmanNode* l, HuffmanNode* r)
        : ch(0), freq(l->freq + r->freq), left(l), right(r) {}
};

struct CompareNode {
    bool operator()(const HuffmanNode* a, const HuffmanNode* b) const {
        return a->freq > b->freq; // Min-Heap
    }
};

void freeTree(HuffmanNode* node) {
    if (!node) return;
    freeTree(node->left);
    freeTree(node->right);
    delete node;
}

void buildCodes(const HuffmanNode* node, const std::string& prefix, std::string codes[256]) {
    if (!node) return;
    if (!node->left && !node->right) {
        codes[node->ch] = prefix;
        return;
    }
    buildCodes(node->left, prefix + "0", codes);
    buildCodes(node->right, prefix + "1", codes);
}

// ---------- Bit-level I/O ----------

class BitWriter {
    std::ostream& out;
    unsigned char buffer = 0;
    int bitCount = 0;

public:
    explicit BitWriter(std::ostream& os) : out(os) {}

    void writeBit(int bit) {
        buffer = static_cast<unsigned char>((buffer << 1) | (bit & 1));
        bitCount++;
        if (bitCount == 8) {
            out.put(static_cast<char>(buffer));
            buffer = 0;
            bitCount = 0;
        }
    }

    void writeByte(unsigned char b) {
        for (int i = 7; i >= 0; --i) {
            writeBit((b >> i) & 1);
        }
    }

    void flush() {
        if (bitCount > 0) {
            buffer = static_cast<unsigned char>(buffer << (8 - bitCount));
            out.put(static_cast<char>(buffer));
            buffer = 0;
            bitCount = 0;
        }
    }
};

class BitReader {
    std::istream& in;
    unsigned char buffer = 0;
    int bitsLeft = 0;

public:
    explicit BitReader(std::istream& is) : in(is) {}

    int readBit() {
        if (bitsLeft == 0) {
            int c = in.get();
            if (c == EOF) return -1;
            buffer = static_cast<unsigned char>(c);
            bitsLeft = 8;
        }
        bitsLeft--;
        return (buffer >> bitsLeft) & 1;
    }

    int readByte() {
        int val = 0;
        for (int i = 0; i < 8; ++i) {
            int bit = readBit();
            if (bit == -1) return -1;
            val = (val << 1) | bit;
        }
        return val;
    }
};

// Preorder serialization: 1 + 8-bit leaf char | 0 + left + right
void writeTreeBits(const HuffmanNode* node, BitWriter& bw) {
    if (!node) return;
    if (!node->left && !node->right) {
        bw.writeBit(1);
        bw.writeByte(node->ch);
    } else {
        bw.writeBit(0);
        writeTreeBits(node->left, bw);
        writeTreeBits(node->right, bw);
    }
}

HuffmanNode* readTreeBits(BitReader& br) {
    int bit = br.readBit();
    if (bit == -1) return nullptr;
    if (bit == 1) {
        int b = br.readByte();
        if (b == -1) return nullptr;
        return new HuffmanNode(static_cast<unsigned char>(b), 0);
    }
    HuffmanNode* left = readTreeBits(br);
    if (!left) return nullptr;
    HuffmanNode* right = readTreeBits(br);
    if (!right) {
        freeTree(left);
        return nullptr;
    }
    return new HuffmanNode(left, right);
}

void writeUint64LE(std::ostream& out, uint64_t value) {
    for (int i = 0; i < 8; ++i) {
        out.put(static_cast<char>((value >> (8 * i)) & 0xFF));
    }
}

bool readUint64LE(std::istream& in, uint64_t& value) {
    value = 0;
    for (int i = 0; i < 8; ++i) {
        int c = in.get();
        if (c == EOF) return false;
        value |= (static_cast<uint64_t>(static_cast<unsigned char>(c)) << (8 * i));
    }
    return true;
}

} // anonymous namespace

// ---------- Minify Implementation ----------

std::string minifyXML(const std::string& xml) {
    std::string out;
    out.reserve(xml.size());
    size_t n = xml.size();
    size_t i = 0;

    while (i < n) {
        if (xml[i] == '<') {
            size_t tagEnd = xml.find('>', i);
            if (tagEnd == std::string::npos) {
                out += trimAndCollapseWhitespace(xml.substr(i));
                break;
            }
            bool inQuote = false;
            char quoteChar = '\0';
            bool pendingSpace = false;
            out.push_back('<');

            for (size_t j = i + 1; j < tagEnd; ++j) {
                char c = xml[j];
                if (inQuote) {
                    out.push_back(c);
                    if (c == quoteChar) inQuote = false;
                } else if (c == '"' || c == '\'') {
                    if (pendingSpace) {
                        out.push_back(' ');
                        pendingSpace = false;
                    }
                    inQuote = true;
                    quoteChar = c;
                    out.push_back(c);
                } else if (std::isspace(static_cast<unsigned char>(c))) {
                    if (!out.empty() && out.back() != '<') {
                        pendingSpace = true;
                    }
                } else {
                    if (pendingSpace && c != '/' && c != '=') {
                        out.push_back(' ');
                    }
                    pendingSpace = false;
                    out.push_back(c);
                }
            }
            out.push_back('>');
            i = tagEnd + 1;
        } else {
            size_t nextTag = xml.find('<', i);
            std::string text = (nextTag == std::string::npos)
                ? xml.substr(i)
                : xml.substr(i, nextTag - i);
            std::string cleanText = trimAndCollapseWhitespace(text);
            if (!cleanText.empty()) {
                out += cleanText;
            }
            if (nextTag == std::string::npos) break;
            i = nextTag;
        }
    }
    return out;
}

bool minifyFile(const std::string& inputPath, const std::string& outputPath) {
    std::ifstream in(inputPath, std::ios::binary);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    std::string minified = minifyXML(ss.str());

    std::ofstream out(outputPath, std::ios::binary);
    if (!out.is_open()) return false;
    out.write(minified.data(), static_cast<std::streamsize>(minified.size()));
    return out.good();
}

// ---------- Compress & Decompress Implementation ----------

bool compressFile(const std::string& inputPath, const std::string& outputPath) {
    std::ifstream in(inputPath, std::ios::binary);
    if (!in.is_open()) return false;

    std::ostringstream ss;
    ss << in.rdbuf();
    std::string data = ss.str();

    std::ofstream out(outputPath, std::ios::binary);
    if (!out.is_open()) return false;

    const char magic[4] = {'H', 'U', 'F', '1'};
    out.write(magic, 4);
    uint64_t originalSize = static_cast<uint64_t>(data.size());
    writeUint64LE(out, originalSize);

    // Handle empty file safely
    if (originalSize == 0) {
        return out.good();
    }

    // Step 1: Frequency array (allowed data structure)
    uint64_t freq[256] = {0};
    for (char c : data) {
        freq[static_cast<unsigned char>(c)]++;
    }

    // Step 2: Build Huffman Tree using Min-Heap (priority_queue)
    std::priority_queue<HuffmanNode*, std::vector<HuffmanNode*>, CompareNode> pq;
    for (int b = 0; b < 256; ++b) {
        if (freq[b] > 0) {
            pq.push(new HuffmanNode(static_cast<unsigned char>(b), freq[b]));
        }
    }

    while (pq.size() > 1) {
        HuffmanNode* left = pq.top(); pq.pop();
        HuffmanNode* right = pq.top(); pq.pop();
        pq.push(new HuffmanNode(left, right));
    }

    HuffmanNode* root = pq.top();

    // Step 3: Build prefix codes
    std::string codes[256];
    if (!root->left && !root->right) {
        codes[root->ch] = "0"; // Single unique character edge case
    } else {
        buildCodes(root, "", codes);
    }

    // Step 4: Write tree header + encoded payload bits
    BitWriter bw(out);
    writeTreeBits(root, bw);
    for (char c : data) {
        const std::string& code = codes[static_cast<unsigned char>(c)];
        for (char bitChar : code) {
            bw.writeBit(bitChar == '1' ? 1 : 0);
        }
    }
    bw.flush();

    freeTree(root);
    return out.good();
}

bool decompressFile(const std::string& inputPath, const std::string& outputPath) {
    std::ifstream in(inputPath, std::ios::binary);
    if (!in.is_open()) return false;

    char magic[4];
    in.read(magic, 4);
    if (in.gcount() != 4 || magic[0] != 'H' || magic[1] != 'U' || magic[2] != 'F' || magic[3] != '1') {
        return false; // Not a valid .comp file
    }

    uint64_t originalSize = 0;
    if (!readUint64LE(in, originalSize)) return false;

    std::ofstream out(outputPath, std::ios::binary);
    if (!out.is_open()) return false;

    if (originalSize == 0) {
        return out.good();
    }

    BitReader br(in);
    HuffmanNode* root = readTreeBits(br);
    if (!root) return false;

    // Single unique character edge case
    if (!root->left && !root->right) {
        for (uint64_t i = 0; i < originalSize; ++i) {
            out.put(static_cast<char>(root->ch));
        }
        freeTree(root);
        return out.good();
    }

    uint64_t written = 0;
    while (written < originalSize) {
        HuffmanNode* curr = root;
        while (curr->left || curr->right) {
            int bit = br.readBit();
            if (bit == -1) {
                freeTree(root);
                return false; // Truncated/corrupted stream
            }
            curr = (bit == 0) ? curr->left : curr->right;
            if (!curr) {
                freeTree(root);
                return false;
            }
        }
        out.put(static_cast<char>(curr->ch));
        written++;
    }

    freeTree(root);
    return out.good();
}

}
