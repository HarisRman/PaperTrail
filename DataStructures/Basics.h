#ifndef PAPERTRAIL_BASICS_H
#define PAPERTRAIL_BASICS_H

#include <cstdint>
#include <string>
#include <climits>

using std::string;
using Id = std::uint64_t;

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

template<class T>
class RingQueue {
    T* items = nullptr;
    int capacity = 0;
    int head = 0;
    int length = 0;

public:
    RingQueue() = default;
    RingQueue(const RingQueue&) = delete;
    RingQueue& operator=(const RingQueue&) = delete;

    ~RingQueue() { delete[] items; }

    int size() const { return length; }
    bool empty() const { return length == 0; }
    const T& get(int i) const { return items[(head + i) % capacity]; }

    void push(const T& value) {
        if (length == capacity) {
            int nextCapacity = capacity == 0 ? 4 : capacity * 2;
            T* next = new T[nextCapacity]();
            for (int i = 0; i < length; ++i)
                next[i] = get(i);
            delete[] items;
            items = next;
            capacity = nextCapacity;
            head = 0;
        }
        items[(head + length) % capacity] = value;
        ++length;
    }

    T pop() {
        T value = items[head];
        items[head] = T();
        head = (head + 1) % capacity;
        --length;
        return value;
    }

    void clear() {
        while (!empty())
            pop();
    }

    void swap(RingQueue& other) {
        T* oldItems = items;
        int oldHead = head;
        int oldLength = length;
        int oldCapacity = capacity;
        items = other.items;
        head = other.head;
        length = other.length;
        capacity = other.capacity;
        other.items = oldItems;
        other.head = oldHead;
        other.length = oldLength;
        other.capacity = oldCapacity;
    }
};

template<class T>
class Stack {
    Array<T> items;

public:
    void push(const T& value) { items.push(value); }
    T pop() { return items.pop(); }
    bool empty() const { return items.empty(); }
};

inline std::uint32_t hashKey(Id id) {
    return static_cast<std::uint32_t>(id * 2654435761ULL);
}

inline std::uint32_t hashKey(const string& value) {
    std::uint32_t hash = 2166136261U;
    for (unsigned char byte : value) {
        hash ^= byte;
        hash *= 16777619U;
    }
    return hash;
}

template<class K, class V>
class HashMap {
    struct Entry {
        K key;
        V value;
        Entry* next;
    };

    Entry** buckets;
    int bucketCount = 8;
    int length = 0;

    void grow() {
        int nextCount = bucketCount * 2;
        Entry** next = new Entry*[nextCount]();
        Entry** tails = new Entry*[nextCount]();
        for (int i = 0; i < bucketCount; ++i) {
            Entry* entry = buckets[i];
            while (entry != nullptr) {
                Entry* following = entry->next;
                int bucket = hashKey(entry->key) % nextCount;
                if (tails[bucket] == nullptr)
                    next[bucket] = entry;
                else
                    tails[bucket]->next = entry;
                tails[bucket] = entry;
                entry->next = nullptr;
                entry = following;
            }
        }
        delete[] tails;
        delete[] buckets;
        buckets = next;
        bucketCount = nextCount;
    }

public:
    HashMap() : buckets(new Entry*[8]()) {}
    HashMap(const HashMap&) = delete;
    HashMap& operator=(const HashMap&) = delete;

    ~HashMap() {
        clear();
        delete[] buckets;
    }

    int size() const { return length; }

    void clear() {
        for (int i = 0; i < bucketCount; ++i) {
            while (buckets[i] != nullptr) {
                Entry* entry = buckets[i];
                buckets[i] = entry->next;
                delete entry;
            }
        }
        length = 0;
    }

    void swap(HashMap& other) {
        Entry** oldBuckets = buckets;
        int oldCount = bucketCount;
        int oldLength = length;
        buckets = other.buckets;
        bucketCount = other.bucketCount;
        length = other.length;
        other.buckets = oldBuckets;
        other.bucketCount = oldCount;
        other.length = oldLength;
    }

    V* find(const K& key) const {
        Entry* entry = buckets[hashKey(key) % bucketCount];
        while (entry != nullptr) {
            if (entry->key == key)
                return &entry->value;
            entry = entry->next;
        }
        return nullptr;
    }

    V get(const K& key) const {
        V* value = find(key);
        return value == nullptr ? V() : *value;
    }

    bool contains(const K& key) const { return find(key) != nullptr; }

    void put(const K& key, const V& value) {
        Entry** slot = &buckets[hashKey(key) % bucketCount];
        while (*slot != nullptr) {
            if ((*slot)->key == key) {
                (*slot)->value = value;
                return;
            }
            slot = &(*slot)->next;
        }
        *slot = new Entry{key, value, nullptr};
        ++length;
        if (4 * length > 3 * bucketCount)
            grow();
    }

    void remove(const K& key) {
        Entry** slot = &buckets[hashKey(key) % bucketCount];
        while (*slot != nullptr && (*slot)->key != key)
            slot = &(*slot)->next;
        if (*slot != nullptr) {
            Entry* entry = *slot;
            *slot = entry->next;
            delete entry;
            --length;
        }
    }

    void keys(Array<K>& result) const {
        for (int i = 0; i < bucketCount; ++i)
            for (Entry* entry = buckets[i]; entry != nullptr; entry = entry->next)
                result.push(entry->key);
    }
};

template<class T, class Less>
void stableSort(Array<T>& items, Less less) {
    for (int i = 1; i < items.size(); ++i) {
        T value = items[i];
        int j = i;
        while (j > 0 && less(value, items[j - 1])) {
            items[j] = items[j - 1];
            --j;
        }
        items[j] = value;
    }
}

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

inline std::uint32_t secondHash(const string& value) {
    std::uint32_t hash = 5381;
    for (unsigned char byte : value)
        hash = hash * 33 + byte;
    return hash | 1U;
}

inline int bloomPosition(Id first, Id second, int i, int slots) {
    return static_cast<int>((first + static_cast<Id>(i) * second) % slots);
}

class Bloom {
    Array<unsigned char> bytes;
    int bits = 0;
    int hashes = 0;

public:
    void reset(int count, int k) {
        bits = count;
        hashes = k;
        bytes.clear();
        int byteCount = bits / 8 + (bits % 8 != 0);
        bytes.reserve(byteCount);
        for (int i = 0; i < byteCount; ++i)
            bytes.push(0);
    }

    void add(const string& value) {
        Id first = hashKey(value);
        Id second = secondHash(value);
        for (int i = 0; i < hashes; ++i) {
            int bit = bloomPosition(first, second, i, bits);
            bytes[bit / 8] |= static_cast<unsigned char>(1U << (bit % 8));
        }
    }

    bool has(const string& value) const {
        Id first = hashKey(value);
        Id second = secondHash(value);
        for (int i = 0; i < hashes; ++i) {
            int bit = bloomPosition(first, second, i, bits);
            if ((bytes[bit / 8] & (1U << (bit % 8))) == 0)
                return false;
        }
        return true;
    }

    void combine(const Bloom& other) {
        for (int i = 0; i < bytes.size(); ++i)
            bytes[i] |= other.bytes[i];
    }
};

class CountingBloom {
    Array<unsigned char> counters;
    int hashes;

public:
    CountingBloom(int slots, int k) : hashes(k) {
        counters.reserve(slots);
        for (int i = 0; i < slots; ++i)
            counters.push(0);
    }

    void change(const string& value, int delta) {
        Id first = hashKey(value);
        Id second = secondHash(value);
        for (int i = 0; i < hashes; ++i) {
            unsigned char& counter = counters[bloomPosition(first, second, i, counters.size())];
            // a saturated counter can still stand for more words
            if (counter < 15 && (delta > 0 || counter > 0))
                counter = static_cast<unsigned char>(counter + delta);
        }
    }

    bool has(const string& value) const {
        Id first = hashKey(value);
        Id second = secondHash(value);
        for (int i = 0; i < hashes; ++i)
            if (counters[bloomPosition(first, second, i, counters.size())] == 0)
                return false;
        return true;
    }

    bool valid() const {
        for (int i = 0; i < counters.size(); ++i)
            if (counters[i] > 15)
                return false;
        return true;
    }

    int saturated() const {
        int count = 0;
        for (int i = 0; i < counters.size(); ++i)
            if (counters[i] == 15)
                ++count;
        return count;
    }
};

#endif
