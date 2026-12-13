#include <iostream>
#include <string>
#include <vector>
#include <sstream>

using namespace std;

struct XmlNode {
    string tag;
    string text;
    vector<XmlNode*> children;

    XmlNode(string tagName, string nodeText = "")
        : tag(tagName), text(nodeText) {}

    ~XmlNode() {
        for (XmlNode* child : children) {
            delete child;
        }
    }
};

// Recursively formats the XML tree with indentation (e.g., 2 spaces per level)
void prettifyXml(const XmlNode* node, int depth, string& out, int indentSize = 2) {
    if (!node) return;

    string indent(depth * indentSize, ' ');
    out += indent + "<" + node->tag + ">";

    if (node->children.empty()) {
        // Leaf node: keep text on the same line if short/simple
        out += node->text;
        out += "</" + node->tag + ">\n";
    } else {
        out += "\n";
        if (!node->text.empty()) {
            out += string((depth + 1) * indentSize, ' ') + node->text + "\n";
        }
        for (const XmlNode* child : node->children) {
            prettifyXml(child, depth + 1, out, indentSize);
        }
        out += indent + "</" + node->tag + ">\n";
    }
}