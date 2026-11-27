#pragma once
#include <cstddef>

class CircularQueue {
private:
    int* data_;
    size_t front_;
    size_t rear_;
    size_t capacity_;

public:
    explicit CircularQueue(size_t maxElements)
        : data_(new int[maxElements + 1]),
          front_(0),
          rear_(0),
          capacity_(maxElements + 1) {}

    ~CircularQueue() { delete[] data_; }

    CircularQueue(const CircularQueue&) = delete;
    CircularQueue& operator=(const CircularQueue&) = delete;

    bool empty() const { return front_ == rear_; }

    bool full() const { return (rear_ + 1) % capacity_ == front_; }

    size_t size() const { return (rear_ + capacity_ - front_) % capacity_; }

    bool push(int value) {
        if (full()) return false;
        data_[rear_] = value;
        rear_ = (rear_ + 1) % capacity_;
        return true;
    }

    bool pop(int& out) {
        if (empty()) return false;
        out = data_[front_];
        front_ = (front_ + 1) % capacity_;
        return true;
    }
};
