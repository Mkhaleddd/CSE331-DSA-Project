
#pragma once
#include <string>

namespace Member4 {

// L1: Minify XML (removes indentation/extra whitespace, preserves text words)
std::string minifyXML(const std::string& xml);
bool minifyFile(const std::string& inputPath, const std::string& outputPath);

// L1: Lossless Huffman Compression & Decompression (binary .comp format)
bool compressFile(const std::string& inputPath, const std::string& outputPath);
bool decompressFile(const std::string& inputPath, const std::string& outputPath);

}
