//
// Created by jianp on 2026/1/3.
//

#include "../header/pageCache.h"

pageCache pageCache::sInst_;

Span* pageCache::newSpan(size_t k) {
    assert(k > 0);

    if(k >= PAGE_NUM) {
        void* ptr = systemAlloc(k);
        Span* span = spanPool_.New();

        span->pageID_ = ((PageID)ptr >> PAGE_SHIFT);
        span->n_= k;

        idSpanMap_.set(span->pageID_, span);
        return span;
    }

    if(!spanLists_[k].empty()) {
        Span* span = spanLists_[k].popFront();

        for(PageID i = 0;i < span->n_; i++) {
            idSpanMap_.set(span->pageID_ + i, span);
        }

        return span;
    }

    for(size_t i = k + 1;i < PAGE_NUM; i++) {
        if(!spanLists_[i].empty()) {
            Span* nSpan = spanLists_[i].popFront();

            Span* kSpan = spanPool_.New();
            kSpan->pageID_ = nSpan->pageID_;
            kSpan->n_ = k;

            nSpan->pageID_ += k;
            nSpan->n_ -= k;

            spanLists_[nSpan->n_].pushFront(nSpan);

            idSpanMap_.set(nSpan->pageID_, nSpan);
            idSpanMap_.set(nSpan->pageID_ + nSpan->n_ - 1, nSpan);

            for(PageID i = 0;i < kSpan->n_; i++) {
                idSpanMap_.set(kSpan->pageID_ + i, kSpan);
            }

            return kSpan;
        }
    }

    void* ptr = systemAlloc(PAGE_NUM - 1);
    Span* bigSpan = spanPool_.New();

    bigSpan->pageID_ = ((PageID)ptr) >> PAGE_SHIFT;
    bigSpan->n_ = PAGE_NUM - 1;

    spanLists_[PAGE_NUM - 1].pushFront(bigSpan);

    return newSpan(k);
}

Span* pageCache::mapObjectToSpan(void *obj) {
    PageID id = ((PageID)obj >> PAGE_SHIFT);

//    std::unique_lock<std::mutex> lock(pageMtx_);

    auto ret = idSpanMap_.get(id);
    if(ret != nullptr) {
        return (Span*)ret;
    }else {
        assert(false);
        return nullptr;
    }
}

void pageCache::releaseSpanToPageCache(Span *span) {
    if(span->n_ >= PAGE_NUM) {
        void* ptr = (void*)(span->pageID_ << PAGE_SHIFT);
        systemFree(ptr);
        spanPool_.Delete(span);

        return ;
    }

    while(true) {//向左合并
        PageID leftID = span->pageID_ - 1;
        auto ret = idSpanMap_.get(leftID);

        if(ret == nullptr) {
            break;
        }

        Span* leftSpan = (Span*)ret;
        if(leftSpan->isUsed_) {
            break;
        }

        if(leftSpan->n_ + span->n_ > PAGE_NUM - 1) {
            break;
        }

        span->pageID_ = leftSpan->pageID_;
        span->n_ += leftSpan->n_;

        spanLists_[leftSpan->n_].erase(leftSpan);
        spanPool_.Delete(leftSpan);
    }

    while(true) {//向右合并
        PageID rightID = span->pageID_ + span->n_;
        auto ret = idSpanMap_.get(rightID);

        Span* rightSpan = (Span*)ret;
        if(rightSpan == nullptr) {
            break;
        }

        if(rightSpan->isUsed_) {
            break;
        }

        if(rightSpan->n_ + span->n_ > PAGE_NUM - 1) {
            break;
        }

        span->n_ += rightSpan->n_;

        spanLists_[rightSpan->n_].erase(rightSpan);
        spanPool_.Delete(rightSpan);
    }

    spanLists_[span->n_].pushFront(span);
    span->isUsed_ = false;

    idSpanMap_.set(span->pageID_, span);
    idSpanMap_.set(span->pageID_ + span->n_ - 1, span);
}