#ifndef PAPERTRAIL_ENGINE_H
#define PAPERTRAIL_ENGINE_H

#include "DataStructures/Index.h"
#include "DataStructures/LineTree.h"
#include <iostream>

const int documentLimit = 50;
const int lineLimit = 5000;

enum EditKind { InsertLine, DeleteLine, EditLine };

struct Operation {
    EditKind kind = InsertLine;
    Id anchor = 0;
    Line before;
    Line after;
    string author;
};

struct Commit {
    Id id = 0;
    Id tick = 0;
    int depth = 0;
    Commit* parent1 = nullptr;
    Commit* parent2 = nullptr;
    int references = 0;
    Id firstStamp = 0;
    Id secondStamp = 0;
    int expectedReferences = 0;
    RingQueue<Operation> ops;
    Bloom filter;
};

struct Reference {
    string name;
    bool embed = false;
    int count = 1;
};

struct Document {
    Id id = 0;
    int slot = -1;
    Id modified = 0;
    bool starred = false;
    LineTree text;
    RingQueue<Operation> staged;
    Commit* head = nullptr;
    Array<Reference> references;
};

struct Entry {
    Id identity = 0;
    string name;
    string path;
    Entry* parent = nullptr;
    Document* doc = nullptr;
    Array<Entry*> children;
    bool live = true;
};

struct BinItem {
    int number = 0;
    Entry* entry = nullptr;
    Id parent = 0;
    string from;
};

struct Edge {
    int slot;
    int count;
};

struct Neighbors {
    Array<Edge> out;
    Array<Edge> in;
};

class Graph {
    Neighbors adjacency[documentLimit];

public:
    const Array<Edge>& outgoing(int from) const { return adjacency[from].out; }
    const Array<Edge>& incoming(int to) const { return adjacency[to].in; }
    void change(int from, int to, int by);
    bool cycle(int from, int to, Array<int>& path) const;
    void preserveOrder(const Graph& old);
    bool sameCounts(const Graph& other) const;
};

bool alnum(char c);
bool allAlnum(const string& text);
string lowercase(string text);
string extension(const string& name);
bool number(const string& text, int& value);
bool unsignedNumber(const string& text, Id& value);
string trimmed(const string& text);
void tokens(const string& text, Array<string>& words);
void referencesIn(const string& text, Array<Reference>& refs);
void referenceCounts(const string& text, Array<Reference>& result);
void apply(LineTree& tree, const Operation& op);
void reverse(LineTree& tree, const Operation& op);
void replay(Commit* head, LineTree& tree);
const char* operationName(EditKind kind);

class PaperTrail {
    std::ostream& out;
    Entry* root;
    Entry* folder;
    Entry* current = nullptr;
    HashMap<string, Entry*> paths;
    HashMap<Id, Entry*> entries;
    HashMap<Id, Entry*> files;
    HashMap<Id, Commit*> commits;
    Entry* slots[documentLimit] = {};
    Array<Entry*> documents;
    Array<BinItem> bin;
    Index index;
    Graph links;
    Graph embeds;
    CountingBloom blockFilter{1024, 3};
    HashMap<string, bool> blockWords;
    Id nextEntry = 1;
    Id nextFile = 1;
    Id nextLine = 1;
    Id nextCommit = 1;
    Id tick = 0;
    Id traversal = 0;
    Id avoided = 0;
    int nextBin = 1;
    bool checking = false;
    bool stopped = false;
    bool failed = false;
    int checked = 0;
    Array<string> activeScripts;

    void error(const string& message) const;
    bool requireDocument() const;
    Entry* resolve(const string& path, Entry* start) const;
    Entry* requirePath(const string& path) const;
    Entry* requireFile(const string& path) const;
    bool checkName(const string& name, Entry* parent) const;
    Entry* createEntry(const string& name, Entry* parent, bool document);
    void destroyEntry(Entry* entry);
    void setLive(Entry* entry, Entry* parent, bool live);
    void detach(Entry* entry);
    int countDocuments(Entry* entry) const;
    Entry* firstStaged(Entry* entry) const;
    void list(const string& key, bool descending) const;
    void removeEntry(Entry* entry);
    void restore(int item);
    void listBin() const;
    void emptyBin();
    string displayName(const Entry* entry) const;
    string prompt() const;

    Commit* makeCommit(Commit* first, Commit* second, RingQueue<Operation>* ops);
    void release(Commit* commit);
    void setHead(Document& doc, Commit* head);
    void stamp(Commit* head, Id stampId, bool first, Array<Commit*>& visited);
    Commit* ancestors(Commit* a, Commit* b, Array<Commit*>& first, Array<Commit*>& second);
    void log(const Document& doc) const;
    void view(Document& doc, const string& id) const;
    void fork(Entry* source, const string& name);
    void common(Entry* first, Entry* second);
    void merge(Entry* incoming, Entry* target, std::istream& input, bool script);
    void save();
    void discard();
    void edit(const string& author, const string& command, int rank, const string& text);

    Entry* referenceTarget(Entry* source, const string& name) const;
    void printCycle(const Array<int>& path) const;
    bool buildGraphs(Graph& newLinks, Graph& newEmbeds, Array<int>& cycle) const;
    bool updateTopology(Array<int>& cycle);
    bool prepareReferences(Entry* source, const RingQueue<Operation>& ops, const string& command);
    void changeIndex(Id file, const Operation& op);
    void search(const string& term) const;
    void show() const;
    void showLine(Entry* source, const Line& line, int rank, int depth, bool expanding[]) const;
    void related(int hops) const;
    void broken() const;
    void authors() const;

    bool blockedToken(const string& word, bool count);
    void warn(const Line& line, int rank);
    int blockedLines(const LineTree& text) const;
    void block(const string& word, bool add);
    void printBlocklist() const;
    void similar(int top, int threshold);
    void fptest(const string& kind, int slots, int hashes, int count) const;

    Id now() const { return tick; }
    void execute(const string& line, std::istream& input, bool script);
    void command(const string& line, std::istream& input, bool script);
    bool runScript(const string& file);
    void finishCheck();
    bool verify(string& reason);
    void performCheck();
    void fuzz(Id seed, int count);

public:
    explicit PaperTrail(std::ostream& output);
    ~PaperTrail();
    void run(std::istream& input, bool script);
    bool runFile(const string& file);
    bool hasFailed() const { return failed; }
};

#endif
