
#include "member4_post_search.hpp"
#include <cctype>
#include <fstream>
#include <sstream>
#include <utility>

namespace Member4 {

namespace {

bool isTagBoundary(char c) {
    return c == '>' || c == '/' || std::isspace(static_cast<unsigned char>(c));
}

std::string toLowerASCII(const std::string& s) {
    std::string out = s;
    for (char& c : out) {
        c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    }
    return out;
}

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

std::string stripTags(const std::string& s) {
    std::string out;
    out.reserve(s.size());
    bool inTag = false;
    for (char c : s) {
        if (c == '<') {
            inTag = true;
            if (!out.empty() && out.back() != ' ') out.push_back(' ');
        } else if (c == '>') {
            inTag = false;
        } else if (!inTag) {
            out.push_back(c);
        }
    }
    return out;
}

// Finds matching closing tag </tagName> handling nested tags of the same name safely
bool findMatchingClose(const std::string& lowerXml,
                       const std::string& target,
                       size_t startAfterOpen,
                       size_t& closeTagStart,
                       size_t& afterCloseEnd) {
    int depth = 1;
    size_t cur = startAfterOpen;
    size_t n = lowerXml.size();

    while (cur < n) {
        size_t lt = lowerXml.find('<', cur);
        if (lt == std::string::npos || lt + 1 >= n) return false;

        if (lowerXml[lt + 1] == '/') {
            size_t nameStart = lt + 2;
            if (lowerXml.compare(nameStart, target.size(), target) == 0 &&
                nameStart + target.size() < n &&
                (lowerXml[nameStart + target.size()] == '>' ||
                 std::isspace(static_cast<unsigned char>(lowerXml[nameStart + target.size()])))) {
                size_t gt = lowerXml.find('>', nameStart + target.size());
                if (gt == std::string::npos) return false;
                depth--;
                if (depth == 0) {
                    closeTagStart = lt;
                    afterCloseEnd = gt + 1;
                    return true;
                }
                cur = gt + 1;
                continue;
            }
        } else {
            size_t nameStart = lt + 1;
            if (lowerXml.compare(nameStart, target.size(), target) == 0 &&
                nameStart + target.size() < n &&
                isTagBoundary(lowerXml[nameStart + target.size()])) {
                size_t gt = lowerXml.find('>', nameStart + target.size());
                if (gt == std::string::npos) return false;
                // Ignore self-closing tags like <tag/>
                if (gt > 0 && lowerXml[gt - 1] != '/') {
                    depth++;
                }
                cur = gt + 1;
                continue;
            }
        }
        size_t gt = lowerXml.find('>', lt + 1);
        if (gt == std::string::npos) return false;
        cur = gt + 1;
    }
    return false;
}

std::vector<std::string> extractTagBlocks(const std::string& xml, const std::string& tagName) {
    std::vector<std::string> blocks;
    std::string lower = toLowerASCII(xml);
    std::string target = toLowerASCII(tagName);
    size_t pos = 0;
    size_t n = lower.size();

    while (pos < n) {
        size_t lt = lower.find('<', pos);
        if (lt == std::string::npos || lt + 1 >= n) break;

        if (lower[lt + 1] != '/' &&
            lower.compare(lt + 1, target.size(), target) == 0 &&
            lt + 1 + target.size() < n &&
            isTagBoundary(lower[lt + 1 + target.size()])) {
            size_t gt = lower.find('>', lt + 1 + target.size());
            if (gt == std::string::npos) break;
            if (lower[gt - 1] == '/') {
                pos = gt + 1;
                continue;
            }
            size_t closeStart = 0, afterClose = 0;
            if (findMatchingClose(lower, target, gt + 1, closeStart, afterClose)) {
                blocks.push_back(xml.substr(gt + 1, closeStart - (gt + 1)));
                pos = afterClose;
                continue;
            }
            break;
        }
        pos = lt + 1;
    }
    return blocks;
}

std::string removeTagBlocks(const std::string& xml, const std::string& tagName) {
    std::string out;
    out.reserve(xml.size());
    std::string lower = toLowerASCII(xml);
    std::string target = toLowerASCII(tagName);
    size_t pos = 0;
    size_t n = lower.size();

    while (pos < n) {
        size_t lt = lower.find('<', pos);
        if (lt == std::string::npos) {
            out += xml.substr(pos);
            break;
        }
        out += xml.substr(pos, lt - pos);
        if (lt + 1 < n && lower[lt + 1] != '/' &&
            lower.compare(lt + 1, target.size(), target) == 0 &&
            lt + 1 + target.size() < n &&
            isTagBoundary(lower[lt + 1 + target.size()])) {
            size_t gt = lower.find('>', lt + 1 + target.size());
            if (gt == std::string::npos) break;
            if (lower[gt - 1] == '/') {
                pos = gt + 1;
                continue;
            }
            size_t closeStart = 0, afterClose = 0;
            if (findMatchingClose(lower, target, gt + 1, closeStart, afterClose)) {
                pos = afterClose;
                continue;
            }
            out += xml.substr(lt);
            break;
        }
        out.push_back('<');
        pos = lt + 1;
    }
    return out;
}

// Splits text into lowercase words (keeps ASCII alnum, '_', and UTF-8 bytes >= 128)
std::vector<std::string> tokenizeWords(const std::string& text) {
    std::vector<std::string> tokens;
    std::string current;
    for (char c : text) {
        unsigned char uc = static_cast<unsigned char>(c);
        if (std::isalnum(uc) || uc >= 128 || c == '_') {
            current.push_back(static_cast<char>(std::tolower(uc)));
        } else if (!current.empty()) {
            tokens.push_back(std::move(current));
            current.clear();
        }
    }
    if (!current.empty()) {
        tokens.push_back(std::move(current));
    }
    return tokens;
}

} // anonymous namespace

// ---------- InvertedIndex (Custom Hash Table with Separate Chaining) ----------

InvertedIndex::InvertedIndex(size_t bucketCount)
    : numBuckets(bucketCount == 0 ? 1009 : bucketCount) {
    buckets.resize(numBuckets);
}

size_t InvertedIndex::hashKey(const std::string& key) const {
    // djb2 hash algorithm
    size_t h = 5381;
    for (unsigned char c : key) {
        h = ((h << 5) + h) + c;
    }
    return h % numBuckets;
}

void InvertedIndex::clear() {
    for (auto& bucket : buckets) {
        bucket.clear();
    }
}

void InvertedIndex::insert(const std::string& key, size_t postIdx) {
    if (key.empty()) return;
    size_t idx = hashKey(key);
    for (auto& entry : buckets[idx]) {
        if (entry.key == key) {
            // Posts are added in ascending order -> O(1) duplicate suppression
            if (entry.postIndices.empty() || entry.postIndices.back() != postIdx) {
                entry.postIndices.push_back(postIdx);
            }
            return;
        }
    }
    Entry newEntry;
    newEntry.key = key;
    newEntry.postIndices.push_back(postIdx);
    buckets[idx].push_back(std::move(newEntry));
}

const std::vector<size_t>* InvertedIndex::find(const std::string& key) const {
    if (key.empty()) return nullptr;
    size_t idx = hashKey(key);
    for (const auto& entry : buckets[idx]) {
        if (entry.key == key) {
            return &entry.postIndices;
        }
    }
    return nullptr;
}

// ---------- PostSearchEngine ----------

void PostSearchEngine::clear() {
    posts.clear();
    wordIndex.clear();
    topicIndex.clear();
}

void PostSearchEngine::addPost(const std::string& userId,
                               const std::string& userName,
                               const std::string& body,
                               const std::vector<std::string>& topics) {
    size_t postIdx = posts.size();
    PostRecord rec{userId, userName, body, topics};
    posts.push_back(rec);

    // Index all words from post body
    std::vector<std::string> words = tokenizeWords(body);
    for (const std::string& w : words) {
        wordIndex.insert(w, postIdx);
    }

    // Index each topic (normalized full phrase)
    for (const std::string& t : topics) {
        std::string normTopic = toLowerASCII(trimAndCollapseWhitespace(t));
        topicIndex.insert(normTopic, postIdx);
    }
}

void PostSearchEngine::loadFromXML(const std::string& xml) {
    clear();
    std::vector<std::string> userBlocks = extractTagBlocks(xml, "user");

    for (const std::string& userXml : userBlocks) {
        // Strip followers & posts before extracting user <id> and <name>
        // so a follower's <id> is never mistaken for the user's own <id>.
        std::string userMeta = removeTagBlocks(userXml, "followers");
        userMeta = removeTagBlocks(userMeta, "posts");

        auto ids = extractTagBlocks(userMeta, "id");
        auto names = extractTagBlocks(userMeta, "name");
        std::string userId = ids.empty() ? "Unknown" : trimAndCollapseWhitespace(stripTags(ids[0]));
        std::string userName = names.empty() ? "Unknown" : trimAndCollapseWhitespace(stripTags(names[0]));

        auto postBlocks = extractTagBlocks(userXml, "post");
        for (const std::string& postXml : postBlocks) {
            auto bodies = extractTagBlocks(postXml, "body");
            std::string bodyText;
            if (!bodies.empty()) {
                bodyText = trimAndCollapseWhitespace(stripTags(bodies[0]));
            } else {
                std::string withoutTopics = removeTagBlocks(postXml, "topics");
                bodyText = trimAndCollapseWhitespace(stripTags(withoutTopics));
            }

            auto topicBlocks = extractTagBlocks(postXml, "topic");
            std::vector<std::string> cleanTopics;
            for (const std::string& t : topicBlocks) {
                std::string clean = trimAndCollapseWhitespace(stripTags(t));
                if (!clean.empty()) cleanTopics.push_back(clean);
            }

            addPost(userId, userName, bodyText, cleanTopics);
        }
    }
}

bool PostSearchEngine::loadFromFile(const std::string& inputPath) {
    std::ifstream in(inputPath, std::ios::binary);
    if (!in.is_open()) return false;
    std::ostringstream ss;
    ss << in.rdbuf();
    loadFromXML(ss.str());
    return true;
}

std::vector<PostRecord> PostSearchEngine::searchByWord(const std::string& word) const {
    std::vector<PostRecord> results;
    auto tokens = tokenizeWords(word);
    if (tokens.empty()) return results;

    const std::vector<size_t>* indices = wordIndex.find(tokens[0]);
    if (!indices) return results;

    for (size_t idx : *indices) {
        results.push_back(posts[idx]);
    }
    return results;
}

std::vector<PostRecord> PostSearchEngine::searchByTopic(const std::string& topic) const {
    std::vector<PostRecord> results;
    std::string norm = toLowerASCII(trimAndCollapseWhitespace(topic));
    const std::vector<size_t>* indices = topicIndex.find(norm);
    if (!indices) return results;

    for (size_t idx : *indices) {
        results.push_back(posts[idx]);
    }
    return results;
}

std::string PostSearchEngine::formatResults(const std::vector<PostRecord>& results) {
    if (results.empty()) {
        return "No posts found matching your query.\n";
    }
    std::ostringstream out;
    out << "Found " << results.size() << " matching post(s):\n";
    out << "----------------------------------------\n";
    for (size_t i = 0; i < results.size(); ++i) {
        const auto& p = results[i];
        out << "[" << (i + 1) << "] User: " << p.userName << " (ID: " << p.userId << ")\n";
        out << "    Post: " << p.body << "\n";
        if (!p.topics.empty()) {
            out << "    Topics: ";
            for (size_t j = 0; j < p.topics.size(); ++j) {
                if (j > 0) out << ", ";
                out << p.topics[j];
            }
            out << "\n";
        }
        out << "----------------------------------------\n";
    }
    return out.str();
}

}
