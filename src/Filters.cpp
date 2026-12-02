#include "PaperTrail.h"
#include "DataStructures/MinHeap.h"
#include "DataStructures/StableSort.h"
#include <cmath>
#include <iomanip>

bool PaperTrail::blockedToken(const string& word, bool count) {
    if (!blockFilter.has(word)) {
        if (count)
            ++avoided;
        return false;
    }
    return blockWords.contains(word);
}

void PaperTrail::warn(const Line& line, int rank) {
    Array<string> words;
    tokens(line.text, words);
    for (int i = 0; i < words.size(); ++i)
        if (blockedToken(words[i], true))
            out << "warning: line " << rank << " contains blocked word \"" << words[i] << "\"\n";
}

int PaperTrail::blockedLines(const LineTree& text) const {
    int count = 0;
    for (LineNode* node = text.first(); node != nullptr; node = LineTree::next(node)) {
        Array<string> words;
        tokens(node->line.text, words);
        for (int i = 0; i < words.size(); ++i) {
            if (blockFilter.has(words[i]) && blockWords.contains(words[i])) {
                ++count;
                break;
            }
        }
    }
    return count;
}

void PaperTrail::block(const string& value, bool add) {
    string word = lowercase(value);
    if (!allAlnum(word)) {
        error("a blocked word may contain only letters and digits");
        return;
    }
    bool exists = blockWords.contains(word);
    if (add && exists) {
        error(word + " is already blocked");
    } else if (!add && !exists) {
        error(word + " is not blocked");
    } else if (add) {
        blockWords.put(word, true);
        blockFilter.change(word, 1);
        out << "blocked " << word << '\n';
    } else {
        blockWords.remove(word);
        blockFilter.change(word, -1);
        out << "unblocked " << word << '\n';
    }
}

static bool alphabetical(const string& first, const string& second) {
    return first < second;
}

void PaperTrail::printBlocklist() const {
    Array<string> words;
    blockWords.keys(words);
    stableSort(words, alphabetical);
    for (int i = 0; i < words.size(); ++i)
        out << words[i] << '\n';
    out << "exact lookups avoided: " << avoided << '\n';
}

struct Shingles {
    Entry* entry = nullptr;
    Array<string> words;
    HashMap<string, bool> exact;
    Bloom approximate;

    void collect(Entry* source) {
        entry = source;
        Array<string> all;
        for (LineNode* node = source->doc->text.first(); node != nullptr; node = LineTree::next(node))
            tokens(node->line.text, all);
        for (int i = 2; i < all.size(); ++i) {
            string shingle = all[i - 2] + " " + all[i - 1] + " " + all[i];
            if (!exact.contains(shingle)) {
                exact.put(shingle, true);
                words.push(shingle);
            }
        }
        if (!words.empty()) {
            approximate.reset(10 * words.size(), 7);
            for (int i = 0; i < words.size(); ++i)
                approximate.add(words[i]);
        }
    }
};

struct Fraction {
    Id matches = 0;
    Id total = 1;

    bool operator<(const Fraction& other) const {
        return matches * other.total < other.matches * total;
    }

    int percentage() const {
        return static_cast<int>((200 * matches + total) / (2 * total));
    }
};

struct PairScore {
    Entry* first;
    Entry* second;
    Fraction estimate;
    Fraction exact;
    int visit;

    bool operator<(const PairScore& other) const {
        if (estimate < other.estimate)
            return true;
        if (other.estimate < estimate)
            return false;
        return visit > other.visit;
    }
};

static void containment(const Shingles& first, const Shingles& second, Fraction& estimate,
                        Fraction& exact) {
    Fraction approxScore{0, static_cast<Id>(first.words.size())};
    Fraction exactScore = approxScore;
    for (int i = 0; i < first.words.size(); ++i) {
        const string& word = first.words[i];
        if (second.approximate.has(word))
            ++approxScore.matches;
        if (second.exact.contains(word))
            ++exactScore.matches;
    }
    if (estimate < approxScore)
        estimate = approxScore;
    if (exact < exactScore)
        exact = exactScore;
}

void PaperTrail::similar(int top, int threshold) {
    Shingles texts[documentLimit];
    int size = 0;
    for (int i = 0; i < documents.size(); ++i) {
        Entry* entry = documents[i];
        if (entry->live && entry->doc->text.size() > 0) {
            texts[size].collect(entry);
            if (!texts[size].words.empty())
                ++size;
        }
    }
    MinHeap<PairScore> best;
    int visit = 0;
    for (int i = 0; i < size; ++i) {
        for (int j = i + 1; j < size; ++j) {
            PairScore pair{texts[i].entry, texts[j].entry, Fraction(), Fraction(), ++visit};
            containment(texts[i], texts[j], pair.estimate, pair.exact);
            containment(texts[j], texts[i], pair.estimate, pair.exact);
            if (pair.estimate < Fraction{static_cast<Id>(threshold), 100})
                continue;
            if (best.size() < top)
                best.push(pair);
            else if (best.top().estimate < pair.estimate)
                best.replace(pair);
        }
    }
    if (best.size() == 0) {
        out << "no pairs at or above " << threshold << "%\n";
        return;
    }
    Array<PairScore> report;
    while (best.size() > 0)
        report.push(best.pop());
    out << "rank A             B               bloom        exact   note\n";
    for (int i = report.size() - 1; i >= 0; --i) {
        const PairScore& pair = report[i];
        out << std::left << std::setw(5) << report.size() - i
            << std::setw(14) << displayName(pair.first)
            << std::setw(16) << displayName(pair.second)
            << std::setw(13) << (std::to_string(pair.estimate.percentage()) + "%")
            << std::setw(8) << (std::to_string(pair.exact.percentage()) + "%") << std::right;
        Array<Commit*> first;
        Array<Commit*> second;
        Commit* lca = ancestors(pair.first->doc->head, pair.second->doc->head, first, second);
        if (lca != nullptr)
            out << "fork-related (LCA c" << lca->id << ')';
        out << '\n';
    }
}

void PaperTrail::fptest(const string& kind, int slots, int hashes, int count) const {
    bool counting = kind == "counting";
    Bloom plain;
    CountingBloom counted(counting ? slots : 1, hashes);
    if (!counting)
        plain.reset(slots, hashes);
    for (int i = 0; i < count; ++i) {
        string word = "w" + std::to_string(i);
        if (counting)
            counted.change(word, 1);
        else
            plain.add(word);
    }
    int positives = 0;
    for (int i = 0; i < 10000; ++i) {
        string word = "x" + std::to_string(i);
        if (counting ? counted.has(word) : plain.has(word))
            ++positives;
    }
    double expected = std::pow(1.0 - std::exp(-1.0 * hashes * count / slots), hashes);
    out << "fptest " << kind << " m=" << slots << " k=" << hashes << " n=" << count << '\n'
        << std::fixed << std::setprecision(2)
        << "formula : " << 100 * expected << "%    (1 - e^(-kn/m))^k\n"
        << "measured : " << positives / 100.0 << "%   (" << positives
        << " of 10000 queries answered \"probably present\")\n" << std::defaultfloat;
    if (counting)
        out << "counters saturated: " << counted.saturated() << '\n';
}
