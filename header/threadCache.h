//
// Created by jianp on 2026/1/2.
//

#ifndef CONCURRENTMEMORYPOOL_THREADCACHE_H
#define CONCURRENTMEMORYPOOL_THREADCACHE_H

#include "Common.h"
#include "centralCache.h"

class threadCache {
public:
    void* Allocate(size_t size);

    void Deallocate(void* obj, size_t size);

    void* fetchFromCentralCache(size_t index, size_t alignSize);

    void listTooLong(FreeList& list, size_t size);
private:
    FreeList freeLists_[FREE_LIST_NUM];
};

static thread_local threadCache* pTLSThreadCache = nullptr;

#endif //CONCURRENTMEMORYPOOL_THREADCACHE_H
