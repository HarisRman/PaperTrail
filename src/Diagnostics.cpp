#include "PaperTrail.h"
#include <fstream>
#include <streambuf>

bool PaperTrail::verify(string& reason) {
    Array<Id> commitIds;
    commits.keys(commitIds);
    for (int i = 0; i < commitIds.size(); ++i)
        commits.get(commitIds[i])->expectedReferences = 0;

    for (int i = 0; i < commitIds.size(); ++i) {
        Commit* commit = commits.get(commitIds[i]);
        Commit* parents[] = {commit->parent1, commit->parent2};
        int depth = 0;
        for (int j = 0; j < 2; ++j) {
            Commit* parent = parents[j];
            if (parent != nullptr) {
                if (parent->id >= commit->id || commits.get(parent->id) != parent) {
                    reason = "commit-dag: invalid parent of c" + std::to_string(commit->id);
                    return false;
                }
                if (parent->depth >= depth)
                    depth = parent->depth + 1;
                ++parent->expectedReferences;
            }
        }
        if (depth != commit->depth || (commit->parent1 == nullptr && commit->parent2 != nullptr)) {
            reason = "commit-depth: c" + std::to_string(commit->id);
            return false;
        }
    }

    if (!index.valid()) {
        reason = "bplus: invalid node or leaf chain";
        return false;
    }
    Graph expectedLinks;
    Graph expectedEmbeds;
    Id expectedPostings = 0;
    for (int i = 0; i < documents.size(); ++i) {
        Entry* entry = documents[i];
        Document& doc = *entry->doc;
        if (!doc.text.valid(reason)) {
            reason += " in " + entry->name;
            return false;
        }
        if (doc.head == nullptr || commits.get(doc.head->id) != doc.head) {
            reason = "document-head: " + entry->name;
            return false;
        }
        ++doc.head->expectedReferences;

        LineTree saved;
        replay(doc.head, saved);
        HashMap<string, int> linkCounts;
        HashMap<string, int> embedCounts;
        for (LineNode* node = saved.first(); node != nullptr; node = LineTree::next(node)) {
            Array<string> words;
            tokens(node->line.text, words);
            HashMap<string, bool> seen;
            for (int j = 0; j < words.size(); ++j) {
                const string& word = words[j];
                if (seen.contains(word))
                    continue;
                seen.put(word, true);
                if (!doc.head->filter.has(word)) {
                    reason = "commit-bloom: " + entry->name + " is missing " + word;
                    return false;
                }
                const Array<Posting>* postings = index.find(word);
                Posting posting{doc.id, node->line.id};
                if (postings == nullptr) {
                    reason = "index-postings: missing token " + word;
                    return false;
                }
                int position = postingPosition(*postings, posting);
                if (position == postings->size() || !((*postings)[position] == posting)) {
                    reason = "index-postings: " + entry->name + " is missing " + word;
                    return false;
                }
                ++expectedPostings;
            }

            Array<Reference> refs;
            referencesIn(node->line.text, refs);
            for (int j = 0; j < refs.size(); ++j) {
                const Reference& ref = refs[j];
                HashMap<string, int>& counts = ref.embed ? embedCounts : linkCounts;
                counts.put(ref.name, counts.get(ref.name) + 1);
                if (!entry->live)
                    continue;
                Entry* target = referenceTarget(entry, ref.name);
                if (target == nullptr)
                    continue;
                if (ref.embed) {
                    Array<int> cycle;
                    if (expectedEmbeds.cycle(doc.slot, target->doc->slot, cycle)) {
                        reason = "embed-cycle: " + entry->name;
                        return false;
                    }
                    expectedEmbeds.change(doc.slot, target->doc->slot, 1);
                } else {
                    expectedLinks.change(doc.slot, target->doc->slot, 1);
                }
            }
        }
        if (doc.references.size() != linkCounts.size() + embedCounts.size()) {
            reason = "reference-counts: " + entry->name;
            return false;
        }
        for (int j = 0; j < doc.references.size(); ++j) {
            const Reference& ref = doc.references[j];
            HashMap<string, int>& counts = ref.embed ? embedCounts : linkCounts;
            if (counts.get(ref.name) != ref.count) {
                reason = "reference-counts: " + entry->name + " -> " + ref.name;
                return false;
            }
            counts.remove(ref.name);
        }
    }
    Id actualPostings = 0;
    for (Index::Node* leaf = index.leafFor(""); leaf != nullptr; leaf = leaf->next)
        for (int i = 0; i < leaf->count; ++i)
            actualPostings += static_cast<Id>(leaf->postings[i].size());
    if (actualPostings != expectedPostings) {
        reason = "index-postings: unexpected postings";
        return false;
    }
    for (int i = 0; i < commitIds.size(); ++i) {
        Commit* commit = commits.get(commitIds[i]);
        if (commit->references != commit->expectedReferences || commit->references <= 0) {
            reason = "commit-refs: c" + std::to_string(commit->id);
            return false;
        }
    }
    if (!links.sameCounts(expectedLinks) || !embeds.sameCounts(expectedEmbeds)) {
        reason = "graph-counts: saved references and adjacency lists differ";
        return false;
    }
    if (!blockFilter.valid()) {
        reason = "blocklist-bloom: counter exceeds 15";
        return false;
    }
    Array<string> blocked;
    blockWords.keys(blocked);
    for (int i = 0; i < blocked.size(); ++i)
        if (!blockFilter.has(blocked[i])) {
            reason = "blocklist-bloom: missing " + blocked[i];
            return false;
        }
    return true;
}

void PaperTrail::performCheck() {
    string reason;
    if (!verify(reason)) {
        out << "INVARIANT FAILED: " << reason << '\n';
        failed = true;
        stopped = true;
    } else {
        ++checked;
    }
}

class Random {
    Id state;

public:
    explicit Random(Id seed) : state(seed % (1ULL << 31)) {}

    int next(int options) {
        state = (state * 1103515245 + 12345) % (1ULL << 31);
        return static_cast<int>((state >> 9) % static_cast<Id>(options));
    }
};

class QuietOutput : public std::streambuf {
    int_type overflow(int_type character) override {
        return traits_type::not_eof(character);
    }
};

class MergeAnswers : public std::streambuf {
    Random& random;
    std::ofstream& record;
    char answer[5] = {};

    int_type underflow() override {
        if (gptr() == egptr()) {
            const char* chosen = random.next(2) == 0 ? "keep\n" : "take\n";
            for (int i = 0; i < 5; ++i)
                answer[i] = chosen[i];
            record.write(answer, 5);
            record.flush();
            setg(answer, answer, answer + 5);
        }
        return traits_type::to_int_type(*gptr());
    }

public:
    MergeAnswers(Random& generator, std::ofstream& script) : random(generator), record(script) {}
};

void PaperTrail::fuzz(Id seed, int count) {
    string name = "fuzz_" + std::to_string(seed) + ".txt";
    for (int i = 0; i < activeScripts.size(); ++i) {
        if (activeScripts[i] == name) {
            error("cannot write a script while it is running: " + name);
            return;
        }
    }
    std::ofstream record(name);
    if (!record) {
        error("cannot write script \"" + name + "\"");
        return;
    }
    QuietOutput quietBuffer;
    std::ostream quiet(&quietBuffer);
    PaperTrail test(quiet);
    Random random(seed);
    Array<string> blockNames;
    const char* authors[] = {"alice", "bob", "carol"};
    for (int i = 0; i < count; ++i) {
        Array<Entry*> live;
        Array<Entry*> clean;
        for (int j = 0; j < test.documents.size(); ++j) {
            Entry* entry = test.documents[j];
            if (entry->live) {
                live.push(entry);
                if (entry->doc->staged.empty())
                    clean.push(entry);
            }
        }
        int choice = random.next(30);
        string suffix = std::to_string(i + 1);
        string newFile = "doc" + suffix + ".txt";
        string newFolder = "folder" + suffix;
        Entry* currentEntry = test.current;
        string commandLine;
        if (live.empty() && test.documents.size() < documentLimit) {
            commandLine = "new " + newFile;
        } else if (choice == 0 && test.documents.size() < documentLimit) {
            commandLine = "new " + newFile;
        } else if (choice == 1) {
            commandLine = "mkdir " + newFolder;
        } else if (choice == 2) {
            Array<Entry*> folders;
            folders.push(test.root);
            for (int j = 0; j < test.folder->children.size(); ++j)
                if (test.folder->children[j]->doc == nullptr)
                    folders.push(test.folder->children[j]);
            if (test.folder != test.root)
                folders.push(test.folder->parent);
            commandLine = "cd " + folders[random.next(folders.size())]->path;
        } else if (choice == 3 && clean.size() > 0 && test.documents.size() < documentLimit) {
            Entry* source = clean[random.next(clean.size())];
            // fork in a name that cannot already be referenced by generated text
            if (source->doc->references.empty())
                commandLine = "fork " + source->path + " " + newFile;
        } else if (choice == 4 && !clean.empty()) {
            Entry* entry = clean[random.next(clean.size())];
            commandLine = "rm " + entry->path;
        } else if (choice == 5 && !test.bin.empty()) {
            const BinItem& item = test.bin[random.next(test.bin.size())];
            commandLine = "restore " + std::to_string(item.number);
        } else if (choice == 6 && !test.bin.empty()) {
            commandLine = "emptybin";
        } else if (choice == 7 && !live.empty()) {
            Entry* entry = live[random.next(live.size())];
            commandLine = (entry->doc->starred ? "unstar " : "star ") + entry->path;
        } else if (choice == 8) {
            string word = "block" + suffix;
            commandLine = "block " + word;
            blockNames.push(word);
        } else if (choice == 9 && !blockNames.empty()) {
            int position = random.next(blockNames.size());
            commandLine = "unblock " + blockNames[position];
            blockNames.remove(position);
        } else if (choice == 10 && clean.size() >= 2) {
            Entry* a = clean[random.next(clean.size())];
            Entry* b = clean[random.next(clean.size())];
            if (a != b) {
                Array<Commit*> ours;
                Array<Commit*> theirs;
                if (test.ancestors(a->doc->head, b->doc->head, ours, theirs) != nullptr)
                    commandLine = "merge " + a->path + " into " + b->path;
            }
        } else if ((choice == 11 || currentEntry == nullptr) && !live.empty()) {
            commandLine = "open " + live[random.next(live.size())]->path;
        }
        if (commandLine.empty() && currentEntry != nullptr) {
            Document& doc = *currentEntry->doc;
            int lines = doc.text.size();
            string as = string("as ") + authors[random.next(3)] + " ";
            string word = "\"word" + suffix + " recipe" + std::to_string(random.next(30)) + " flour\"";
            if (choice == 12 && doc.staged.empty() && live.size() > 1 && lines < lineLimit) {
                Entry* target = live[random.next(live.size())];
                Array<int> cycle;
                if (target->parent == currentEntry->parent
                    && !test.embeds.cycle(doc.slot, target->doc->slot, cycle))
                    commandLine = as + "embed " + target->name;
            } else if ((choice == 13 || choice == 14) && !doc.staged.empty()) {
                commandLine = choice == 13 ? "discard" : "save";
            } else if ((choice == 15 || choice == 16) && lines > 0) {
                commandLine = as + "delete " + std::to_string(1 + random.next(lines));
            } else if ((choice == 17 || choice == 18) && lines > 0) {
                commandLine = as + "edit " + std::to_string(1 + random.next(lines)) + " " + word;
            } else if ((choice == 19 || choice == 20) && lines < lineLimit) {
                commandLine = as + "insert " + std::to_string(1 + random.next(lines + 1)) + " " + word;
            } else if ((choice == 21 || choice == 22) && lines < lineLimit) {
                commandLine = as + "add " + word;
            } else if (!doc.staged.empty()) {
                commandLine = "save";
            }
        }
        if (commandLine.empty())
            commandLine = "ls";

        record << commandLine << '\n' << std::flush;
        if (!record) {
            error("could not finish writing script \"" + name + "\"");
            return;
        }
        MergeAnswers buffer(random, record);
        std::istream input(&buffer);
        test.execute(commandLine, input, true);
        string reason;
        if (!test.verify(reason)) {
            out << "INVARIANT FAILED: " << reason << '\n';
            failed = true;
            stopped = true;
            return;
        }
    }
    record.close();
    if (!record) {
        error("could not finish writing script \"" + name + "\"");
        return;
    }
    out << "fuzz " << seed << ": " << count << " commands run, written to " << name << '\n'
        << "invariants: all ok (checked after " << count << " commands)\n";
}
