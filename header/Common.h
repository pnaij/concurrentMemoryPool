//
// Created by jianp on 2026/1/2.
//

#ifndef CONCURRENTMEMORYPOOL_COMMON_H
#define CONCURRENTMEMORYPOOL_COMMON_H

#include "objectPool.h"

#include <iostream>
#include <vector>
#include <cassert>
#include <thread>
#include <unordered_map>

#ifdef _WIN32
#include <Windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

using PageID = size_t;

static const size_t FREE_LIST_NUM = 208;
static const size_t MAX_BYTES = 256 * 1024;
static const size_t PAGE_NUM = 129;
static const size_t PAGE_SHIFT = 13;    //一页8KB

inline static void systemFree(void* ptr) {
    VirtualFree(ptr, 0, MEM_RELEASE);
}

static void*& objNext(void* obj) {
    return *(void**)obj;
}

class FreeList {
public:
    void Push(void* obj) {
        assert(obj);

        objNext(obj) = freeList_;
        freeList_ = obj;

        size_++;
    }

    void* Pop() {
        assert(freeList_);
        void* obj = freeList_;
        freeList_ = objNext(obj);
        size_--;

        return obj;
    }

    bool empty() {
        return freeList_ == nullptr;
    }

    size_t& maxSize() {
        return maxSize_;
    }

    void pushRange(void* start, void* end, size_t size) {
        objNext(end) = freeList_;
        freeList_ = start;
        size_ += size;
    }

    void popRange(void*& start, void*& end, size_t n) {
        assert(n <= size_);

        start = end = freeList_;
        for(size_t i = 0;i < n - 1; i++) {
            end = objNext(end);
        }

        freeList_ = objNext(end);
        objNext(end) = nullptr;
        size_ -= n;
    }

    size_t Size() {
        return size_;
    }

private:
    void* freeList_ = nullptr;
    size_t maxSize_ = 1;

    size_t size_ = 0;
};

class sizeClass {
public:
    static size_t RoundUp(size_t size) {//求对齐之后的字节数函数
        if(size <= 128) {
            return RoundUp_(size, 8);
        }else if(size <= 1024) {
            return RoundUp_(size, 16);
        }else if(size <= 8 * 1024) {
            return RoundUp_(size, 128);
        }else if(size <= 64 * 1024) {
            return RoundUp_(size, 1024);
        }else if(size <= 256 * 1024) {
            return RoundUp_(size, 8 * 1024);
        }else {
            return RoundUp_(size, 1 << PAGE_SHIFT);
        }
    }

    static size_t RoundUp_(size_t size, size_t alignNum) {
        return ((size + alignNum - 1) & ~(alignNum - 1));
    }

    static size_t index_(size_t size, size_t align_shift) {//这里对下标的计算值得记忆学习
        return ((size + (1 << align_shift) - 1) >> align_shift) - 1;
    }

    static inline size_t index(size_t size) {//求size在对应的freelists桶中的下标
        assert(size <= MAX_BYTES);

        static int group_array[4] = {16, 56, 56, 56};
        if(size <= 128) {
            return index_(size, 3);
        }else if(size <= 1024) {
            return index_(size - 128, 4) + group_array[0];
        }else if(size <= 8 * 1024) {
            return index_(size - 1024, 7) + group_array[0] + group_array[1];
        }else if(size <= 64 * 1024) {
            return index_(size - 8 * 1024, 10) + group_array[0] + group_array[1] + group_array[2];
        }else if(size <= 256 * 1024) {
            return index_(size - 64 * 1024, 13) + group_array[0] + group_array[1] + group_array[2] + group_array[3];
        }else {
            assert(false);
        }

        return -1;
    }

    static size_t numMoveSize(size_t size) {
        assert(size > 0);

        int num = MAX_BYTES / size;

        if(num > 512) {
            num = 512;
        }

        if(num < 2) {
            num = 2;
        }

        return num;
    }

    static size_t numMovePage(size_t size) {
        size_t num = numMoveSize(size);

        size_t npage = num * size;
        npage >>= PAGE_SHIFT;

        if(npage == 0) {
            npage = 1;
        }

        return npage;
    }
};

struct Span {
public:
    PageID pageID_ = 0;
    size_t n_ = 0;
    size_t objSize_ = 0;

    void* freeList_ = nullptr;
    size_t use_count = 0;

    Span* prev_ = nullptr;
    Span* next_ = nullptr;

    bool isUsed_ = false;
};

class spanList {
public:
    spanList() {
        head_ = new Span;

        head_->next_ = head_;
        head_->prev_ = head_;
    }

    void insert(Span* pos, Span* ptr) {
        assert(pos);
        assert(ptr);

        Span* prev = pos->prev_;

        prev->next_ = ptr;
        ptr->prev_ = prev;

        ptr->next_ = pos;
        pos->prev_ = ptr;
    }

    void erase(Span* pos) {
        assert(pos);
        assert(pos != head_);

        Span* prev = pos->prev_;
        Span* next = pos->next_;

        prev->next_ = next;
        next->prev_ = prev;
    }

    std::mutex& getMutex() {
        return mtx_;
    }

    Span* begin() {
        return head_->next_;
    }

    Span* end() {
        return head_;
    }

    void pushFront(Span* span) {
        insert(begin(), span);
    }

    bool empty() {
        return head_->next_ == head_;
    }

    Span* popFront() {
        Span* front = head_->next_;
        erase(front);

        return front;
    }

private:
    Span* head_;
    std::mutex mtx_;
};

template<int BITS>
class TCMalloc_PageMap1 {
private:
    static const int LENGTH = 1 << BITS;
    void** array_;

public:
    typedef uintptr_t number;

    explicit TCMalloc_PageMap1() {
        size_t size = sizeof(void*) << BITS;
        size_t alignSize = sizeClass::RoundUp_(size, 1 << PAGE_SHIFT);

        array_ = (void**) systemAlloc(alignSize >> PAGE_SHIFT);
        memset(array_, 0, sizeof(void*) << BITS);
    }

    void* get(number k) const {
        if((k >> BITS) > 0) {
            return NULL;
        }

        return array_[k];
    }

    void set(number k, void* v) {
        array_[k] = v;
    }
};

template<int BITS>
class TCMalloc_PageMap2 {
private:
    static const int ROOT_BITS = 5;
    static const int ROOT_LENGTH = 1 << ROOT_BITS;

    static const int LEAF_BITS = BITS - ROOT_BITS;
    static const int LEAF_LENGTH = 1 << LEAF_BITS;

    struct Leaf {
        void* values[LEAF_LENGTH];
    };

    Leaf* root_[ROOT_LENGTH];

public:
    typedef uintptr_t number;

    explicit TCMalloc_PageMap2() {
        memset(root_, 0, sizeof(root_));
        preAllocateMoreMemory();
    }

    void* get(number k) const {
        const number i1 = k >> LEAF_BITS;
        const number i2 = k & (LEAF_LENGTH - 1);
        if((k >> BITS) > 0 || root_[i1] == NULL) {
            return NULL;
        }

        return root_[i1]->values[i2];
    }

    void set(number k, void* v) {
        const number i1 = k >> LEAF_BITS;
        const number i2 = k & (LEAF_LENGTH - 1);
        assert(i1 < ROOT_LENGTH);
        root_[i1]->values[i2] = v;
    }

    bool Ensure(number start, size_t n) {
        for(number key = start;key <= start + n - 1;) {
            const number i1 = key >> LEAF_BITS;

            if(i1 >= ROOT_LENGTH) {
                return false;
            }

            if(root_[i1] == NULL) {
                static objectPool<Leaf> leafPool;
                Leaf* leaf = (Leaf*)leafPool.New();

                memset(leaf, 0, sizeof(*leaf));
                root_[i1] = leaf;
            }

            key = ((key >> LEAF_BITS) + 1) << LEAF_BITS;
        }

        return true;
    }

    void preAllocateMoreMemory() {
        Ensure(0, 1 << BITS);
    }
};

#endif //CONCURRENTMEMORYPOOL_COMMON_H
