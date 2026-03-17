//
// Created by jianp on 2026/1/3.
//

#ifndef CONCURRENTMEMORYPOOL_CONCURRENTALLOC_H
#define CONCURRENTMEMORYPOOL_CONCURRENTALLOC_H

#include "threadCache.h"

void* concurrentAlloc(size_t size) {
    if(size > MAX_BYTES) {
        size_t alignSize = sizeClass::RoundUp(size);
        size_t k = alignSize >> PAGE_SHIFT;

        pageCache::getInstance()->getMutex().lock();
        Span* span = pageCache::getInstance()->newSpan(k);
        pageCache::getInstance()->getMutex().unlock();

        void* ptr = (void*)(span->pageID_ << PAGE_SHIFT);
        return ptr;
    }else {
//        std::cout << std::this_thread::get_id() << " " << pTLSThreadCache << std::endl;

        if(pTLSThreadCache == nullptr) {
            static objectPool<threadCache> objectPool;
            objectPool.getMutex().lock();
            pTLSThreadCache = objectPool.New();
            objectPool.getMutex().unlock();
        }

        return pTLSThreadCache->Allocate(size);
    }
}

void concurrentFree(void* obj) {
    assert(obj);

    Span* span = pageCache::getInstance()->mapObjectToSpan(obj);
    size_t size = span->objSize_;

    if(size > MAX_BYTES) {
        pageCache::getInstance()->getMutex().lock();
        pageCache::getInstance()->releaseSpanToPageCache(span);
        pageCache::getInstance()->getMutex().unlock();
    }else {
        pTLSThreadCache->Deallocate(obj, size);
    }

}

#endif //CONCURRENTMEMORYPOOL_CONCURRENTALLOC_H
