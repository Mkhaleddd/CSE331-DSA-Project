#include "xml_to_json.h"
#include "xml_checker.h"

#include <cstddef>
#include <stack>
#include <string>
#include <vector>

namespace {

struct JsonXmlNode {
    std::string tag;
    std::string text;
    std::vector<int> children;
};

struct TagGroup {
    std::string tag;
    std::vector<int> childIndices;
};

// Tags that represent list items in the social network schema.
bool isArrayTag(const std::string& tag) {
    return tag == "user" || tag == "post" || tag == "topic" || tag == "follower";
}

// Escape JSON string characters including quotes, backslashes, whitespace escapes, and control chars.
std::string escapeJson(const std::string& input) {
    static const char hexDigits[] = "0123456789abcdef";
    std::string out;
    out.reserve(input.size() + 8);

    for (unsigned char c : input) {
        switch (c) {
            case '"':  out += "\\\""; break;
            case '\\': out += "\\\\"; break;
            case '\b': out += "\\b";  break;
            case '\f': out += "\\f";  break;
            case '\n': out += "\\n";  break;
            case '\r': out += "\\r";  break;
            case '\t': out += "\\t";  break;
            default:
                if (c < 0x20) {
                    out += "\\u00";
                    out += hexDigits[(c >> 4) & 0x0F];
                    out += hexDigits[c & 0x0F];
                } else {
                    out += static_cast<char>(c);
                }
                break;
        }
    }
    return out;
}

void appendIndent(std::string& out, int depth) {
    out.append(static_cast<std::size_t>(depth) * 2, ' ');
}

// Group sibling children by tag name while preserving first-appearance order (no map/unordered_map).
std::vector<TagGroup> groupChildrenByTag(const std::vector<JsonXmlNode>& nodes,
                                           const std::vector<int>& children) {
    std::vector<TagGroup> groups;
    for (int childIndex : children) {
        const std::string& childTag = nodes[childIndex].tag;
        bool found = false;
        for (TagGroup& group : groups) {
            if (group.tag == childTag) {
                group.childIndices.push_back(childIndex);
                found = true;
                break;
            }
        }
        if (!found) {
            TagGroup group;
            group.tag = childTag;
            group.childIndices.push_back(childIndex);
            groups.push_back(group);
        }
    }
    return groups;
}

void writeNodeValue(const std::vector<JsonXmlNode>& nodes, int nodeIndex, int depth, std::string& out) {
    const JsonXmlNode& node = nodes[nodeIndex];

    // Leaf element (no child tags)
    if (node.children.empty()) {
        out += '"';
        out += escapeJson(node.text);
        out += '"';
        return;
    }

    std::vector<TagGroup> groups = groupChildrenByTag(nodes, node.children);
    bool hasMixedText = !node.text.empty();

    out += "{\n";

    bool firstField = true;
    if (hasMixedText) {
        appendIndent(out, depth + 1);
        out += "\"#text\": \"";
        out += escapeJson(node.text);
        out += '"';
        firstField = false;
    }

    for (std::size_t g = 0; g < groups.size(); ++g) {
        const TagGroup& group = groups[g];
        if (!firstField) {
            out += ",\n";
        }
        firstField = false;

        appendIndent(out, depth + 1);
        out += '"';
        out += escapeJson(group.tag);
        out += "\": ";

        bool emitAsArray = group.childIndices.size() > 1 || isArrayTag(group.tag);
        if (emitAsArray) {
            out += "[\n";
            for (std::size_t i = 0; i < group.childIndices.size(); ++i) {
                appendIndent(out, depth + 2);
                writeNodeValue(nodes, group.childIndices[i], depth + 2, out);
                if (i + 1 < group.childIndices.size()) {
                    out += ',';
                }
                out += '\n';
            }
            appendIndent(out, depth + 1);
            out += ']';
        } else {
            writeNodeValue(nodes, group.childIndices[0], depth + 1, out);
        }
    }

    out += '\n';
    appendIndent(out, depth);
    out += '}';
}

}  // namespace

std::string xmlToJson(const std::string& xml) {
    std::vector<Token> tokens = tokenize(xml);

    // Arena of nodes; index 0 is a synthetic document root holding top-level XML elements.
    std::vector<JsonXmlNode> nodes;
    JsonXmlNode root;
    nodes.push_back(root);

    std::stack<int> openStack;
    openStack.push(0);

    for (const Token& token : tokens) {
        if (token.type == OPEN_TAG) {
            JsonXmlNode node;
            node.tag = token.name;
            int childIndex = static_cast<int>(nodes.size());
            nodes.push_back(node);

            int parentIndex = openStack.top();
            nodes[parentIndex].children.push_back(childIndex);
            openStack.push(childIndex);
        } else if (token.type == CLOSE_TAG) {
            if (openStack.size() > 1) {
                openStack.pop();
            }
        } else if (token.type == TEXT) {
            if (openStack.size() > 1) {
                JsonXmlNode& current = nodes[openStack.top()];
                if (current.text.empty()) {
                    current.text = token.raw;
                } else {
                    current.text += ' ';
                    current.text += token.raw;
                }
            }
        }
    }

    if (nodes[0].children.empty()) {
        return "{}\n";
    }

    std::string json;
    writeNodeValue(nodes, 0, 0, json);
    json += '\n';
    return json;
}
