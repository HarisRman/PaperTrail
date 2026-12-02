#include "PaperTrail.h"
#include "DataStructures/Stack.h"

Commit* PaperTrail::makeCommit(Commit* first, Commit* second, RingQueue<Operation>* ops) {
    Commit* commit = new Commit;
    commit->id = nextCommit++;
    commit->tick = now();
    commit->parent1 = first;
    commit->parent2 = second;
    if (first == nullptr) {
        commit->filter.reset(4096 * 8, 3);
    } else {
        ++first->references;
        commit->depth = first->depth + 1;
        commit->filter = first->filter;
    }
    if (second != nullptr) {
        ++second->references;
        if (second->depth >= commit->depth)
            commit->depth = second->depth + 1;
        commit->filter.combine(second->filter);
    }
    if (ops != nullptr) {
        commit->ops.swap(*ops);
        for (int i = 0; i < commit->ops.size(); ++i) {
            Array<string> words;
            tokens(commit->ops.get(i).after.text, words);
            for (int j = 0; j < words.size(); ++j)
                commit->filter.add(words[j]);
        }
    }
    commits.put(commit->id, commit);
    return commit;
}

void PaperTrail::release(Commit* commit) {
    if (commit == nullptr)
        return;
    Stack<Commit*> pending;
    pending.push(commit);
    while (!pending.empty()) {
        Commit* next = pending.pop();
        if (--next->references != 0)
            continue;
        if (next->parent1 != nullptr)
            pending.push(next->parent1);
        if (next->parent2 != nullptr)
            pending.push(next->parent2);
        commits.remove(next->id);
        delete next;
    }
}

void PaperTrail::setHead(Document& doc, Commit* head) {
    ++head->references;
    release(doc.head);
    doc.head = head;
}

void PaperTrail::stamp(Commit* head, Id stampId, bool first, Array<Commit*>& visited) {
    Stack<Commit*> pending;
    pending.push(head);
    while (!pending.empty()) {
        Commit* commit = pending.pop();
        Id& marked = first ? commit->firstStamp : commit->secondStamp;
        if (marked == stampId)
            continue;
        marked = stampId;
        visited.push(commit);
        if (commit->parent2 != nullptr)
            pending.push(commit->parent2);
        if (commit->parent1 != nullptr)
            pending.push(commit->parent1);
    }
}

Commit* PaperTrail::ancestors(Commit* a, Commit* b, Array<Commit*>& first, Array<Commit*>& second) {
    ++traversal;
    stamp(a, traversal, true, first);
    stamp(b, traversal, false, second);
    Commit* best = nullptr;
    for (int i = 0; i < first.size(); ++i) {
        Commit* commit = first[i];
        if (commit->secondStamp != traversal)
            continue;
        if (best == nullptr || commit->depth > best->depth
            || (commit->depth == best->depth && commit->id < best->id))
            best = commit;
    }
    return best;
}

void PaperTrail::log(const Document& doc) const {
    for (Commit* commit = doc.head; commit != nullptr; commit = commit->parent1) {
        out << 'c' << commit->id << " t=" << commit->tick << " depth " << commit->depth;
        if (commit->parent1 == nullptr) {
            out << " root\n";
            continue;
        }
        out << " ops " << commit->ops.size();
        if (commit->parent2 != nullptr)
            out << " merges c" << commit->parent2->id;
        if (!commit->ops.empty()) {
            out << " authors ";
            HashMap<string, bool> seen;
            bool first = true;
            for (int i = 0; i < commit->ops.size(); ++i) {
                const string& author = commit->ops.get(i).author;
                if (seen.contains(author))
                    continue;
                seen.put(author, true);
                if (!first)
                    out << ", ";
                out << author;
                first = false;
            }
        }
        out << '\n';
    }
}

void PaperTrail::view(Document& doc, const string& id) const {
    Id parsed = 0;
    if (id.size() <= 1 || id[0] != 'c' || !unsignedNumber(id.substr(1), parsed))
        parsed = 0;
    Commit* commit = commits.get(parsed);
    Commit* parent = doc.head;
    while (parent != nullptr && parent != commit)
        parent = parent->parent1;
    if (parent == nullptr) {
        error(id + " is not in the first-parent history of " + current->name);
        return;
    }
    LineTree oldText;
    replay(commit, oldText);
    out << "view c" << commit->id << " (read-only, " << oldText.size() << " lines)\n";
    int rank = 0;
    for (LineNode* node = oldText.first(); node != nullptr; node = LineTree::next(node))
        out << ++rank << " [" << node->line.author << "] " << node->line.text << '\n';
}

void PaperTrail::fork(Entry* source, const string& name) {
    Document& original = *source->doc;
    if (!original.staged.empty()) {
        error(source->name + " has staged changes; save or discard first");
        return;
    }
    if (!checkName(name, source->parent))
        return;
    if (documents.size() == documentLimit) {
        error("limit of 50 documents reached");
        return;
    }
    Entry* entry = createEntry(name, source->parent, true);
    Document& doc = *entry->doc;
    doc.text.copyFrom(original.text);
    doc.references = original.references;
    Array<int> cycle;
    if (!updateTopology(cycle)) {
        error("fork rejected, it would create an embed cycle");
        printCycle(cycle);
        detach(entry);
        destroyEntry(entry);
        --nextFile;
        --nextEntry;
        return;
    }
    setHead(doc, original.head);
    for (LineNode* node = doc.text.first(); node != nullptr; node = LineTree::next(node)) {
        Operation op;
        op.after = node->line;
        changeIndex(doc.id, op);
    }
    out << "created " << name << " (F" << doc.id << ") as a fork of "
        << source->name << " at c" << doc.head->id << '\n';
}

static void printAhead(std::ostream& out, const string& name, const Array<Commit*>& commits,
                       Id stampId, bool first) {
    Array<Id> ahead;
    for (int i = 0; i < commits.size(); ++i) {
        Commit* commit = commits[i];
        Id opposite = first ? commit->secondStamp : commit->firstStamp;
        if (opposite != stampId)
            ahead.push(commit->id);
    }
    out << name << " is " << ahead.size() << (ahead.size() == 1 ? " commit" : " commits") << " ahead";
    for (int i = 0; i < ahead.size(); ++i)
        out << (i == 0 ? " (c" : ", c") << ahead[i];
    if (!ahead.empty())
        out << ')';
    out << '\n';
}

void PaperTrail::common(Entry* first, Entry* second) {
    Array<Commit*> a;
    Array<Commit*> b;
    Commit* lca = ancestors(first->doc->head, second->doc->head, a, b);
    if (lca == nullptr) {
        error(first->name + " and " + second->name + " share no common ancestor");
        return;
    }
    out << "common ancestor: c" << lca->id << " (depth " << lca->depth << ")\n";
    printAhead(out, first->name, a, traversal, true);
    printAhead(out, second->name, b, traversal, false);
}

void PaperTrail::save() {
    Document& doc = *current->doc;
    if (doc.staged.empty()) {
        out << "nothing to save\n";
        return;
    }
    if (!prepareReferences(current, doc.staged, "save"))
        return;
    int count = doc.staged.size();
    for (int i = 0; i < count; ++i)
        changeIndex(doc.id, doc.staged.get(i));
    setHead(doc, makeCommit(doc.head, nullptr, &doc.staged));
    doc.modified = now();
    out << "saved c" << doc.head->id << " (" << count << (count == 1 ? " op" : " ops") << ")\n";
}

void PaperTrail::discard() {
    Document& doc = *current->doc;
    int count = doc.staged.size();
    if (count == 0) {
        out << "nothing to discard\n";
        return;
    }
    for (int i = count - 1; i >= 0; --i)
        reverse(doc.text, doc.staged.get(i));
    doc.staged.clear();
    out << "discarded " << count << (count == 1 ? " staged op\n" : " staged ops\n");
}

static Id beforeRank(const LineTree& tree, int rank) {
    return rank == 1 ? 0 : tree.select(rank - 1)->line.id;
}

void PaperTrail::edit(const string& author, const string& command, int rank, const string& value) {
    Document& doc = *current->doc;
    int lines = doc.text.size();
    bool inserting = command == "add" || command == "insert" || command == "embed";
    string text = value;
    if (command == "embed") {
        Entry* target = referenceTarget(current, text);
        if (target != nullptr) {
            Array<int> cycle;
            if (embeds.cycle(doc.slot, target->doc->slot, cycle)) {
                error("embed rejected, it would create a cycle");
                printCycle(cycle);
                return;
            }
        }
        string markup = "{{embed:" + text + "}}";
        Array<Reference> found;
        referencesIn(markup, found);
        if (found.size() != 1 || found[0].name != text) {
            error("invalid name \"" + text + "\"");
            return;
        }
        text = markup;
    }
    if (command == "add" || command == "embed")
        rank = lines + 1;
    if (rank < 1 || rank > lines + (inserting ? 1 : 0)) {
        if (inserting)
            error("cannot insert at line " + std::to_string(rank) + " (the document has "
                + std::to_string(lines) + " lines; use 1 to " + std::to_string(lines + 1) + ")");
        else
            error("line " + std::to_string(rank) + " does not exist (the document has "
                + std::to_string(lines) + " lines)");
        return;
    }
    if (inserting && lines == lineLimit) {
        error("limit of 5000 lines per document reached");
        return;
    }
    if (textLength(text) > 200) {
        error("line text is longer than 200 characters");
        return;
    }

    Operation op;
    op.author = author;
    Id lineId;
    if (inserting) {
        lineId = nextLine++;
        op.anchor = beforeRank(doc.text, rank);
        op.after = Line{lineId, text, author};
    } else {
        op.before = doc.text.select(rank)->line;
        lineId = op.before.id;
        if (command == "delete") {
            op.kind = DeleteLine;
            op.anchor = beforeRank(doc.text, rank);
        } else {
            op.kind = EditLine;
            op.after = Line{lineId, text, author};
        }
    }
    apply(doc.text, op);
    doc.staged.push(op);
    out << "staged " << operationName(op.kind) << "(L" << lineId << ")\n";
    if (op.kind != DeleteLine)
        warn(op.after, rank);
}

static string conflictAnswer(std::ostream& out, std::istream& input, bool script,
                             const Operation& op, const LineNode* line) {
    out << "conflict on L" << op.before.id << " (";
    if (op.kind == DeleteLine)
        out << "delete vs edit";
    else if (line == nullptr)
        out << "edit vs delete";
    else
        out << "edit vs edit";
    out << ")\n  current : ";
    if (line == nullptr)
        out << "(deleted)";
    else
        out << '"' << line->line.text << '"';
    out << "\n  incoming: ";
    if (op.kind == DeleteLine)
        out << "(deleted)";
    else
        out << '"' << op.after.text << '"';
    out << "\nchoose keep or take (or abort): " << std::flush;
    string answer;
    while (std::getline(input, answer)) {
        if (script)
            out << answer << '\n';
        answer = trimmed(answer);
        if (answer == "keep" || answer == "take" || answer == "abort")
            return answer;
        out << "choose keep, take or abort: " << std::flush;
    }
    if (script)
        out << '\n';
    return "abort";
}

struct Touch {
    EditKind kind = EditLine;
    Id anchor = 0;
};

void PaperTrail::merge(Entry* inputEntry, Entry* outputEntry, std::istream& input, bool script) {
    Document& incoming = *inputEntry->doc;
    Document& target = *outputEntry->doc;
    if (&target == &incoming) {
        error("a document cannot be merged into itself");
        return;
    }
    if (!incoming.staged.empty() || !target.staged.empty()) {
        Entry* staged = !incoming.staged.empty() ? inputEntry : outputEntry;
        error(staged->name + " has staged changes; save or discard first");
        return;
    }
    Array<Commit*> ours;
    Array<Commit*> theirs;
    Commit* lca = ancestors(target.head, incoming.head, ours, theirs);
    if (incoming.head->firstStamp == traversal) {
        out << "already up to date\n";
        return;
    }
    if (lca == nullptr) {
        error(outputEntry->name + " and " + inputEntry->name + " share no common ancestor");
        return;
    }

    HashMap<Id, Touch> touched;
    for (Commit* commit = target.head; commit->secondStamp != traversal; commit = commit->parent1) {
        for (int i = commit->ops.size() - 1; i >= 0; --i) {
            const Operation& op = commit->ops.get(i);
            if (op.kind != InsertLine && !touched.contains(op.before.id))
                touched.put(op.before.id, Touch{op.kind, op.anchor});
        }
    }
    Stack<Commit*> pending;
    for (Commit* commit = incoming.head; commit->firstStamp != traversal; commit = commit->parent1)
        pending.push(commit);

    LineTree result;
    result.copyFrom(target.text);
    HashMap<Id, string> answers;
    RingQueue<Operation> applied;
    Array<int> warningRanks;
    Array<string> notes;
    int skipped = 0;
    int kept = 0;
    while (!pending.empty()) {
        Commit* commit = pending.pop();
        for (int i = 0; i < commit->ops.size(); ++i) {
            Operation op = commit->ops.get(i);
            Id id = op.kind == InsertLine ? op.after.id : op.before.id;
            LineNode* line = result.find(id);
            Touch* touch = touched.find(id);
            if ((op.kind == InsertLine && line != nullptr)
                || (op.kind == DeleteLine && line == nullptr)
                || (op.kind == EditLine && line == nullptr && touch == nullptr)
                || (op.kind == EditLine && line != nullptr && line->line.text == op.after.text)) {
                ++skipped;
                continue;
            }

            string decision = answers.get(id);
            if (decision.empty() && op.kind != InsertLine && touch != nullptr) {
                decision = conflictAnswer(out, input, script, op, line);
                if (decision == "abort") {
                    out << "merge aborted, nothing changed\n";
                    return;
                }
                answers.put(id, decision);
            }
            if (decision == "keep") {
                ++kept;
                continue;
            }

            if (op.kind == InsertLine && op.anchor != 0 && result.find(op.anchor) == nullptr) {
                notes.push("note: L" + std::to_string(id) + " appended at the end because its anchor L"
                    + std::to_string(op.anchor) + " no longer exists");
                op.anchor = beforeRank(result, result.size() + 1);
            } else if (op.kind == EditLine && line == nullptr) {
                op.kind = InsertLine;
                op.anchor = touch->anchor;
                if (op.anchor != 0 && result.find(op.anchor) == nullptr)
                    op.anchor = beforeRank(result, result.size() + 1);
                op.before = Line();
            } else if (line != nullptr) {
                op.before = line->line;
                if (op.kind == DeleteLine)
                    op.anchor = beforeRank(result, LineTree::rank(line));
            }
            apply(result, op);
            applied.push(op);
            warningRanks.push(op.kind == DeleteLine ? 0 : LineTree::rank(result.find(id)));
        }
    }

    if (result.size() > lineLimit) {
        error("merge would exceed 5000 lines; nothing changed");
        return;
    }
    if (!prepareReferences(outputEntry, applied, "merge"))
        return;
    target.text.swap(result);
    int count = applied.size();
    for (int i = 0; i < count; ++i) {
        const Operation& op = applied.get(i);
        changeIndex(target.id, op);
        if (warningRanks[i] != 0)
            warn(op.after, warningRanks[i]);
    }
    setHead(target, makeCommit(target.head, incoming.head, &applied));
    target.modified = now();
    for (int i = 0; i < notes.size(); ++i)
        out << notes[i] << '\n';
    out << "merged " << inputEntry->name << " into " << outputEntry->name << " as c" << target.head->id
        << ": " << count << " applied, " << skipped << " skipped, " << kept << " kept, "
        << notes.size() << " noted\n";
}
