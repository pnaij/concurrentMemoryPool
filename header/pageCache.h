//
// Created by jianp on 2026/1/3.
//

#ifndef CONCURRENTMEMORYPOOL_PAGECACHE_H
#define CONCURRENTMEMORYPOOL_PAGECACHE_H

#include "Common.h"

class pageCache {
public:
    static pageCache* getInstance() {
        return &sInst_;
    }

    std::mutex& getMutex() {
        return pageMtx_;
    }

    Span* newSpan(size_t k);

    Span* mapObjectToSpan(void* obj);

    void releaseSpanToPageCache(Span* span);

private:
    pageCache() {}

    pageCache(const pageCache& other) = delete;
    pageCache& operator=(const pageCache& other) = delete;

    spanList spanLists_[PAGE_NUM];
    std::mutex pageMtx_;
    static pageCache sInst_;
//    std::unordered_map<PageID, Span*> idSpanMap_;
    TCMalloc_PageMap2<32 - PAGE_SHIFT> idSpanMap_;
    objectPool<Span> spanPool_;
};


#endif //CONCURRENTMEMORYPOOL_PAGECACHE_H
