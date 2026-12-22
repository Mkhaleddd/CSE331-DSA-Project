#include "xml_helpers.h"
#include "../xml/xml_checker.h"

#include <algorithm>
#include <cctype>
#include <stdexcept>
#include <unordered_map>

namespace gui {

namespace {

bool isAllWhitespace(const std::string& s) {
    for (unsigned char c : s) {
        if (!std::isspace(c)) return false;
    }
    return true;
}

std::string trim(const std::string& s) {
    size_t start = 0;
    while (start < s.size() && std::isspace(static_cast<unsigned char>(s[start]))) {
        ++start;
    }
    size_t end = s.size();
    while (end > start && std::isspace(static_cast<unsigned char>(s[end - 1]))) {
        --end;
    }
    return s.substr(start, end - start);
}

std::string toLower(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

std::vector<PostMatch> extractPosts(const std::string& xml) {
    std::vector<PostMatch> allPosts;
    std::vector<std::string> path;

    std::string currentUserId;
    std::string currentUserName;
    PostMatch currentPost;
    bool inPost = false;

    for (const Token& token : tokenize(xml)) {
        if (token.type == OPEN_TAG) {
            path.push_back(token.name);
            if (token.name == "user") {
                currentUserId.clear();
                currentUserName.clear();
            } else if (token.name == "post") {
                currentPost = PostMatch{};
                currentPost.userId = currentUserId;
                currentPost.userName = currentUserName;
                inPost = true;
            }
        } else if (token.type == CLOSE_TAG) {
            if (token.name == "post" && inPost) {
                currentPost.userId = currentUserId;
                currentPost.userName = currentUserName;
                allPosts.push_back(currentPost);
                inPost = false;
            }
            if (!path.empty()) {
                path.pop_back();
            }
        } else if (token.type == TEXT && path.size() >= 2) {
            const std::string& tag = path.back();
            const std::string& parent = path[path.size() - 2];
            const std::string value = trim(token.raw);

            if (tag == "id" && parent == "user") {
                currentUserId = value;
            } else if (tag == "name" && parent == "user") {
                currentUserName = value;
            } else if (inPost && tag == "body" && parent == "post") {
                if (!currentPost.body.empty()) currentPost.body += " ";
                currentPost.body += value;
            } else if (inPost && tag == "topic" && parent == "topics") {
                if (!value.empty()) {
                    currentPost.topics.push_back(value);
                }
            }
        }
    }

    return allPosts;
}

} // namespace

std::string formatXml(const std::string& xml, int indentSize) {
    const std::vector<Token> rawTokens = tokenize(xml);
    std::vector<Token> tokens;
    tokens.reserve(rawTokens.size());

    for (const Token& t : rawTokens) {
        if (t.type == OTHER && isAllWhitespace(t.raw)) {
            continue;
        }
        tokens.push_back(t);
    }

    std::string out;
    int depth = 0;

    for (size_t i = 0; i < tokens.size(); ++i) {
        const Token& t = tokens[i];

        if (t.type == OPEN_TAG) {
            // Check for inline leaf pattern: <tag>short text</tag>
            if (i + 2 < tokens.size() &&
                tokens[i + 1].type == TEXT &&
                tokens[i + 2].type == CLOSE_TAG &&
                tokens[i + 2].name == t.name) {
                std::string text = trim(tokens[i + 1].raw);
                if (text.find('\n') == std::string::npos && text.size() <= 80) {
                    out.append(static_cast<size_t>(depth * indentSize), ' ');
                    out += t.raw + text + tokens[i + 2].raw + "\n";
                    i += 2;
                    continue;
                }
            }

            // Empty element: <tag></tag>
            if (i + 1 < tokens.size() &&
                tokens[i + 1].type == CLOSE_TAG &&
                tokens[i + 1].name == t.name) {
                out.append(static_cast<size_t>(depth * indentSize), ' ');
                out += t.raw + tokens[i + 1].raw + "\n";
                i += 1;
                continue;
            }

            out.append(static_cast<size_t>(depth * indentSize), ' ');
            out += t.raw + "\n";
            ++depth;
        } else if (t.type == CLOSE_TAG) {
            if (depth > 0) --depth;
            out.append(static_cast<size_t>(depth * indentSize), ' ');
            out += t.raw + "\n";
        } else if (t.type == TEXT) {
            std::string text = trim(t.raw);
            if (!text.empty()) {
                out.append(static_cast<size_t>(depth * indentSize), ' ');
                out += text + "\n";
            }
        } else {
            // Comments, XML declarations, self-closing tags
            out.append(static_cast<size_t>(depth * indentSize), ' ');
            out += trim(t.raw) + "\n";
        }
    }

    return out;
}

std::string minifyXml(const std::string& xml) {
    std::string out;
    out.reserve(xml.size());

    for (const Token& t : tokenize(xml)) {
        if (t.type == OTHER && isAllWhitespace(t.raw)) {
            continue;
        }
        if (t.type == TEXT) {
            out += trim(t.raw);
        } else {
            out += t.raw;
        }
    }

    return out;
}

std::string compressXml(const std::string& xml) {
    static constexpr char kEscape = 0x1E;
    static constexpr unsigned char kLiteralEscape = 0xFF;
    static constexpr size_t kMaxDictSize = 250;

    // Collect candidate repeated tokens (tags and whitespace runs)
    std::unordered_map<std::string, size_t> freq;
    for (const Token& t : tokenize(xml)) {
        if (t.raw.size() >= 3) {
            freq[t.raw]++;
        }
    }

    // Score candidates by total bytes saved: count * (len - 2) - (len + 4)
    struct Candidate {
        std::string token;
        long long savings;
    };
    std::vector<Candidate> candidates;
    for (const auto& kv : freq) {
        if (kv.second < 2) continue;
        long long len = static_cast<long long>(kv.first.size());
        long long count = static_cast<long long>(kv.second);
        long long savings = count * (len - 2) - (len + 4);
        if (savings > 0) {
            candidates.push_back({kv.first, savings});
        }
    }

    std::sort(candidates.begin(), candidates.end(),
              [](const Candidate& a, const Candidate& b) {
                  if (a.savings != b.savings) return a.savings > b.savings;
                  return a.token.size() > b.token.size();
              });

    if (candidates.size() > kMaxDictSize) {
        candidates.resize(kMaxDictSize);
    }

    std::vector<std::string> dict;
    dict.reserve(candidates.size());
    std::unordered_map<std::string, unsigned char> tokenToId;
    for (size_t i = 0; i < candidates.size(); ++i) {
        dict.push_back(candidates[i].token);
        tokenToId[candidates[i].token] = static_cast<unsigned char>(i);
    }

    // Serialize header: XMLE1\n<dict_size>\n<len>:<bytes>\n...
    std::string out = "XMLE1\n";
    out += std::to_string(dict.size()) + "\n";
    for (const std::string& entry : dict) {
        out += std::to_string(entry.size()) + ":" + entry + "\n";
    }

    // Encode body using tokenize() boundaries so encoding is O(N)
    for (const Token& t : tokenize(xml)) {
        auto it = tokenToId.find(t.raw);
        if (it != tokenToId.end()) {
            out.push_back(kEscape);
            out.push_back(static_cast<char>(it->second));
        } else {
            for (char c : t.raw) {
                if (c == kEscape) {
                    out.push_back(kEscape);
                    out.push_back(static_cast<char>(kLiteralEscape));
                } else {
                    out.push_back(c);
                }
            }
        }
    }

    return out;
}

std::string decompressXml(const std::string& compressed) {
    static constexpr char kEscape = 0x1E;
    static constexpr unsigned char kLiteralEscape = 0xFF;

    const std::string magic = "XMLE1\n";
    if (compressed.compare(0, magic.size(), magic) != 0) {
        throw std::runtime_error("Invalid compressed format (missing XMLE1 header).");
    }

    size_t pos = magic.size();
    size_t nl = compressed.find('\n', pos);
    if (nl == std::string::npos) {
        throw std::runtime_error("Corrupted compressed header.");
    }

    size_t dictCount = 0;
    try {
        dictCount = std::stoul(compressed.substr(pos, nl - pos));
    } catch (...) {
        throw std::runtime_error("Invalid dictionary count in compressed data.");
    }
    pos = nl + 1;

    std::vector<std::string> dict;
    dict.reserve(dictCount);
    for (size_t i = 0; i < dictCount; ++i) {
        size_t colon = compressed.find(':', pos);
        if (colon == std::string::npos) {
            throw std::runtime_error("Corrupted dictionary entry.");
        }
        size_t entryLen = std::stoul(compressed.substr(pos, colon - pos));
        pos = colon + 1;
        if (pos + entryLen >= compressed.size()) {
            throw std::runtime_error("Truncated dictionary entry.");
        }
        dict.push_back(compressed.substr(pos, entryLen));
        pos += entryLen;
        if (compressed[pos] != '\n') {
            throw std::runtime_error("Expected newline after dictionary entry.");
        }
        ++pos;
    }

    std::string out;
    out.reserve(compressed.size() * 2);

    while (pos < compressed.size()) {
        char c = compressed[pos++];
        if (c == kEscape) {
            if (pos >= compressed.size()) {
                throw std::runtime_error("Truncated escape sequence in compressed data.");
            }
            unsigned char code = static_cast<unsigned char>(compressed[pos++]);
            if (code == kLiteralEscape) {
                out.push_back(kEscape);
            } else if (code < dict.size()) {
                out += dict[code];
            } else {
                throw std::runtime_error("Invalid dictionary reference in compressed data.");
            }
        } else {
            out.push_back(c);
        }
    }

    return out;
}

std::vector<PostMatch> searchPostsByWord(const std::string& xml, const std::string& word) {
    const std::string needle = toLower(trim(word));
    if (needle.empty()) return {};

    std::vector<PostMatch> matches;
    for (const PostMatch& post : extractPosts(xml)) {
        if (toLower(post.body).find(needle) != std::string::npos) {
            matches.push_back(post);
        }
    }
    return matches;
}

std::vector<PostMatch> searchPostsByTopic(const std::string& xml, const std::string& topic) {
    const std::string needle = toLower(trim(topic));
    if (needle.empty()) return {};

    std::vector<PostMatch> matches;
    for (const PostMatch& post : extractPosts(xml)) {
        for (const std::string& t : post.topics) {
            if (toLower(t) == needle || toLower(t).find(needle) != std::string::npos) {
                matches.push_back(post);
                break;
            }
        }
    }
    return matches;
}

} // namespace gui
