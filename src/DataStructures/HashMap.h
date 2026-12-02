#ifndef PAPERTRAIL_HASH_MAP_H
#define PAPERTRAIL_HASH_MAP_H

#include "Array.h"
#include "Hashing.h"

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

#endif
