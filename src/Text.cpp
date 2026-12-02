#include "PaperTrail.h"
#include "DataStructures/Stack.h"
#include <limits>

bool alnum(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9');
}

bool allAlnum(const string& text) {
    if (text.empty())
        return false;
    for (char c : text)
        if (!alnum(c))
            return false;
    return true;
}

string lowercase(string text) {
    for (char& c : text)
        if (c >= 'A' && c <= 'Z')
            c = static_cast<char>(c - 'A' + 'a');
    return text;
}

string extension(const string& name) {
    string::size_type dot = name.rfind('.');
    return dot == string::npos ? "" : name.substr(dot);
}

bool unsignedNumber(const string& text, Id& value) {
    value = 0;
    if (text.empty())
        return false;
    for (char c : text) {
        if (c < '0' || c > '9')
            return false;
        Id digit = static_cast<Id>(c - '0');
        if (value > (std::numeric_limits<Id>::max() - digit) / 10)
            return false;
        value = value * 10 + digit;
    }
    return true;
}

bool number(const string& text, int& value) {
    Id magnitude;
    bool negative = !text.empty() && text[0] == '-';
    if (!unsignedNumber(negative ? text.substr(1) : text, magnitude)
        || magnitude > static_cast<Id>(std::numeric_limits<int>::max()))
        return false;
    value = static_cast<int>(magnitude);
    if (negative)
        value = -value;
    return true;
}

string trimmed(const string& text) {
    string::size_type start = text.find_first_not_of(" \t\r\n");
    if (start == string::npos)
        return "";
    return text.substr(start, text.find_last_not_of(" \t\r\n") - start + 1);
}

int textLength(const string& text) {
    int count = 0;
    int remaining = 0;
    for (unsigned char byte : text) {
        // continuation bytes belong to the current utf8 character
        if ((byte & 0xC0) == 0x80 && remaining > 0) {
            --remaining;
            continue;
        }
        ++count;
        remaining = 0;
        if (byte >= 0xC2 && byte <= 0xDF)
            remaining = 1;
        else if (byte >= 0xE0 && byte <= 0xEF)
            remaining = 2;
        else if (byte >= 0xF0 && byte <= 0xF4)
            remaining = 3;
    }
    return count;
}

void tokens(const string& text, Array<string>& words) {
    string word;
    for (char c : text) {
        if (alnum(c)) {
            if (c >= 'A' && c <= 'Z')
                c = static_cast<char>(c - 'A' + 'a');
            word += c;
        } else if (!word.empty()) {
            words.push(word);
            word.clear();
        }
    }
    if (!word.empty())
        words.push(word);
}

static bool validReference(const string& name) {
    if (name.empty())
        return false;
    bool absolute = name[0] == '/';
    int start = absolute ? 1 : 0;
    int size = static_cast<int>(name.size());
    for (int i = start; i <= size; ++i) {
        if (i == size || name[i] == '/') {
            int length = i - start;
            if (length == 0 || length > 32 || name.substr(start, length) == "..")
                return false;
            if (i < size && !absolute)
                return false;
            start = i + 1;
        } else if (!alnum(name[i]) && name[i] != '_' && name[i] != '-' && name[i] != '.') {
            return false;
        }
    }
    return true;
}

void referencesIn(const string& text, Array<Reference>& refs) {
    for (string::size_type i = 0; i < text.size(); ++i) {
        bool embed = text.compare(i, 8, "{{embed:") == 0;
        if (!embed && text.compare(i, 2, "[[") != 0)
            continue;
        string::size_type start = i + (embed ? 8 : 2);
        string::size_type end = text.find(embed ? "}}" : "]]", start);
        if (end == string::npos)
            continue;
        string name = text.substr(start, end - start);
        if (validReference(name)) {
            refs.push(Reference{name, embed, 1});
            i = end + 1;
        }
    }
}

const char* operationName(EditKind kind) {
    if (kind == InsertLine)
        return "InsertLine";
    if (kind == DeleteLine)
        return "DeleteLine";
    return "EditLine";
}

void apply(LineTree& tree, const Operation& op) {
    if (op.kind == InsertLine)
        tree.insert(op.anchor, op.after);
    else if (op.kind == DeleteLine)
        tree.erase(tree.find(op.before.id));
    else
        tree.edit(tree.find(op.before.id), op.after);
}

void reverse(LineTree& tree, const Operation& op) {
    if (op.kind == InsertLine)
        tree.erase(tree.find(op.after.id));
    else if (op.kind == DeleteLine)
        tree.insert(op.anchor, op.before);
    else
        tree.edit(tree.find(op.before.id), op.before);
}

void replay(Commit* head, LineTree& tree) {
    Stack<Commit*> chain;
    for (Commit* commit = head; commit != nullptr; commit = commit->parent1)
        chain.push(commit);
    while (!chain.empty()) {
        Commit* commit = chain.pop();
        for (int i = 0; i < commit->ops.size(); ++i)
            apply(tree, commit->ops.get(i));
    }
}
