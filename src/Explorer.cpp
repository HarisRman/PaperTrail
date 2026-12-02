#include "PaperTrail.h"
#include "DataStructures/StableSort.h"
#include <iomanip>

static string childPath(const Entry* parent, const string& name) {
    return parent->parent == nullptr ? "/" + name : parent->path + "/" + name;
}

PaperTrail::PaperTrail(std::ostream& output) : out(output) {
    root = new Entry;
    root->identity = nextEntry++;
    root->name = "root";
    root->path = "/";
    paths.put("/", root);
    entries.put(root->identity, root);
    folder = root;
}

PaperTrail::~PaperTrail() {
    for (int i = 0; i < bin.size(); ++i)
        destroyEntry(bin[i].entry);
    destroyEntry(root);
}

void PaperTrail::error(const string& message) const {
    out << "error: " << message << '\n';
}

bool PaperTrail::requireDocument() const {
    if (current != nullptr)
        return true;
    error("no document is open");
    return false;
}

Entry* PaperTrail::resolve(const string& path, Entry* start) const {
    if (path.empty())
        return nullptr;
    if (path[0] == '/') {
        Entry* absolute = paths.get(path);
        if (absolute != nullptr)
            return absolute;
        start = root;
    } else if (path.find('/') == string::npos && path != "..") {
        return paths.get(childPath(start, path));
    }

    string::size_type first = path[0] == '/' ? 1 : 0;
    while (first < path.size() && start != nullptr) {
        if (start->doc != nullptr)
            return nullptr;
        string::size_type end = path.find('/', first);
        if (end == string::npos)
            end = path.size();
        string part = path.substr(first, end - first);
        if (part == "..")
            start = start->parent;
        else if (!part.empty())
            start = paths.get(childPath(start, part));
        first = end + 1;
    }
    return start;
}

Entry* PaperTrail::requirePath(const string& path) const {
    Entry* entry = resolve(path, folder);
    if (entry == nullptr)
        error(path + " does not exist");
    return entry;
}

Entry* PaperTrail::requireFile(const string& path) const {
    Entry* entry = requirePath(path);
    if (entry != nullptr && entry->doc == nullptr) {
        error(entry->name + " is a folder, not a document");
        return nullptr;
    }
    return entry;
}

bool PaperTrail::checkName(const string& name, Entry* parent) const {
    bool valid = !name.empty() && name.size() <= 32 && name != "..";
    for (char c : name)
        if (!alnum(c) && c != '.' && c != '_' && c != '-')
            valid = false;
    if (!valid) {
        error("invalid name \"" + name + "\"");
        return false;
    }
    if (paths.contains(childPath(parent, name))) {
        error(name + " already exists in " + parent->path);
        return false;
    }
    return true;
}

Entry* PaperTrail::createEntry(const string& name, Entry* parent, bool document) {
    Entry* entry = new Entry;
    entry->identity = nextEntry++;
    entry->name = name;
    entry->parent = parent;
    entry->path = childPath(parent, name);
    parent->children.push(entry);
    paths.put(entry->path, entry);
    entries.put(entry->identity, entry);
    if (document) {
        Document* doc = new Document;
        doc->id = nextFile++;
        doc->modified = now();
        int slot = 0;
        while (slots[slot] != nullptr)
            ++slot;
        slots[slot] = entry;
        doc->slot = slot;
        entry->doc = doc;
        documents.push(entry);
        files.put(doc->id, entry);
    }
    return entry;
}

void PaperTrail::destroyEntry(Entry* entry) {
    for (int i = 0; i < entry->children.size(); ++i)
        destroyEntry(entry->children[i]);
    if (entry->doc != nullptr) {
        Document* doc = entry->doc;
        slots[doc->slot] = nullptr;
        files.remove(doc->id);
        for (int i = 0; i < documents.size(); ++i)
            if (documents[i] == entry) {
                documents.remove(i);
                break;
            }
        release(doc->head);
        delete doc;
    }
    if (entry->live)
        paths.remove(entry->path);
    entries.remove(entry->identity);
    delete entry;
}

void PaperTrail::setLive(Entry* entry, Entry* parent, bool live) {
    if (entry->live)
        paths.remove(entry->path);
    entry->live = live;
    entry->parent = parent;
    if (live) {
        entry->path = childPath(parent, entry->name);
        paths.put(entry->path, entry);
    }
    for (int i = 0; i < entry->children.size(); ++i)
        setLive(entry->children[i], entry, live);
}

void PaperTrail::detach(Entry* entry) {
    Array<Entry*>& siblings = entry->parent->children;
    for (int i = 0; i < siblings.size(); ++i)
        if (siblings[i] == entry) {
            siblings.remove(i);
            return;
        }
}

int PaperTrail::countDocuments(Entry* entry) const {
    int count = entry->doc != nullptr ? 1 : 0;
    for (int i = 0; i < entry->children.size(); ++i)
        count += countDocuments(entry->children[i]);
    return count;
}

Entry* PaperTrail::firstStaged(Entry* entry) const {
    if (entry->doc != nullptr && !entry->doc->staged.empty())
        return entry;
    for (int i = 0; i < entry->children.size(); ++i) {
        Entry* staged = firstStaged(entry->children[i]);
        if (staged != nullptr)
            return staged;
    }
    return nullptr;
}

struct ListingOrder {
    string key;
    bool descending;

    int group(const Entry* entry) const {
        if (entry->doc == nullptr)
            return 1;
        return entry->doc->starred ? 0 : 2;
    }

    bool operator()(const Entry* a, const Entry* b) const {
        if (group(a) != group(b))
            return group(a) < group(b);
        if (a->doc == nullptr)
            return lowercase(a->name) < lowercase(b->name);
        if (descending) {
            const Entry* oldA = a;
            a = b;
            b = oldA;
        }
        if (key == "size")
            return a->doc->text.byteCount() < b->doc->text.byteCount();
        if (key == "modified")
            return a->doc->modified < b->doc->modified;
        if (key == "ext")
            return lowercase(extension(a->name)) < lowercase(extension(b->name));
        return lowercase(a->name) < lowercase(b->name);
    }
};

void PaperTrail::list(const string& key, bool descending) const {
    Array<Entry*> sorted = folder->children;
    stableSort(sorted, ListingOrder{key, descending});
    for (int i = 0; i < sorted.size(); ++i) {
        Entry* entry = sorted[i];
        Document* doc = entry->doc;
        if (doc == nullptr) {
            out << "  " << entry->name << "/\n";
        } else {
            out << (doc->starred ? "* " : "  ") << std::left << std::setw(17) << entry->name
                << std::setw(17) << (std::to_string(doc->text.size()) + " lines")
                << std::setw(9) << (std::to_string(doc->text.byteCount()) + " B")
                << "t=" << doc->modified << std::right << '\n';
        }
    }
}

void PaperTrail::removeEntry(Entry* entry) {
    if (entry == root) {
        error("cannot remove the root");
        return;
    }
    Entry* staged = firstStaged(entry);
    if (staged != nullptr) {
        error(staged->name + " has staged changes; save or discard first");
        return;
    }
    Entry* parent = entry->parent;
    BinItem item{nextBin++, entry, parent->identity, parent->path};
    detach(entry);
    setLive(entry, nullptr, false);
    if (!folder->live) {
        folder = parent;
        current = nullptr;
    } else if (current != nullptr && !current->live) {
        current = nullptr;
    }
    bin.push(item);
    Array<int> cycle;
    updateTopology(cycle);
    out << "moved " << entry->name << (entry->doc == nullptr ? "/" : "")
        << " to the recycle bin as item " << item.number << '\n';
}

void PaperTrail::restore(int number) {
    int position = 0;
    while (position < bin.size() && bin[position].number != number)
        ++position;
    if (position == bin.size()) {
        error("the bin has no item " + std::to_string(number));
        return;
    }
    BinItem item = bin[position];
    Entry* parent = entries.get(item.parent);
    bool fallback = parent == nullptr || !parent->live;
    if (fallback)
        parent = root;
    Entry* entry = item.entry;
    string oldName = entry->name;
    string suffix = entry->doc == nullptr ? "" : extension(oldName);
    string stem = oldName.substr(0, oldName.size() - suffix.size());
    while (paths.contains(childPath(parent, entry->name))) {
        stem += "_restored";
        entry->name = stem + suffix;
    }
    bool renamed = entry->name != oldName;
    setLive(entry, parent, true);
    Array<int> cycle;
    if (!updateTopology(cycle)) {
        error("restore rejected, it would create an embed cycle");
        printCycle(cycle);
        setLive(entry, nullptr, false);
        entry->name = oldName;
        return;
    }
    int child = 0;
    while (child < parent->children.size() && parent->children[child]->identity < entry->identity)
        ++child;
    parent->children.insert(child, entry);
    bin.remove(position);
    out << "restored " << entry->path;
    if (fallback && renamed)
        out << " (its folder is not available; " << oldName << " was taken)";
    else if (fallback)
        out << " (its folder " << item.from << " is not available)";
    else if (renamed)
        out << " (" << oldName << " was taken)";
    out << '\n';
}

void PaperTrail::listBin() const {
    if (bin.empty()) {
        out << "the bin is empty\n";
        return;
    }
    for (int i = 0; i < bin.size(); ++i) {
        const BinItem& item = bin[i];
        const Entry* entry = item.entry;
        out << item.number << ' ' << entry->name;
        if (entry->doc == nullptr)
            out << '/';
        out << " from " << item.from;
        if (entry->doc == nullptr)
            out << " (" << countDocuments(item.entry) << " documents)";
        out << '\n';
    }
}

void PaperTrail::emptyBin() {
    struct Purge {
        string token;
        Posting posting;
    };
    Array<Purge> removals;
    // collect removals first since deleting a key can remove its leaf
    for (Index::Node* leaf = index.leafFor(""); leaf != nullptr; leaf = leaf->next)
        for (int i = 0; i < leaf->count; ++i)
            for (int j = 0; j < leaf->postings[i].size(); ++j) {
                Posting posting = leaf->postings[i][j];
                if (!files.get(posting.file)->live)
                    removals.push(Purge{leaf->keys[i], posting});
            }
    for (int i = 0; i < removals.size(); ++i)
        index.remove(removals[i].token, removals[i].posting);
    int freed = 0;
    int items = bin.size();
    for (int i = 0; i < items; ++i) {
        freed += countDocuments(bin[i].entry);
        destroyEntry(bin[i].entry);
    }
    bin.clear();
    out << "emptied the bin: " << items << (items == 1 ? " item" : " items")
        << " deleted permanently, " << freed << (freed == 1 ? " document" : " documents")
        << " freed\n";
}

string PaperTrail::displayName(const Entry* entry) const {
    return entry->parent == folder ? entry->name : entry->path;
}

string PaperTrail::prompt() const {
    Array<string> segments;
    Entry* last = current == nullptr ? folder : current;
    for (Entry* entry = last; entry != root; entry = entry->parent)
        segments.push(entry->name);
    string result = "root";
    for (int i = segments.size() - 1; i >= 0; --i)
        result += " > " + segments[i];
    if (result.size() > 40) {
        string tail = " > " + segments[0];
        for (int i = 1; i < segments.size(); ++i) {
            if (10 + 3 + segments[i].size() + tail.size() > 40)
                break;
            tail = " > " + segments[i] + tail;
        }
        result = "root > ..." + tail;
    }
    return result + " $ ";
}
