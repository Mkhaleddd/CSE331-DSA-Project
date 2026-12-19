#pragma once
#include <string>
#include <vector>

namespace Member4 {

struct PostRecord {
    std::string userId;
    std::string userName;
    std::string body;
    std::vector<std::string> topics;
};

// Custom Hash Table (Inverted Index) built from scratch — NO std::map / std::unordered_map
class InvertedIndex {
private:
    struct Entry {
        std::string key;
        std::vector<size_t> postIndices;
    };

    std::vector<std::vector<Entry>> buckets;
    size_t numBuckets;

    size_t hashKey(const std::string& key) const;

public:
    explicit InvertedIndex(size_t bucketCount = 1009);
    void clear();
    void insert(const std::string& key, size_t postIdx);
    const std::vector<size_t>* find(const std::string& key) const;
};

class PostSearchEngine {
private:
    std::vector<PostRecord> posts;
    InvertedIndex wordIndex;
    InvertedIndex topicIndex;

public:
    void clear();

    // Option A: Feed posts directly from your team's shared XML parser
    void addPost(const std::string& userId,
                 const std::string& userName,
                 const std::string& body,
                 const std::vector<std::string>& topics);

    // Option B: Parse XML text or file directly (standalone)
    void loadFromXML(const std::string& xml);
    bool loadFromFile(const std::string& inputPath);

    // L2: Queries (case-insensitive)
    std::vector<PostRecord> searchByWord(const std::string& word) const;
    std::vector<PostRecord> searchByTopic(const std::string& topic) const;

    // Pretty output for CLI console & GUI read-only text box
    static std::string formatResults(const std::vector<PostRecord>& results);
};

}
