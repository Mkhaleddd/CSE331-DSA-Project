#pragma once

#include <string>
#include <vector>

namespace gui {

struct PostMatch {
    std::string userId;
    std::string userName;
    std::string body;
    std::vector<std::string> topics;
};

// Formats valid XML with clean indentation.
std::string formatXml(const std::string& xml, int indentSize = 4);

// Removes unnecessary whitespace between XML tags.
std::string minifyXml(const std::string& xml);

// Lossless dictionary-based XML compression and decompression.
std::string compressXml(const std::string& xml);
std::string decompressXml(const std::string& compressed);

// Search posts by keyword in body (case-insensitive) or by topic (case-insensitive).
std::vector<PostMatch> searchPostsByWord(const std::string& xml, const std::string& word);
std::vector<PostMatch> searchPostsByTopic(const std::string& xml, const std::string& topic);

} // namespace gui
