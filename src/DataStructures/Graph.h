#ifndef PAPERTRAIL_GRAPH_H
#define PAPERTRAIL_GRAPH_H

#include "Array.h"

struct Edge {
    int slot;
    int count;
};

struct Neighbors {
    Array<Edge> out;
    Array<Edge> in;
};

class Graph {
public:
    static const int capacity = 50;

private:
    Neighbors adjacency[capacity];
    static int edgePosition(const Array<Edge>& edges, int slot);
    static void changeEdge(Array<Edge>& edges, int slot, int by);
    static void reorder(Array<Edge>& current, const Array<Edge>& old);
    static bool sameEdges(const Array<Edge>& first, const Array<Edge>& second);

public:
    const Array<Edge>& outgoing(int from) const { return adjacency[from].out; }
    const Array<Edge>& incoming(int to) const { return adjacency[to].in; }
    bool hasEdge(int from, int to) const { return edgePosition(outgoing(from), to) >= 0; }
    void change(int from, int to, int by);
    bool cycle(int from, int to, Array<int>& path) const;
    void preserveOrder(const Graph& old);
    bool sameCounts(const Graph& other) const;
};

inline int Graph::edgePosition(const Array<Edge>& edges, int slot) {
    for (int i = 0; i < edges.size(); ++i)
        if (edges[i].slot == slot)
            return i;
    return -1;
}

inline void Graph::changeEdge(Array<Edge>& edges, int slot, int by) {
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

inline void Graph::change(int from, int to, int by) {
    changeEdge(adjacency[from].out, to, by);
    changeEdge(adjacency[to].in, from, by);
}

inline bool Graph::cycle(int from, int to, Array<int>& path) const {
    struct Visit {
        int slot;
        int edge;
    };
    Array<Visit> stack;
    bool seen[capacity] = {};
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

inline void Graph::reorder(Array<Edge>& current, const Array<Edge>& old) {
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

inline void Graph::preserveOrder(const Graph& old) {
    for (int i = 0; i < capacity; ++i) {
        reorder(adjacency[i].out, old.adjacency[i].out);
        reorder(adjacency[i].in, old.adjacency[i].in);
    }
}

inline bool Graph::sameEdges(const Array<Edge>& first, const Array<Edge>& second) {
    if (first.size() != second.size())
        return false;
    for (int i = 0; i < first.size(); ++i) {
        int position = edgePosition(second, first[i].slot);
        if (position < 0 || first[i].count != second[position].count)
            return false;
    }
    return true;
}

inline bool Graph::sameCounts(const Graph& other) const {
    for (int i = 0; i < capacity; ++i)
        if (!sameEdges(outgoing(i), other.outgoing(i)) || !sameEdges(incoming(i), other.incoming(i)))
            return false;
    return true;
}

#endif
