#include "xml_checker.h"
#include <cctype>

// ---------------- Splitting the file into tokens ----------------

static bool isNameChar(char c) {
    return isalnum((unsigned char)c) || c == '_' || c == '-' || c == ':' || c == '.';
}

// Is there a tag starting here? A lone '<' inside a post is just text.
static bool startsTag(const string& xml, int pos) {
    if (xml[pos] != '<' || pos + 1 >= (int)xml.size())
        return false;

    char next = xml[pos + 1];
    return isalpha((unsigned char)next) || next == '_' || next == '/' || next == '!' || next == '?';
}

vector<Token> tokenize(const string& xml) {
    vector<Token> tokens;
    int length = xml.size();
    int line = 1;
    int i = 0;

    while (i < length) {
        Token token;
        token.type = OTHER;
        token.line = line;
        token.missingBracket = false;
        int start = i;

        if (isspace((unsigned char)xml[i])) {
            while (i < length && isspace((unsigned char)xml[i]))
                i++;
        }
        else if (startsTag(xml, i) && (xml[i + 1] == '!' || xml[i + 1] == '?')) {
            // comment or <?xml ... ?>
            bool isComment = xml.compare(i, 4, "<!--") == 0;
            string ending = isComment ? "-->" : ">";
            size_t end = xml.find(ending, i);

            if (end == string::npos)
                i = length;
            else
                i = end + ending.size();
        }
        else if (startsTag(xml, i)) {
            bool closing = xml[i + 1] == '/';
            int nameStart = closing ? i + 2 : i + 1;
            int nameEnd = nameStart;
            while (nameEnd < length && isNameChar(xml[nameEnd]))
                nameEnd++;

            token.name = xml.substr(nameStart, nameEnd - nameStart);
            token.type = closing ? CLOSE_TAG : OPEN_TAG;

            size_t end = xml.find_first_of("<>", nameEnd);
            if (end == string::npos || xml[end] == '<') {
                // no '>' so whatever comes after the name is treated as text
                token.missingBracket = true;
                i = nameEnd;
            }
            else {
                i = end + 1;
                if (!closing && xml[end - 1] == '/')   // self closing <tag/>
                    token.type = OTHER;
            }
        }
        else {
            // normal text, up to the next tag
            i++;
            while (i < length && !startsTag(xml, i))
                i++;
            // leave the spaces at the end for their own token
            while (i > start + 1 && isspace((unsigned char)xml[i - 1]))
                i--;
            token.type = TEXT;
        }

        token.raw = xml.substr(start, i - start);
        for (char c : token.raw) {
            if (c == '\n')
                line++;
        }
        tokens.push_back(token);
    }
    return tokens;
}

// ---------------- Rules of our social network format ----------------

// tags that only hold text
static bool isLeaf(const string& tag) {
    return tag == "id" || tag == "name" || tag == "body" || tag == "topic";
}

static bool isKnown(const string& tag) {
    return isLeaf(tag) || tag == "users" || tag == "user" || tag == "posts" || tag == "post" ||
           tag == "topics" || tag == "followers" || tag == "follower";
}

// can "child" be written directly inside "parent"?
static bool fitsIn(const string& child, const string& parent) {
    if (child == "user")     return parent == "users";
    if (child == "id")       return parent == "user" || parent == "follower";
    if (child == "name")     return parent == "user";
    if (child == "posts")    return parent == "user";
    if (child == "followers") return parent == "user";
    if (child == "post")     return parent == "posts";
    if (child == "body")     return parent == "post";
    if (child == "topics")   return parent == "post";
    if (child == "topic")    return parent == "topics";
    if (child == "follower") return parent == "followers";
    return false;
}

// ---------------- Checking and fixing ----------------

// One piece of the output file. Missing tags get added before or after it.
struct Piece {
    string before;
    string text;
    string after;
};

struct ChildTag {
    string name;
    int position;           // index of its piece
};

// A tag that is still open (this is what we keep on the stack)
struct OpenTag {
    string name;
    int line;
    int position;           // index of the opening tag's piece
    int textPosition;       // index of its first text, -1 if it has none
    vector<ChildTag> children;
};

class Checker {
public:
    CheckResult run(const string& xml);

private:
    vector<Token> tokens;
    vector<Piece> pieces;
    vector<OpenTag> openTags;   // our stack (a vector so we can also look below the top)
    CheckResult result;
    int lastContent = -1;       // last piece that is not just spaces

    void addError(int line, const string& message);
    void closeTop(int currentLine);
    int findOpen(const string& name);
    void handleOpen(int index);
    void handleClose(int index);
    bool fixMismatch(int index);
    bool addMissingOpening(int index);
};

void Checker::addError(int line, const string& message) {
    result.errors.push_back({line, message});
}

// The top tag was never closed, so we write its closing tag ourselves.
void Checker::closeTop(int currentLine) {
    OpenTag top = openTags.back();
    openTags.pop_back();

    pieces[lastContent].after += "</" + top.name + ">";

    int errorLine = isLeaf(top.name) ? top.line : currentLine;
    addError(errorLine, "missing </" + top.name + "> (opened at line " + to_string(top.line) + ")");
}

// Position of this tag in the stack, or -1 if it is not open.
int Checker::findOpen(const string& name) {
    for (int i = (int)openTags.size() - 1; i >= 0; i--) {
        if (openTags[i].name == name)
            return i;
    }
    return -1;
}

void Checker::handleOpen(int index) {
    const Token& token = tokens[index];

    // a text tag can't have tags inside it, so it should have been closed by now
    while (!openTags.empty()) {
        const OpenTag& top = openTags.back();
        bool unknownWithText = !isKnown(top.name) && top.textPosition >= 0;
        if (!isLeaf(top.name) && !unknownWithText)
            break;
        closeTop(token.line);
    }

    // e.g. a new <user> while the previous one is still open
    if (isKnown(token.name) && !isLeaf(token.name)) {
        int parent = (int)openTags.size() - 1;
        while (parent >= 0 && !fitsIn(token.name, openTags[parent].name))
            parent--;

        if (parent >= 0) {
            while ((int)openTags.size() > parent + 1)
                closeTop(token.line);
        }
    }

    if (!openTags.empty())
        openTags.back().children.push_back({token.name, index});

    openTags.push_back({token.name, token.line, index, -1, {}});
    lastContent = index;
}

// Handles cases like <name>2</id>
bool Checker::fixMismatch(int index) {
    const Token& token = tokens[index];
    OpenTag& top = openTags.back();

    bool isMismatch = isLeaf(top.name) || !isKnown(token.name) ||
                      (!isKnown(top.name) && top.children.empty());
    if (!isMismatch)
        return false;

    addError(token.line, "mismatched tags <" + top.name + "> and </" + token.name + ">");

    string parent = "";
    if (openTags.size() > 1)
        parent = openTags[openTags.size() - 2].name;

    // decide which of the two tags is the wrong one
    if (fitsIn(token.name, parent) && !fitsIn(top.name, parent))
        pieces[top.position].text = "<" + token.name + ">";
    else
        pieces[index].text = "</" + top.name + ">";

    openTags.pop_back();
    lastContent = index;
    return true;
}

// We found a closing tag but its opening tag was never written.
bool Checker::addMissingOpening(int index) {
    const Token& token = tokens[index];
    OpenTag& top = openTags.back();
    int position = -1;

    if (isLeaf(token.name)) {
        // put it right before the loose text
        position = top.textPosition;
        top.textPosition = -1;
    }
    else {
        // put it before the first child that belongs inside it
        for (const ChildTag& child : top.children) {
            if (fitsIn(child.name, token.name) && !fitsIn(child.name, top.name)) {
                position = child.position;
                break;
            }
        }
    }

    if (position < 0)
        return false;

    addError(token.line, "missing <" + token.name + "> for </" + token.name + ">");
    pieces[position].before = "<" + token.name + ">" + pieces[position].before;
    lastContent = index;
    return true;
}

void Checker::handleClose(int index) {
    const Token& token = tokens[index];
    int match = findOpen(token.name);

    if (match >= 0) {
        // close anything left open inside it, then close it
        while ((int)openTags.size() > match + 1)
            closeTop(token.line);
        openTags.pop_back();
        lastContent = index;
        return;
    }

    if (!openTags.empty()) {
        if (fixMismatch(index))
            return;
        if (addMissingOpening(index))
            return;
    }

    addError(token.line, "unexpected </" + token.name + "> with no opening tag");
    pieces[index].text = "";    // just remove it
}

CheckResult Checker::run(const string& xml) {
    tokens = tokenize(xml);
    pieces.resize(tokens.size());
    int lastLine = 1;

    for (int i = 0; i < (int)tokens.size(); i++) {
        const Token& token = tokens[i];
        pieces[i].text = token.raw;
        lastLine = token.line;

        if (token.type == OTHER)
            continue;

        if (token.type == TEXT) {
            if (!openTags.empty() && openTags.back().textPosition < 0)
                openTags.back().textPosition = i;
            lastContent = i;
            continue;
        }

        if (token.missingBracket) {
            string slash = token.type == CLOSE_TAG ? "/" : "";
            addError(token.line, "tag <" + slash + token.name + " is missing '>'");
            pieces[i].text += ">";
        }

        if (token.type == OPEN_TAG)
            handleOpen(i);
        else
            handleClose(i);
    }

    // whatever is still open at the end of the file
    while (!openTags.empty())
        closeTop(lastLine);

    for (const Piece& piece : pieces)
        result.fixed += piece.before + piece.text + piece.after;

    return result;
}

CheckResult checkXml(const string& xml) {
    CheckResult result = Checker().run(xml);

    // A badly damaged file may need more than one round of fixing.
    // We only report the errors found in the first round.
    if (!result.valid()) {
        for (int round = 0; round < 10; round++) {
            CheckResult again = Checker().run(result.fixed);
            if (again.valid())
                break;
            result.fixed = again.fixed;
        }
    }
    return result;
}
