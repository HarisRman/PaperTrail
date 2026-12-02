#include "PaperTrail.h"
#include <fstream>

struct Argument {
    string value;
    bool quoted = false;
};

static bool whitespace(char c) {
    return c == ' ' || c == '\t' || c == '\r';
}

static bool readArguments(const string& line, Array<Argument>& args) {
    string::size_type i = 0;
    while (i < line.size()) {
        if (whitespace(line[i])) {
            ++i;
            continue;
        }
        Argument arg;
        if (line[i] == '"') {
            arg.quoted = true;
            ++i;
            while (i < line.size() && line[i] != '"') {
                if (line[i] == '\\' && i + 1 < line.size() && line[i + 1] == '"')
                    ++i;
                arg.value += line[i++];
            }
            if (i == line.size())
                return false;
            ++i;
            if (i < line.size() && !whitespace(line[i]))
                return false;
        } else {
            while (i < line.size() && !whitespace(line[i]))
                arg.value += line[i++];
        }
        args.push(arg);
    }
    return true;
}

enum Command {
    Pwd, Cd, Ls, Mkdir, New, Open, Star, Unstar, Props, Rm, Bin, Restore, Emptybin,
    As, Show, Authors, Save, Discard, Log, View, Fork, Common, Merge, Search,
    Backlinks, Related, Broken, Orphans, Similar, Block, Unblock, Blocked,
    Fptest, Check, Fuzz, Run, Exit, Unknown
};

struct Syntax {
    const char* name;
    const char* usage;
    int minimum;
    int maximum;
};

static const Syntax syntax[] = {
    {"pwd", "", 0, 0}, {"cd", " <path>", 1, 1}, {"ls", " [name|modified|size|ext] [asc|desc]", 0, 2},
    {"mkdir", " <name>", 1, 1}, {"new", " <name>", 1, 1}, {"open", " <name>", 1, 1},
    {"star", " <name>", 1, 1}, {"unstar", " <name>", 1, 1}, {"props", " <name>", 1, 1},
    {"rm", " <name>", 1, 1}, {"bin", "", 0, 0}, {"restore", " <n>", 1, 1},
    {"emptybin", "", 0, 0}, {"as", " <author> <add|insert|edit|delete|embed> ...", 2, 4},
    {"show", "", 0, 0}, {"authors", "", 0, 0}, {"save", "", 0, 0}, {"discard", "", 0, 0},
    {"log", "", 0, 0}, {"view", " <commit>", 1, 1}, {"fork", " <doc> <new-name>", 2, 2},
    {"common", " <doc1> <doc2>", 2, 2}, {"merge", " <incoming> into <current>", 3, 3},
    {"search", " <word> or search <prefix>*", 1, 1}, {"backlinks", "", 0, 0},
    {"related", " <h>", 1, 1}, {"broken", "", 0, 0}, {"orphans", "", 0, 0},
    {"similar", " <k> [percent]", 1, 2}, {"block", " <word>", 1, 1}, {"unblock", " <word>", 1, 1},
    {"blocked", "", 0, 0}, {"fptest", " <bloom|counting> <m> <k> <n>", 4, 4},
    {"check", " on|off", 1, 1}, {"fuzz", " <seed> <count>", 2, 2},
    {"run", " <file>", 1, 1}, {"exit", "", 0, 0}
};

static_assert(sizeof(syntax) / sizeof(syntax[0]) == Unknown, "command table is incomplete");

void PaperTrail::command(const string& line, std::istream& input, bool script) {
    Array<Argument> args;
    bool complete = readArguments(line, args);
    if (args.empty()) {
        error("unknown command \"" + line + "\"");
        return;
    }
    string verb = args[0].value;
    int which = 0;
    while (which < Unknown && verb != syntax[which].name)
        ++which;
    if (which == Unknown || args[0].quoted) {
        error("unknown command \"" + verb + "\"");
        return;
    }
    int size = args.size() - 1;
    string usage = "usage: " + verb + syntax[which].usage;
    if (!complete) {
        error(which == As ? "text must be inside double quotes" : usage);
        return;
    }
    if (which == As && size >= 2) {
        const string& action = args[2].value;
        if (action == "add")
            usage = "usage: as <author> add \"text\"";
        else if (action == "insert" || action == "edit")
            usage = "usage: as <author> " + action + " <n> \"text\"";
        else if (action == "delete")
            usage = "usage: as <author> delete <n>";
        else if (action == "embed")
            usage = "usage: as <author> embed <name>";
    }
    if (size < syntax[which].minimum || size > syntax[which].maximum) {
        int textPosition = size >= 2 && args[2].value == "add" ? 3 : 4;
        if (which == As && size >= textPosition && (args[2].value == "add"
            || args[2].value == "insert" || args[2].value == "edit") && !args[textPosition].quoted)
            error("text must be inside double quotes");
        else
            error(usage);
        return;
    }

    string first = size >= 1 ? args[1].value : "";
    string second = size >= 2 ? args[2].value : "";
    switch (which) {
    case Pwd:
        out << folder->path << '\n';
        break;
    case Cd: {
        if (first == ".." && folder == root) {
            error("already at the root");
            break;
        }
        Entry* entry = requirePath(first);
        if (entry != nullptr && entry->doc != nullptr) {
            error(entry->name + " is not a folder");
        } else if (entry != nullptr) {
            folder = entry;
            current = nullptr;
        }
        break;
    }
    case Ls:
        if (size == 0)
            first = "name";
        if (size < 2)
            second = "asc";
        if ((first == "name" || first == "modified" || first == "size" || first == "ext")
            && (second == "asc" || second == "desc"))
            list(first, second == "desc");
        else
            error(usage);
        break;
    case New:
    case Mkdir:
        if (checkName(first, folder)) {
            if (which == Mkdir) {
                createEntry(first, folder, false);
            } else if (documents.size() == documentLimit) {
                error("limit of 50 documents reached");
            } else {
                Entry* entry = createEntry(first, folder, true);
                Array<int> cycle;
                if (updateTopology(cycle)) {
                    setHead(*entry->doc, makeCommit(nullptr, nullptr, nullptr));
                    out << "created " << first << " (F" << entry->doc->id << ")\n";
                } else {
                    error("new rejected, it would create an embed cycle");
                    printCycle(cycle);
                    detach(entry);
                    destroyEntry(entry);
                    --nextFile;
                    --nextEntry;
                }
            }
        }
        break;
    case Open: {
        Entry* entry = requireFile(first);
        if (entry != nullptr) {
            current = entry;
            folder = entry->parent;
        }
        break;
    }
    case Star:
    case Unstar:
    case Props: {
        Entry* entry = requirePath(first);
        if (entry == nullptr)
            break;
        Document* doc = entry->doc;
        if (doc == nullptr) {
            error(which == Props ? "only files have properties" : "only files can be starred");
        } else if (which == Props) {
            out << "name: " << entry->name << "\nextension: " << extension(entry->name)
                << "\nlines: " << doc->text.size() << "\nsize: " << doc->text.byteCount()
                << " bytes\nlast modified: t=" << doc->modified
                << "\nstarred: " << (doc->starred ? "yes" : "no") << '\n';
        } else if (doc->starred == (which == Star)) {
            error(entry->name + (which == Star ? " is already starred" : " is not starred"));
        } else {
            doc->starred = which == Star;
        }
        break;
    }
    case Rm: {
        Entry* entry = requirePath(first);
        if (entry != nullptr)
            removeEntry(entry);
        break;
    }
    case Bin:
        listBin();
        break;
    case Restore: {
        int item;
        if (number(first, item))
            restore(item);
        else
            error(usage);
        break;
    }
    case Emptybin:
        emptyBin();
        break;
    case As: {
        if (!requireDocument())
            break;
        if (!allAlnum(first) || first.size() > 16) {
            error("invalid author \"" + first + "\"");
            break;
        }
        bool numbered = second == "insert" || second == "edit" || second == "delete";
        bool quoted = second == "add" || second == "insert" || second == "edit";
        int wanted = numbered && quoted ? 4 : 3;
        int rank = 0;
        if (second != "add" && second != "embed" && !numbered) {
            error(usage);
        } else if (size > wanted && quoted && !args[wanted].quoted) {
            error("text must be inside double quotes");
        } else if (size != wanted || (numbered && !number(args[3].value, rank))) {
            error(usage);
        } else if (quoted && !args[wanted].quoted) {
            error("text must be inside double quotes");
        } else {
            edit(first, second, rank, second == "delete" ? "" : args[wanted].value);
        }
        break;
    }
    case Show:
        if (requireDocument())
            show();
        break;
    case Authors:
        if (requireDocument())
            authors();
        break;
    case Save:
        if (requireDocument())
            save();
        break;
    case Discard:
        if (requireDocument())
            discard();
        break;
    case Log:
        if (requireDocument())
            log(*current->doc);
        break;
    case View:
        if (requireDocument())
            view(*current->doc, first);
        break;
    case Fork: {
        Entry* entry = requireFile(first);
        if (entry != nullptr)
            fork(entry, second);
        break;
    }
    case Common:
    case Merge: {
        if (which == Merge && second != "into") {
            error(usage);
            break;
        }
        Entry* a = requireFile(first);
        if (a == nullptr)
            break;
        Entry* b = requireFile(which == Merge ? args[3].value : second);
        if (b != nullptr) {
            if (which == Merge)
                merge(a, b, input, script);
            else
                common(a, b);
        }
        break;
    }
    case Search:
        search(first);
        break;
    case Backlinks:
        if (requireDocument()) {
            const Array<Edge>& neighbors = links.incoming(current->doc->slot);
            for (int i = 0; i < neighbors.size(); ++i)
                out << displayName(slots[neighbors[i].slot]) << '\n';
        }
        break;
    case Related: {
        int hops;
        if (!number(first, hops) || hops < 0)
            error(usage);
        else if (requireDocument())
            related(hops);
        break;
    }
    case Broken:
        broken();
        break;
    case Orphans:
        for (int i = 0; i < documents.size(); ++i) {
            Entry* entry = documents[i];
            if (entry->live && links.incoming(entry->doc->slot).empty())
                out << displayName(entry) << '\n';
        }
        break;
    case Similar: {
        int top;
        int threshold = 80;
        if (!number(first, top) || top <= 0
            || (size == 2 && (!number(second, threshold) || threshold < 0 || threshold > 100)))
            error(usage);
        else
            similar(top, threshold);
        break;
    }
    case Block:
    case Unblock:
        block(first, which == Block);
        break;
    case Blocked:
        printBlocklist();
        break;
    case Fptest: {
        int slotsCount, hashes, count;
        if ((first != "bloom" && first != "counting")
            || !number(second, slotsCount) || slotsCount <= 0
            || !number(args[3].value, hashes) || hashes <= 0
            || !number(args[4].value, count) || count < 0)
            error(usage);
        else
            fptest(first, slotsCount, hashes, count);
        break;
    }
    case Check:
        if (first == "on") {
            if (!checking)
                checked = 0;
            checking = true;
        } else if (first == "off") {
            finishCheck();
        } else {
            error(usage);
        }
        break;
    case Fuzz: {
        Id seed;
        int count;
        if (!unsignedNumber(first, seed) || !number(second, count) || count < 0)
            error(usage);
        else
            fuzz(seed, count);
        break;
    }
    case Run:
        runScript(first);
        break;
    case Exit:
        finishCheck();
        stopped = true;
        break;
    }
}

void PaperTrail::execute(const string& line, std::istream& input, bool script) {
    ++tick;
    bool wasChecking = checking;
    command(line, input, script);
    if (wasChecking && checking && !stopped) {
        Array<Argument> args;
        bool complete = readArguments(line, args);
        bool enabling = complete && args.size() == 2 && !args[0].quoted
            && args[0].value == "check" && args[1].value == "on";
        if (!enabling)
            performCheck();
    }
}

void PaperTrail::run(std::istream& input, bool script) {
    string line;
    while (!stopped) {
        if (!script)
            out << prompt() << std::flush;
        if (!std::getline(input, line))
            break;
        line = trimmed(line);
        if (line.empty() || line[0] == '#')
            continue;
        if (script)
            out << prompt() << line << '\n';
        execute(line, input, script);
    }
    if (!script)
        finishCheck();
}

bool PaperTrail::runScript(const string& file) {
    for (int i = 0; i < activeScripts.size(); ++i) {
        if (activeScripts[i] == file) {
            error("script is already running: " + file);
            return false;
        }
    }
    std::ifstream input(file);
    if (!input) {
        error("cannot read script \"" + file + "\"");
        return false;
    }
    activeScripts.push(file);
    run(input, true);
    activeScripts.pop();
    return true;
}

bool PaperTrail::runFile(const string& file) {
    bool ok = runScript(file);
    finishCheck();
    return ok;
}

void PaperTrail::finishCheck() {
    if (checking && !failed)
        out << "invariants: all ok (checked after " << checked << " commands)\n";
    checking = false;
}
