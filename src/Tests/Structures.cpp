#include "../DataStructures/Index.h"
#include "../DataStructures/LineTree.h"
#include "../DataStructures/Array.h"
#include "../DataStructures/Bloom.h"
#include "../DataStructures/CountingBloom.h"
#include "../DataStructures/HashMap.h"
#include "../DataStructures/MinHeap.h"
#include "../DataStructures/RingQueue.h"
#include "../DataStructures/StableSort.h"
#include "../DataStructures/Stack.h"
#include <cassert>
#include <iostream>

static void checkArray() {
    Array<int> values;
    for (int i = 0; i < 100; ++i)
        values.push(i);
    values.insert(2, 500);
    assert(values.get(1) == 1 && values.get(2) == 500 && values.get(3) == 2);
    values.remove(2);
    Array<int> copy = values;
    assert(values.pop() == 99 && copy.size() == 100);
    copy.swap(values);
    assert(copy.size() == 99 && values[99] == 99);
}

static void checkQueueAndStack() {
    RingQueue<int> queue;
    Stack<int> stack;
    for (int i = 1; i <= 4; ++i) {
        queue.push(i);
        stack.push(i);
    }
    assert(queue.pop() == 1 && queue.pop() == 2);
    for (int i = 5; i <= 8; ++i)
        queue.push(i);
    for (int i = 3; i <= 8; ++i)
        assert(queue.get(i - 3) == i);
    for (int i = 3; i <= 8; ++i)
        assert(queue.pop() == i);
    for (int i = 4; i >= 1; --i)
        assert(stack.pop() == i);
    assert(queue.empty() && stack.empty());
}

static void checkMap() {
    HashMap<Id, int> map;
    for (Id i = 1; i <= 128; ++i)
        map.put(i * 8, static_cast<int>(i));
    for (Id i = 1; i <= 128; ++i)
        assert(map.get(i * 8) == static_cast<int>(i));
    map.remove(96);
    map.put(8, 900);
    assert(map.size() == 127 && !map.contains(96) && map.get(8) == 900);
}

struct Item {
    int key;
    int order;
};

static bool descending(const Item& a, const Item& b) {
    return a.key > b.key;
}

static void checkHeapAndSort() {
    MinHeap<int> heap;
    const int values[] = {10, 71, 5, 40, 92};
    for (int value : values) {
        if (heap.size() < 3)
            heap.push(value);
        else if (heap.top() < value)
            heap.replace(value);
    }
    assert(heap.pop() == 40 && heap.pop() == 71 && heap.pop() == 92);

    Array<Item> items;
    items.push(Item{1, 0});
    items.push(Item{2, 1});
    items.push(Item{1, 2});
    stableSort(items, descending);
    assert(items[0].order == 1 && items[1].order == 0 && items[2].order == 2);
}

static void checkLineTree() {
    LineTree text;
    text.insert(0, Line{1, "A", "alice"});
    text.insert(1, Line{3, "C", "alice"});
    text.insert(1, Line{2, "B", "bob"});
    string reason;
    assert(text.valid(reason));
    assert(text.select(2) == text.find(2));
    assert(LineTree::rank(text.find(3)) == 3);
    text.erase(text.find(2));
    assert(text.valid(reason) && text.size() == 2);
    assert(text.select(2)->line.id == 3 && text.find(2) == nullptr);
    text.insert(0, Line{4, "Z", "carol"});
    text.edit(text.find(4), Line{4, "two words", "bob"});
    assert(text.valid(reason) && text.byteCount() == 14);
}

static void checkIndex() {
    Index index;
    for (int i = 1; i <= 128; ++i) {
        string word = "key" + std::to_string(i);
        index.add(word, Posting{2, 8});
        index.add(word, Posting{1, 10});
        assert(index.valid());
        assert((*index.find(word))[0].file == 1);
    }
    for (int i = 128; i >= 1; --i) {
        string word = "key" + std::to_string(i);
        index.remove(word, Posting{2, 8});
        index.remove(word, Posting{1, 10});
        assert(index.valid() && index.find(word) == nullptr);
    }
    assert(index.leafFor("")->count == 0);
}

static void checkFilters() {
    Bloom first;
    Bloom second;
    first.reset(128, 3);
    second.reset(128, 3);
    first.add("apples");
    second.add("oranges");
    first.combine(second);
    assert(first.has("apples") && first.has("oranges"));
    CountingBloom counting(1, 1);
    for (int i = 0; i < 17; ++i)
        counting.change("token", 1);
    counting.change("token", -1);
    assert(counting.valid() && counting.saturated() == 1 && counting.has("token"));
}

int main() {
    checkArray();
    checkQueueAndStack();
    checkMap();
    checkHeapAndSort();
    checkLineTree();
    checkIndex();
    checkFilters();
    std::cout << "data structure tests passed\n";
}
