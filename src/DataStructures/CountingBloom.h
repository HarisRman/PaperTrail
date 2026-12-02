#ifndef PAPERTRAIL_COUNTING_BLOOM_H
#define PAPERTRAIL_COUNTING_BLOOM_H

#include "Array.h"
#include "Hashing.h"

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
