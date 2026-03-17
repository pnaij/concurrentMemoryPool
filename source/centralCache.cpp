//
// Created by jianp on 2026/1/3.
//

#include "../header/centralCache.h"

centralCache centralCache::sInst_;

size_t centralCache::fetchRangeObj(void *&start, void *&end, size_t batchNum, size_t size) {
    size_t index = sizeClass::index(size);

    spanLists_[index].getMutex().lock();
    Span* span = getOneSpan(spanLists_[index], size);
    assert(span);
    assert(span->freeList_);

    start = end = span->freeList_;
    size_t actualNum = 1;

    size_t i = 0;
    while(i < batchNum - 1 && objNext(end) != nullptr) {
        end = objNext(end);
        actualNum++;
        i++;
    }

    span->freeList_ = objNext(end);
    span->use_count += actualNum;
    objNext(end) = nullptr;

    spanLists_[index].getMutex().unlock();

    return actualNum;
}

Span* centralCache::getOneSpan(spanList& list, size_t size) {
    Span* it = list.begin();
    while(it != list.end()) {
        if(it->freeList_ != nullptr) {
            return it;
        }else {
            it = it->next_;
        }
    }
    list.getMutex().unlock();

    size_t k = sizeClass::numMovePage(size);

    pageCache::getInstance()->getMutex().lock();
    Span* span = pageCache::getInstance()->newSpan(k);
    span->isUsed_ = true;
    span->objSize_ = size;
    pageCache::getInstance()->getMutex().unlock();

    char* start = (char*)(span->pageID_ << PAGE_SHIFT);
    char* end = (char*)(start + (span->n_ << PAGE_SHIFT));

    span->freeList_ = start;

    void* tail = start;
    start += size;

    while(start < end) {
        objNext(tail) = start;
        start += size;
        tail = objNext(tail);
    }

    objNext(tail) = nullptr;
    list.getMutex().lock();
    list.pushFront(span);

    return span;
}

void centralCache::releaseListToSpans(void *start, size_t size) {
    size_t index = sizeClass::index(size);

    spanLists_[index].getMutex().lock();

    while(start) {
        void* next = objNext(start);
        Span* span = pageCache::getInstance()->mapObjectToSpan(start);
        objNext(start) = span->freeList_;
        span->freeList_ = start;
        span->use_count--;

        if(span->use_count == 0) {
            spanLists_[index].erase(span);
            span->freeList_ = nullptr;
            span->next_ = nullptr;
            span->prev_ = nullptr;

            spanLists_[index].getMutex().unlock();

            pageCache::getInstance()->getMutex().lock();
            pageCache::getInstance()->releaseSpanToPageCache(span);
            pageCache::getInstance()->getMutex().unlock();

            spanLists_[index].getMutex().lock();
        }

        start = next;
    }

    spanLists_[index].getMutex().unlock();
}