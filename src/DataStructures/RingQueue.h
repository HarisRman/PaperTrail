#ifndef PAPERTRAIL_RING_QUEUE_H
#define PAPERTRAIL_RING_QUEUE_H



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

#endif
