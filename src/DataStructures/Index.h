#ifndef PAPERTRAIL_INDEX_H
#define PAPERTRAIL_INDEX_H

#include "Array.h"
#include "Types.h"

struct Posting {
    Id file = 0;
    Id line = 0;

    bool operator<(const Posting& other) const {
        return file < other.file || (file == other.file && line < other.line);
    }

    bool operator==(const Posting& other) const {
        return file == other.file && line == other.line;
    }
};

inline int postingPosition(const Array<Posting>& list, Posting posting) {
    int left = 0;
    int right = list.size();
    while (left < right) {
        int middle = left + (right - left) / 2;
        if (list[middle] < posting)
            left = middle + 1;
        else
            right = middle;
    }
    return left;
}

class Index {
public:
    static const int order = 3;

    struct Node {
        bool leaf;
        int count = 0;
        string keys[order];
        Array<Posting> postings[order];
        Node* children[order + 1] = {};
        Node* parent = nullptr;
        Node* next = nullptr;

        explicit Node(bool isLeaf) : leaf(isLeaf) {}
    };

private:
    Node* root = new Node(true);

    static int keyPosition(const Node* node, const string& key) {
        int i = 0;
        while (i < node->count && node->keys[i] < key)
            ++i;
        return i;
    }

    static int childPosition(const Node* parent, const Node* child) {
        int i = 0;
        while (parent->children[i] != child)
            ++i;
        return i;
    }

    static const string& firstKey(const Node* node) {
        while (!node->leaf)
            node = node->children[0];
        return node->keys[0];
    }

    static void updateKeys(Node* node) {
        for (int i = 0; i < node->count; ++i)
            node->keys[i] = firstKey(node->children[i + 1]);
    }

    static void refreshFirstKey(Node* node) {
        // only the first ancestor that uses this subtree as a separator needs an update
        while (node->parent != nullptr) {
            Node* parent = node->parent;
            int position = childPosition(parent, node);
            if (position != 0) {
                parent->keys[position - 1] = firstKey(node);
                return;
            }
            node = parent;
        }
    }

    void attachSibling(Node* left, Node* right) {
        Node* parent = left->parent;
        if (parent == nullptr) {
            parent = new Node(false);
            parent->children[0] = left;
            left->parent = parent;
            root = parent;
        }
        int position = childPosition(parent, left) + 1;
        for (int i = parent->count + 1; i > position; --i)
            parent->children[i] = parent->children[i - 1];
        parent->children[position] = right;
        right->parent = parent;
        ++parent->count;
        updateKeys(parent);
        if (parent->count == order)
            split(parent);
    }

    void split(Node* node) {
        Node* right = new Node(node->leaf);
        if (node->leaf) {
            int start = node->count / 2;
            for (int i = start; i < node->count; ++i) {
                right->keys[right->count] = node->keys[i];
                right->postings[right->count].swap(node->postings[i]);
                ++right->count;
            }
            node->count = start;
            right->next = node->next;
            node->next = right;
        } else {
            int start = (node->count + 1) / 2;
            for (int i = start; i <= node->count; ++i) {
                Node* child = node->children[i];
                right->children[i - start] = child;
                child->parent = right;
                node->children[i] = nullptr;
            }
            right->count = node->count - start;
            node->count = start - 1;
            updateKeys(node);
            updateKeys(right);
        }
        attachSibling(node, right);
    }

    static void removeLeafKey(Node* node, int i) {
        for (int j = i + 1; j < node->count; ++j) {
            node->keys[j - 1] = node->keys[j];
            node->postings[j - 1].swap(node->postings[j]);
        }
        --node->count;
        node->keys[node->count].clear();
        node->postings[node->count].clear();
    }

    static void transfer(Node* from, Node* to, bool fromLeft) {
        if (from->leaf) {
            int source = fromLeft ? from->count - 1 : 0;
            int destination = fromLeft ? 0 : to->count;
            for (int i = to->count; i > destination; --i) {
                to->keys[i] = to->keys[i - 1];
                to->postings[i].swap(to->postings[i - 1]);
            }
            to->keys[destination] = from->keys[source];
            to->postings[destination].swap(from->postings[source]);
            ++to->count;
            removeLeafKey(from, source);
        } else {
            int source = fromLeft ? from->count : 0;
            int destination = fromLeft ? 0 : to->count + 1;
            for (int i = to->count + 1; i > destination; --i)
                to->children[i] = to->children[i - 1];
            to->children[destination] = from->children[source];
            to->children[destination]->parent = to;
            for (int i = source; i < from->count; ++i)
                from->children[i] = from->children[i + 1];
            from->children[from->count] = nullptr;
            --from->count;
            ++to->count;
            updateKeys(from);
            updateKeys(to);
        }
    }

    static void join(Node* left, Node* right) {
        if (left->leaf) {
            for (int i = 0; i < right->count; ++i) {
                left->keys[left->count] = right->keys[i];
                left->postings[left->count].swap(right->postings[i]);
                ++left->count;
            }
            left->next = right->next;
        } else {
            for (int i = 0; i <= right->count; ++i) {
                Node* child = right->children[i];
                left->children[++left->count] = child;
                child->parent = left;
            }
            updateKeys(left);
        }
    }

    static int minimum(const Node* node) {
        return node->leaf ? order / 2 : (order + 1) / 2 - 1;
    }

    void repair(Node* node) {
        if (node == root) {
            if (!node->leaf && node->count == 0) {
                root = node->children[0];
                root->parent = nullptr;
                delete node;
            }
            return;
        }
        if (node->count >= minimum(node)) {
            refreshFirstKey(node);
            return;
        }
        Node* parent = node->parent;
        int i = childPosition(parent, node);
        Node* left = i > 0 ? parent->children[i - 1] : nullptr;
        Node* right = i < parent->count ? parent->children[i + 1] : nullptr;
        if (left != nullptr && left->count > minimum(left)) {
            transfer(left, node, true);
            updateKeys(parent);
            refreshFirstKey(parent);
        } else if (right != nullptr && right->count > minimum(right)) {
            transfer(right, node, false);
            updateKeys(parent);
            refreshFirstKey(parent);
        } else {
            if (left == nullptr) {
                left = node;
                ++i;
            } else {
                right = node;
            }
            join(left, right);
            for (int j = i; j < parent->count; ++j)
                parent->children[j] = parent->children[j + 1];
            parent->children[parent->count] = nullptr;
            --parent->count;
            delete right;
            updateKeys(parent);
            repair(parent);
        }
    }

    static void destroy(Node* node) {
        if (!node->leaf)
            for (int i = 0; i <= node->count; ++i)
                destroy(node->children[i]);
        delete node;
    }

    bool checkNode(const Node* node, const Node* parent, const Node*& previous,
                   int depth, int& leafDepth) const {
        if (node->parent != parent || node->count >= order || node->count < 0)
            return false;
        if ((parent != nullptr && node->count < minimum(node))
            || (parent == nullptr && !node->leaf && node->count < 1))
            return false;
        for (int i = 1; i < node->count; ++i)
            if (node->keys[i - 1] >= node->keys[i])
                return false;
        if (node->leaf) {
            if (previous != nullptr && (previous->next != node
                || previous->keys[previous->count - 1] >= node->keys[0]))
                return false;
            if (leafDepth != -1 && leafDepth != depth)
                return false;
            leafDepth = depth;
            previous = node;
            for (int i = 0; i < node->count; ++i) {
                if (node->postings[i].empty())
                    return false;
                for (int j = 1; j < node->postings[i].size(); ++j)
                    if (!(node->postings[i][j - 1] < node->postings[i][j]))
                        return false;
            }
            return true;
        }
        for (int i = 0; i <= node->count; ++i) {
            if (node->children[i] == nullptr
                || !checkNode(node->children[i], node, previous, depth + 1, leafDepth))
                return false;
            if (i > 0 && node->keys[i - 1] != firstKey(node->children[i]))
                return false;
        }
        return true;
    }

public:
    Index() = default;
    Index(const Index&) = delete;
    Index& operator=(const Index&) = delete;
    ~Index() { destroy(root); }

    Node* leafFor(const string& key) const {
        Node* node = root;
        while (!node->leaf) {
            int i = 0;
            while (i < node->count && key >= node->keys[i])
                ++i;
            node = node->children[i];
        }
        return node;
    }

    const Array<Posting>* find(const string& key) const {
        const Node* node = leafFor(key);
        int i = keyPosition(node, key);
        if (i < node->count && node->keys[i] == key)
            return &node->postings[i];
        return nullptr;
    }

    void add(const string& key, Posting posting) {
        Node* node = leafFor(key);
        int i = keyPosition(node, key);
        if (i == node->count || node->keys[i] != key) {
            for (int j = node->count; j > i; --j) {
                node->keys[j] = node->keys[j - 1];
                node->postings[j].swap(node->postings[j - 1]);
            }
            node->keys[i] = key;
            ++node->count;
        }
        Array<Posting>& list = node->postings[i];
        int position = postingPosition(list, posting);
        if (position == list.size() || !(list[position] == posting))
            list.insert(position, posting);
        if (node->count == order)
            split(node);
        if (i == 0)
            refreshFirstKey(node);
    }

    void remove(const string& key, Posting posting) {
        Node* node = leafFor(key);
        int i = keyPosition(node, key);
        if (i == node->count || node->keys[i] != key)
            return;
        Array<Posting>& list = node->postings[i];
        int position = postingPosition(list, posting);
        if (position == list.size() || !(list[position] == posting))
            return;
        list.remove(position);
        if (list.empty()) {
            removeLeafKey(node, i);
            repair(node);
        }
    }

    bool valid() const {
        const Node* previous = nullptr;
        int leafDepth = -1;
        return checkNode(root, nullptr, previous, 0, leafDepth)
            && previous != nullptr && previous->next == nullptr;
    }
};

#endif
