//
// Created by jianp on 2026/1/2.
//

#include "../header/threadCache.h"

void* threadCache::Allocate(size_t size) {
    assert(size <= MAX_BYTES);

    size_t alignSize = sizeClass::RoundUp(size);
    size_t index = sizeClass::index(size);

    if(!freeLists_[index].empty()) {
        return freeLists_[index].Pop();
    }else {
        return fetchFromCentralCache(index, alignSize);
    }
}

void threadCache::Deallocate(void *obj, size_t size) {
    assert(obj);
    assert(size > 0);

    size_t index = sizeClass::index(size);
    freeLists_[index].Push(obj);

    if(freeLists_[index].Size() >= freeLists_[index].maxSize()) {
        listTooLong(freeLists_[index], size);
    }
}

void* threadCache::fetchFromCentralCache(size_t index, size_t alignSize) {
    size_t batchNum = std::min(freeLists_[index].maxSize(), sizeClass::numMoveSize(alignSize));

    if(batchNum == freeLists_[index].maxSize()) {
        freeLists_[index].maxSize()++;
    }

    void* start = nullptr;
    void* end = nullptr;

    size_t actualNum = centralCache::getInstance()->fetchRangeObj(start, end, batchNum, alignSize);

    assert(actualNum >= 1);

    if(actualNum == 1) {
        assert(start == end);
        return start;
    }else {
        freeLists_[index].pushRange(objNext(start), end, actualNum - 1);
        return start;
    }
}

void threadCache::listTooLong(FreeList &list, size_t size) {
    void* start = nullptr;
    void* end = nullptr;

    list.popRange(start, end, list.maxSize());
    centralCache::getInstance()->releaseListToSpans(start, size);
}

