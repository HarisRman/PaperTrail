#ifndef PAPERTRAIL_MIN_HEAP_H
#define PAPERTRAIL_MIN_HEAP_H

#include "Array.h"

template<class T>
class MinHeap {
    Array<T> items;

    void siftDown() {
        int parent = 0;
        while (2 * parent + 1 < items.size()) {
            int child = 2 * parent + 1;
            if (child + 1 < items.size() && items[child + 1] < items[child])
                ++child;
            if (!(items[child] < items[parent]))
                break;
            T oldParent = items[parent];
            items[parent] = items[child];
            items[child] = oldParent;
            parent = child;
        }
    }

public:
    int size() const { return items.size(); }
    const T& top() const { return items[0]; }

    void push(const T& value) {
        items.push(value);
        int child = items.size() - 1;
        while (child > 0) {
            int parent = (child - 1) / 2;
            if (!(items[child] < items[parent]))
                break;
            T oldParent = items[parent];
            items[parent] = items[child];
            items[child] = oldParent;
            child = parent;
        }
    }

    void replace(const T& value) {
        items[0] = value;
        siftDown();
    }

    T pop() {
        T result = items[0];
        T last = items.pop();
        if (!items.empty())
            replace(last);
        return result;
    }
};

#endif
