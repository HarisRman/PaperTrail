#ifndef PAPERTRAIL_ARRAY_H
#define PAPERTRAIL_ARRAY_H

#include <climits>

template<class T>
class Array {
    T* items = nullptr;
    int length = 0;
    int capacity = 0;

public:
    Array() = default;

    Array(const Array& other) {
        *this = other;
    }

    Array& operator=(const Array& other) {
        if (this != &other) {
            clear();
            reserve(other.length);
            for (int i = 0; i < other.length; ++i)
                items[i] = other.items[i];
            length = other.length;
        }
        return *this;
    }

    ~Array() {
        delete[] items;
    }

    void swap(Array& other) {
        T* oldItems = items;
        int oldLength = length;
        int oldCapacity = capacity;
        items = other.items;
        length = other.length;
        capacity = other.capacity;
        other.items = oldItems;
        other.length = oldLength;
        other.capacity = oldCapacity;
    }

    void reserve(int needed) {
        if (needed <= capacity)
            return;
        int nextCapacity = capacity == 0 ? 4 : capacity;
        while (nextCapacity < needed)
            nextCapacity = nextCapacity > INT_MAX / 2 ? needed : nextCapacity * 2;
        T* next = new T[nextCapacity]();
        for (int i = 0; i < length; ++i)
            next[i] = items[i];
        delete[] items;
        items = next;
        capacity = nextCapacity;
    }

    int size() const { return length; }
    bool empty() const { return length == 0; }
    const T& get(int index) const { return items[index]; }
    T& operator[](int index) { return items[index]; }
    const T& operator[](int index) const { return items[index]; }
    T& back() { return items[length - 1]; }
    const T& back() const { return items[length - 1]; }

    void push(const T& value) {
        reserve(length + 1);
        items[length++] = value;
    }

    void insert(int index, const T& value) {
        reserve(length + 1);
        for (int i = length; i > index; --i)
            items[i] = items[i - 1];
        items[index] = value;
        ++length;
    }

    void remove(int index) {
        for (int i = index + 1; i < length; ++i)
            items[i - 1] = items[i];
        items[--length] = T();
    }

    T pop() {
        T value = back();
        items[--length] = T();
        return value;
    }

    void clear() {
        while (length > 0)
            items[--length] = T();
    }
};

#endif
