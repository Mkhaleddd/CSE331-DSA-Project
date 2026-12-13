#ifndef XML_CHECKER_H
#define XML_CHECKER_H

#include <string>
#include <vector>
using namespace std;

enum TokenType { OPEN_TAG, CLOSE_TAG, TEXT, OTHER };   // OTHER = spaces, comments, <tag/>

struct Token {
    TokenType type;
    string name;        // tag name, empty for text
    string raw;         // exactly as written in the file
    int line;
    bool missingBracket;
};

struct XmlError {
    int line;
    string message;
};

struct CheckResult {
    vector<XmlError> errors;
    string fixed;       // the corrected file

    bool valid() const { return errors.empty(); }
};

vector<Token> tokenize(const string& xml);
CheckResult checkXml(const string& xml);

#endif
