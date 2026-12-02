#include "PaperTrail.h"

static int edgePosition(const Array<Edge>& edges, int slot) {
    for (int i = 0; i < edges.size(); ++i)
        if (edges[i].slot == slot)
            return i;
    return -1;
}

static void changeEdge(Array<Edge>& edges, int slot, int by) {
    int position = edgePosition(edges, slot);
    if (position < 0) {
        if (by > 0)
            edges.push(Edge{slot, by});
        return;
    }
    edges[position].count += by;
    if (edges[position].count == 0)
        edges.remove(position);
}

void Graph::change(int from, int to, int by) {
    changeEdge(adjacency[from].out, to, by);
    changeEdge(adjacency[to].in, from, by);
}

bool Graph::cycle(int from, int to, Array<int>& path) const {
    struct Visit {
        int slot;
        int edge;
    };
    Array<Visit> stack;
    bool seen[documentLimit] = {};
    stack.push(Visit{to, 0});
    seen[to] = true;
    while (!stack.empty()) {
        Visit& visit = stack.back();
        if (visit.slot == from) {
            for (int i = 0; i < stack.size(); ++i)
                path.push(stack[i].slot);
            path.push(to);
            return true;
        }
        const Array<Edge>& successors = outgoing(visit.slot);
        if (visit.edge == successors.size()) {
            stack.pop();
            continue;
        }
        int next = successors[visit.edge++].slot;
        if (!seen[next]) {
            seen[next] = true;
            stack.push(Visit{next, 0});
        }
    }
    return false;
}

static void reorder(Array<Edge>& current, const Array<Edge>& old) {
    Array<Edge> sorted;
    for (int i = 0; i < old.size(); ++i) {
        int at = edgePosition(current, old[i].slot);
        if (at >= 0)
            sorted.push(current[at]);
    }
    for (int i = 0; i < current.size(); ++i)
        if (edgePosition(old, current[i].slot) < 0)
            sorted.push(current[i]);
    current.swap(sorted);
}

void Graph::preserveOrder(const Graph& old) {
    for (int i = 0; i < documentLimit; ++i) {
        reorder(adjacency[i].out, old.adjacency[i].out);
        reorder(adjacency[i].in, old.adjacency[i].in);
    }
}

static bool sameEdges(const Array<Edge>& first, const Array<Edge>& second) {
    if (first.size() != second.size())
        return false;
    for (int i = 0; i < first.size(); ++i) {
        int position = edgePosition(second, first[i].slot);
        if (position < 0 || first[i].count != second[position].count)
            return false;
    }
    return true;
}

bool Graph::sameCounts(const Graph& other) const {
    for (int i = 0; i < documentLimit; ++i)
        if (!sameEdges(outgoing(i), other.outgoing(i)) || !sameEdges(incoming(i), other.incoming(i)))
            return false;
    return true;
}

Entry* PaperTrail::referenceTarget(Entry* source, const string& name) const {
    Entry* target = resolve(name, source->parent);
    return target != nullptr && target->doc != nullptr ? target : nullptr;
}

void PaperTrail::printCycle(const Array<int>& path) const {
    out << "  ";
    for (int i = 0; i < path.size(); ++i) {
        if (i != 0)
            out << " -> ";
        out << displayName(slots[path[i]]);
    }
    out << '\n';
}

bool PaperTrail::buildGraphs(Graph& newLinks, Graph& newEmbeds, Array<int>& cycle) const {
    for (int i = 0; i < documents.size(); ++i) {
        Entry* source = documents[i];
        if (!source->live)
            continue;
        const Array<Reference>& refs = source->doc->references;
        for (int j = 0; j < refs.size(); ++j) {
            Entry* target = referenceTarget(source, refs[j].name);
            if (target == nullptr)
                continue;
            int from = source->doc->slot;
            int to = target->doc->slot;
            if (refs[j].embed && newEmbeds.cycle(from, to, cycle))
                return false;
            Graph& graph = refs[j].embed ? newEmbeds : newLinks;
            graph.change(from, to, refs[j].count);
        }
    }
    return true;
}

bool PaperTrail::updateTopology(Array<int>& cycle) {
    Graph newLinks;
    Graph newEmbeds;
    if (!buildGraphs(newLinks, newEmbeds, cycle))
        return false;
    newLinks.preserveOrder(links);
    newEmbeds.preserveOrder(embeds);
    links = newLinks;
    embeds = newEmbeds;
    return true;
}

static int refPosition(const Array<Reference>& refs, const Reference& ref) {
    for (int i = 0; i < refs.size(); ++i)
        if (refs[i].name == ref.name && refs[i].embed == ref.embed)
            return i;
    return -1;
}

static void changeRef(Array<Reference>& refs, const Reference& ref, int by) {
    int position = refPosition(refs, ref);
    if (position < 0) {
        if (by > 0)
            refs.push(Reference{ref.name, ref.embed, by});
        return;
    }
    refs[position].count += by;
    if (refs[position].count == 0)
        refs.remove(position);
}

void referenceCounts(const string& text, Array<Reference>& result) {
    Array<Reference> found;
    referencesIn(text, found);
    for (int i = 0; i < found.size(); ++i)
        changeRef(result, found[i], 1);
}

static int refCount(const Array<Reference>& refs, const Reference& ref) {
    int position = refPosition(refs, ref);
    return position == -1 ? 0 : refs[position].count;
}

class PendingReferences {
    HashMap<string, int> links;
    HashMap<string, int> embeds;

public:
    Array<Reference> refs;

    void change(const Reference& ref, int delta) {
        if (delta == 0)
            return;
        HashMap<string, int>& positions = ref.embed ? embeds : links;
        int* position = positions.find(ref.name);
        if (position == nullptr) {
            positions.put(ref.name, refs.size());
            refs.push(Reference{ref.name, ref.embed, delta});
        } else {
            Reference& existing = refs[*position];
            existing.count += delta;
            if (existing.count == 0)
                positions.remove(ref.name);
        }
    }
};

bool PaperTrail::prepareReferences(Entry* source, const RingQueue<Operation>& ops, const string& command) {
    int from = source->doc->slot;
    PendingReferences pending;
    const Array<Reference>& original = source->doc->references;
    int differences[2][documentLimit] = {};
    for (int i = 0; i < original.size(); ++i) {
        const Reference& ref = original[i];
        pending.change(ref, ref.count);
        Entry* target = referenceTarget(source, ref.name);
        if (target != nullptr)
            differences[ref.embed][target->doc->slot] -= ref.count;
    }
    for (int i = 0; i < ops.size(); ++i) {
        const Operation& op = ops.get(i);
        Array<Reference> before;
        Array<Reference> after;
        referenceCounts(op.before.text, before);
        referenceCounts(op.after.text, after);
        for (int j = 0; j < before.size(); ++j) {
            const Reference& ref = before[j];
            int change = refCount(after, ref) - ref.count;
            if (change < 0)
                pending.change(ref, change);
        }
        for (int j = 0; j < after.size(); ++j) {
            const Reference& ref = after[j];
            int change = ref.count - refCount(before, ref);
            if (change > 0)
                pending.change(ref, change);
        }
    }

    Array<Reference> saved;
    for (int i = 0; i < pending.refs.size(); ++i) {
        const Reference& ref = pending.refs[i];
        if (ref.count > 0) {
            saved.push(ref);
            Entry* target = referenceTarget(source, ref.name);
            if (target != nullptr)
                differences[ref.embed][target->doc->slot] += ref.count;
        }
    }

    // only references that survive this commit can add an edge to saved text
    Graph trialLinks = links;
    Graph trialEmbeds = embeds;
    for (int to = 0; to < documentLimit; ++to) {
        if (differences[0][to] < 0)
            trialLinks.change(from, to, differences[0][to]);
        if (differences[1][to] < 0)
            trialEmbeds.change(from, to, differences[1][to]);
    }
    for (int i = 0; i < saved.size(); ++i) {
        const Reference& ref = saved[i];
        Entry* target = referenceTarget(source, ref.name);
        if (target == nullptr)
            continue;
        int to = target->doc->slot;
        int& change = differences[ref.embed][to];
        if (change <= 0)
            continue;
        if (ref.embed && edgePosition(trialEmbeds.outgoing(from), to) == -1) {
            Array<int> cycle;
            if (trialEmbeds.cycle(from, to, cycle)) {
                error(command + " rejected, it would create an embed cycle");
                printCycle(cycle);
                return false;
            }
        }
        Graph& graph = ref.embed ? trialEmbeds : trialLinks;
        graph.change(from, to, change);
        change = 0;
    }
    source->doc->references.swap(saved);
    links = trialLinks;
    embeds = trialEmbeds;
    return true;
}

static void wordSet(const string& text, Array<string>& words, HashMap<string, bool>& found) {
    Array<string> scanned;
    tokens(text, scanned);
    for (int i = 0; i < scanned.size(); ++i)
        if (!found.contains(scanned[i])) {
            found.put(scanned[i], true);
            words.push(scanned[i]);
        }
}

void PaperTrail::changeIndex(Id file, const Operation& op) {
    Array<string> oldWords;
    Array<string> newWords;
    HashMap<string, bool> oldSet;
    HashMap<string, bool> newSet;
    wordSet(op.before.text, oldWords, oldSet);
    wordSet(op.after.text, newWords, newSet);
    Id line = op.kind == InsertLine ? op.after.id : op.before.id;
    Posting posting{file, line};
    for (int i = 0; i < oldWords.size(); ++i)
        if (!newSet.contains(oldWords[i]))
            index.remove(oldWords[i], posting);
    for (int i = 0; i < newWords.size(); ++i)
        if (!oldSet.contains(newWords[i]))
            index.add(newWords[i], posting);
}

struct PostingCursor {
    const Array<Posting>* postings;
    int position;

    bool operator<(const PostingCursor& other) const {
        return (*postings)[position] < (*other.postings)[other.position];
    }
};

void PaperTrail::search(const string& term) const {
    bool prefix = !term.empty() && term.back() == '*';
    string word = lowercase(prefix ? term.substr(0, term.size() - 1) : term);
    if (!allAlnum(word)) {
        error("search takes one word or a prefix ending in *");
        return;
    }

    bool passed[documentLimit] = {};
    int total = 0;
    int passes = 0;
    MinHeap<PostingCursor> lists;
    if (!prefix) {
        for (int i = 0; i < documents.size(); ++i) {
            Entry* entry = documents[i];
            if (entry->live) {
                ++total;
                if (entry->doc->head->filter.has(word)) {
                    passed[entry->doc->slot] = true;
                    ++passes;
                }
            }
        }
        if (passes > 0) {
            const Array<Posting>* found = index.find(word);
            if (found != nullptr)
                lists.push(PostingCursor{found, 0});
        }
    } else {
        Index::Node* leaf = index.leafFor(word);
        bool done = false;
        while (leaf != nullptr && !done) {
            for (int i = 0; i < leaf->count; ++i) {
                const string& key = leaf->keys[i];
                if (key < word)
                    continue;
                if (key.compare(0, word.size(), word) != 0) {
                    done = true;
                    break;
                }
                lists.push(PostingCursor{&leaf->postings[i], 0});
            }
            leaf = leaf->next;
        }
    }

    int matches = 0;
    int matchedDocs = 0;
    Id previousDoc = 0;
    Posting previous;
    while (lists.size() > 0) {
        PostingCursor cursor = lists.pop();
        Posting posting = (*cursor.postings)[cursor.position++];
        if (cursor.position < cursor.postings->size())
            lists.push(cursor);
        if (posting == previous)
            continue;
        previous = posting;
        Entry* entry = files.get(posting.file);
        if (entry == nullptr || !entry->live || (!prefix && !passed[entry->doc->slot]))
            continue;
        LineNode* node = entry->doc->text.find(posting.line);
        if (node == nullptr)
            continue;
        ++matches;
        if (previousDoc != posting.file) {
            ++matchedDocs;
            previousDoc = posting.file;
        }
        out << displayName(entry) << ':' << LineTree::rank(node) << " [" << node->line.author
            << "] " << node->line.text << '\n';
    }
    if (matches == 0) {
        out << "no matches\n";
        return;
    }
    out << matches << (matches == 1 ? " match in " : " matches in ")
        << matchedDocs << (matchedDocs == 1 ? " document (" : " documents (");
    if (prefix)
        out << "bloom: skipped for prefix queries)\n";
    else
        out << "bloom: " << passes << " of " << total << " documents passed)\n";
}

void PaperTrail::showLine(Entry* source, const Line& line, int rank, int depth, bool expanding[]) const {
    string padding(depth * 4, ' ');
    if (depth == 0)
        out << rank << ' ';
    out << padding << '[' << line.author << "] " << line.text << '\n';
    if (depth == 8)
        return;
    Array<Reference> found;
    referencesIn(line.text, found);
    for (int i = 0; i < found.size(); ++i) {
        if (!found[i].embed)
            continue;
        Entry* target = referenceTarget(source, found[i].name);
        if (target == nullptr)
            continue;
        int slot = target->doc->slot;
        if (expanding[slot]) {
            out << padding << "    [embed cycle skipped]\n";
            continue;
        }
        expanding[slot] = true;
        for (LineNode* node = target->doc->text.first(); node != nullptr; node = LineTree::next(node))
            showLine(target, node->line, 0, depth + 1, expanding);
        expanding[slot] = false;
    }
}

void PaperTrail::show() const {
    const Document& doc = *current->doc;
    bool expanding[documentLimit] = {};
    expanding[doc.slot] = true;
    int rank = 0;
    for (LineNode* node = doc.text.first(); node != nullptr; node = LineTree::next(node))
        showLine(current, node->line, ++rank, 0, expanding);
    out << current->name << " | head c" << doc.head->id << " | " << doc.text.size()
        << " lines | staged " << doc.staged.size() << " | links out " << links.outgoing(doc.slot).size()
        << " | backlinks " << links.incoming(doc.slot).size()
        << " | blocked " << blockedLines(doc.text) << '\n';
}

void PaperTrail::related(int hops) const {
    struct Visit {
        int slot;
        int distance;
    };
    RingQueue<Visit> queue;
    bool seen[documentLimit] = {};
    seen[current->doc->slot] = true;
    queue.push(Visit{current->doc->slot, 0});
    while (!queue.empty()) {
        Visit visit = queue.pop();
        if (visit.distance != 0)
            out << visit.distance << ' ' << displayName(slots[visit.slot]) << '\n';
        if (visit.distance >= hops)
            continue;
        const Array<Edge>& neighbors = links.outgoing(visit.slot);
        for (int i = 0; i < neighbors.size(); ++i) {
            int next = neighbors[i].slot;
            if (!seen[next]) {
                seen[next] = true;
                queue.push(Visit{next, visit.distance + 1});
            }
        }
    }
}

void PaperTrail::broken() const {
    for (int i = 0; i < documents.size(); ++i) {
        Entry* entry = documents[i];
        if (!entry->live)
            continue;
        const Array<Reference>& refs = entry->doc->references;
        for (int j = 0; j < refs.size(); ++j)
            if (referenceTarget(entry, refs[j].name) == nullptr)
                out << displayName(entry) << " -> " << refs[j].name
                    << (refs[j].embed ? " (embed)\n" : " (link)\n");
    }
}

void PaperTrail::authors() const {
    Array<string> order;
    HashMap<string, int> counts;
    for (LineNode* node = current->doc->text.first(); node != nullptr; node = LineTree::next(node)) {
        const string& author = node->line.author;
        int count = counts.get(author);
        if (count == 0)
            order.push(author);
        counts.put(author, count + 1);
    }
    for (int i = 0; i < order.size(); ++i) {
        int count = counts.get(order[i]);
        out << order[i] << ' ' << count << (count == 1 ? " line\n" : " lines\n");
    }
}
