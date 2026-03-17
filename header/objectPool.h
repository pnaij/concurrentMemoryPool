//
// Created by jianp on 2025/12/29.
//

#ifndef CONCURRENTMEMORYPOOL_OBJECTPOOL_H
#define CONCURRENTMEMORYPOOL_OBJECTPOOL_H

#include <mutex>
#include <iostream>

#ifdef _WIN32
#include <Windows.h>
#else
#include <sys/mman.h>
#include <unistd.h>
#endif

static void* systemAlloc(size_t kpage) {
#ifdef _WIN32
    void* ptr = VirtualAlloc(0, kpage << 13, MEM_COMMIT | MEM_RESERVE, PAGE_READWRITE);
#else
    size_t page_size = (size_t)sysconf(_SC_PAGESIZE); // 获取系统页大小
    size_t size = (kpage << 13); // 按系统页大小计算总内存
    void* ptr = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
#endif
    if(ptr == nullptr) {
        throw std::bad_alloc();
    }

    return ptr;
}

template<typename T>
class objectPool {
public:
    T* New() {
        T* obj = nullptr;

        if(freelist_) {
            void* next = *(void**)freelist_;
            obj = (T*)freelist_;
            freelist_ = next;
        }else {
            if(remanentBytes_ < sizeof(T)) {
                remanentBytes_ = 128 * 1024;
                memory_ = (char*)systemAlloc(remanentBytes_ >> 13);
            }

            obj = (T*)memory_;
            size_t objSize = sizeof(T) < sizeof(void*) ? sizeof(void*) : sizeof(T);
            memory_ += objSize;
            remanentBytes_ -= objSize;
        }

        new(obj)T;
        return obj;
    }

    void Delete(T* obj) {
        obj->~T();

        *(void**)obj = freelist_;
        freelist_ = obj;
    }

    std::mutex& getMutex() {
        return poolMtx_;
    }

private:
    char* memory_ = nullptr;
    void* freelist_ = nullptr;
    size_t remanentBytes_ = 0;
    std::mutex poolMtx_;
};

#endif //CONCURRENTMEMORYPOOL_OBJECTPOOL_H
