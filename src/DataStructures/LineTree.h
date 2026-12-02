#ifndef PAPERTRAIL_LINE_TREE_H
#define PAPERTRAIL_LINE_TREE_H

#include "HashMap.h"
#include "Types.h"

struct Line {
    Id id = 0;
    string text;
    string author;
};

struct LineNode {
    Line line;
    LineNode* left = nullptr;
    LineNode* right = nullptr;
    LineNode* parent = nullptr;
    int height = 1;
    int size = 1;
};

class LineTree {
    LineNode* root = nullptr;
    HashMap<Id, LineNode*> nodes;
    int bytes = 0;

    static int height(LineNode* node) { return node == nullptr ? 0 : node->height; }
    static int size(LineNode* node) { return node == nullptr ? 0 : node->size; }

    static void update(LineNode* node) {
        int leftHeight = height(node->left);
        int rightHeight = height(node->right);
        node->height = 1 + (leftHeight > rightHeight ? leftHeight : rightHeight);
        node->size = 1 + size(node->left) + size(node->right);
    }

    static int balance(LineNode* node) {
        return height(node->left) - height(node->right);
    }

    void replace(LineNode* node, LineNode* replacement) {
        LineNode* parent = node->parent;
        if (parent == nullptr)
            root = replacement;
        else if (parent->left == node)
            parent->left = replacement;
        else
            parent->right = replacement;
        if (replacement != nullptr)
            replacement->parent = parent;
    }

    LineNode* rotateLeft(LineNode* node) {
        LineNode* pivot = node->right;
        replace(node, pivot);
        node->right = pivot->left;
        if (node->right != nullptr)
            node->right->parent = node;
        pivot->left = node;
        node->parent = pivot;
        update(node);
        update(pivot);
        return pivot;
    }

    LineNode* rotateRight(LineNode* node) {
        LineNode* pivot = node->left;
        replace(node, pivot);
        node->left = pivot->right;
        if (node->left != nullptr)
            node->left->parent = node;
        pivot->right = node;
        node->parent = pivot;
        update(node);
        update(pivot);
        return pivot;
    }

    void repair(LineNode* node) {
        // sizes still change even when the height stays the same
        while (node != nullptr) {
            update(node);
            if (balance(node) > 1) {
                if (balance(node->left) < 0)
                    rotateLeft(node->left);
                node = rotateRight(node);
            } else if (balance(node) < -1) {
                if (balance(node->right) > 0)
                    rotateRight(node->right);
                node = rotateLeft(node);
            }
            node = node->parent;
        }
    }

    static void destroy(LineNode* node) {
        if (node != nullptr) {
            destroy(node->left);
            destroy(node->right);
            delete node;
        }
    }

    LineNode* clone(LineNode* source, LineNode* parent) {
        if (source == nullptr)
            return nullptr;
        LineNode* node = new LineNode{source->line};
        nodes.put(node->line.id, node);
        node->parent = parent;
        node->left = clone(source->left, node);
        node->right = clone(source->right, node);
        update(node);
        return node;
    }

    bool validNode(LineNode* node, LineNode* parent, string& reason, int& measuredBytes) const {
        if (node == nullptr)
            return true;
        string id = "node L" + std::to_string(node->line.id);
        if (balance(node) < -1 || balance(node) > 1)
            reason = "avl-balance: " + id + ", balance factor " + std::to_string(balance(node));
        else if (node->parent != parent)
            reason = "avl-parent: " + id;
        else if (node->size != 1 + size(node->left) + size(node->right))
            reason = "avl-size: " + id;
        else if (node->height != 1 + (height(node->left) > height(node->right)
                                     ? height(node->left) : height(node->right)))
            reason = "avl-height: " + id;
        else if (nodes.get(node->line.id) != node)
            reason = "line-map: " + id;
        if (!reason.empty())
            return false;
        measuredBytes += static_cast<int>(node->line.text.size()) + 1;
        return validNode(node->left, node, reason, measuredBytes)
            && validNode(node->right, node, reason, measuredBytes);
    }

public:
    LineTree() = default;
    LineTree(const LineTree&) = delete;
    LineTree& operator=(const LineTree&) = delete;
    ~LineTree() { destroy(root); }

    int size() const { return size(root); }
    int byteCount() const { return bytes; }
    LineNode* find(Id id) const { return nodes.get(id); }

    LineNode* select(int rank) const {
        LineNode* node = root;
        while (node != nullptr) {
            int here = size(node->left) + 1;
            if (rank == here)
                return node;
            if (rank < here)
                node = node->left;
            else {
                rank -= here;
                node = node->right;
            }
        }
        return nullptr;
    }

    static int rank(LineNode* node) {
        int result = size(node->left) + 1;
        while (node->parent != nullptr) {
            if (node == node->parent->right)
                result += size(node->parent->left) + 1;
            node = node->parent;
        }
        return result;
    }

    static LineNode* first(LineNode* node) {
        if (node != nullptr)
            while (node->left != nullptr)
                node = node->left;
        return node;
    }

    LineNode* first() const { return first(root); }

    static LineNode* next(LineNode* node) {
        if (node->right != nullptr)
            return first(node->right);
        while (node->parent != nullptr && node == node->parent->right)
            node = node->parent;
        return node->parent;
    }

    void insert(Id anchor, const Line& line) {
        LineNode* node = new LineNode{line};
        nodes.put(line.id, node);
        bytes += static_cast<int>(line.text.size()) + 1;
        if (root == nullptr) {
            root = node;
            return;
        }
        if (anchor == 0) {
            node->parent = first();
            node->parent->left = node;
        } else {
            LineNode* previous = find(anchor);
            if (previous->right == nullptr) {
                node->parent = previous;
                previous->right = node;
            } else {
                node->parent = first(previous->right);
                node->parent->left = node;
            }
        }
        repair(node->parent);
    }

    void edit(LineNode* node, const Line& line) {
        bytes -= static_cast<int>(node->line.text.size());
        bytes += static_cast<int>(line.text.size());
        node->line = line;
    }

    void erase(LineNode* node) {
        nodes.remove(node->line.id);
        bytes -= static_cast<int>(node->line.text.size()) + 1;
        if (node->left != nullptr && node->right != nullptr) {
            // move the successor payload and point its id at the new node
            LineNode* successor = first(node->right);
            node->line = successor->line;
            nodes.put(node->line.id, node);
            node = successor;
        }
        LineNode* parent = node->parent;
        LineNode* child = node->left != nullptr ? node->left : node->right;
        replace(node, child);
        delete node;
        repair(parent);
    }

    void copyFrom(const LineTree& source) {
        if (&source == this)
            return;
        destroy(root);
        nodes.clear();
        root = clone(source.root, nullptr);
        bytes = source.bytes;
    }

    void swap(LineTree& other) {
        LineNode* oldRoot = root;
        int oldBytes = bytes;
        root = other.root;
        bytes = other.bytes;
        other.root = oldRoot;
        other.bytes = oldBytes;
        nodes.swap(other.nodes);
    }

    bool valid(string& reason) const {
        int measuredBytes = 0;
        if (!validNode(root, nullptr, reason, measuredBytes))
            return false;
        if (size() != nodes.size())
            reason = "line-map: node count differs";
        else if (measuredBytes != bytes)
            reason = "avl-bytes: size in bytes differs";
        return reason.empty();
    }
};

#endif
