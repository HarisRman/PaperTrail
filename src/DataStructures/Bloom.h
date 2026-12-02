#ifndef PAPERTRAIL_BLOOM_H
#define PAPERTRAIL_BLOOM_H

#include "Array.h"
#include "Hashing.h"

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

#endif
