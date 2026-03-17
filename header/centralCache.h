//
// Created by jianp on 2026/1/3.
//

#ifndef CONCURRENTMEMORYPOOL_CENTRALCACHE_H
#define CONCURRENTMEMORYPOOL_CENTRALCACHE_H

#include "Common.h"
#include "pageCache.h"

class centralCache {
public:
    static centralCache* getInstance() {
        return &sInst_;
    }

    Span* getOneSpan(spanList& list, size_t size);

    size_t fetchRangeObj(void*& start, void*& end, size_t batchNum, size_t size);

    void releaseListToSpans(void* start, size_t size);
private:
    centralCache() {}

    centralCache(const centralCache& other) = delete;
    centralCache& operator=(const centralCache& other) = delete;

    spanList spanLists_[FREE_LIST_NUM];
    static centralCache sInst_;
};

#endif //CONCURRENTMEMORYPOOL_CENTRALCACHE_H
