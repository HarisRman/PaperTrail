#ifndef PAPERTRAIL_STACK_H
#define PAPERTRAIL_STACK_H

#include "Array.h"

template<class T>
class Stack {
    Array<T> items;

public:
    void push(const T& value) { items.push(value); }
    T pop() { return items.pop(); }
    bool empty() const { return items.empty(); }
};

#endif
