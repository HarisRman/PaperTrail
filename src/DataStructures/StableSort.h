#ifndef PAPERTRAIL_STABLE_SORT_H
#define PAPERTRAIL_STABLE_SORT_H

#include "Array.h"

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

#endif
