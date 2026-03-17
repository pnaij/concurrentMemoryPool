//
// Created by jianp on 2026/1/3.
//

#include "../header/concurrentAlloc.h"

void Alloc1() {
    for(int i = 0;i < 5; i++) {
        concurrentAlloc((size_t)6);
    }
}

void Alloc2() {
    for(int i = 0;i < 5; i++) {
        concurrentAlloc((size_t)7);
    }
}

void concurrentAlloc1() {
    void* ptr1 = concurrentAlloc(5);
    void* ptr2 = concurrentAlloc(8);
    void* ptr3 = concurrentAlloc(4);
    void* ptr4 = concurrentAlloc(6);
    void* ptr5 = concurrentAlloc(3);

    std::cout << ptr1 << std::endl;
    std::cout << ptr2 << std::endl;
    std::cout << ptr3 << std::endl;
    std::cout << ptr4 << std::endl;
    std::cout << ptr5 << std::endl;
}

void concurrentAlloc2() {
    for(int i = 0;i < 1024; i++) {
        void* ptr = concurrentAlloc(5);
        std::cout << ptr << std::endl;
    }

    void* ptr = concurrentAlloc(3);
    std::cout << "-----" << ptr <<  std::endl;
}

void testConcurrentFree1() {
    void* ptr1 = concurrentAlloc(5);
    void* ptr2 = concurrentAlloc(8);
    void* ptr3 = concurrentAlloc(4);
    void* ptr4 = concurrentAlloc(6);
    void* ptr5 = concurrentAlloc(3);
    void* ptr6 = concurrentAlloc(3);
    void* ptr7 = concurrentAlloc(3);

    concurrentFree(ptr1);
    concurrentFree(ptr2);
    concurrentFree(ptr3);
    concurrentFree(ptr4);
    concurrentFree(ptr5);
    concurrentFree(ptr6);
    concurrentFree(ptr7);
}

void MultiThreadAlloc1()
{
    std::vector<void*> v;
    for (size_t i = 0; i < 7; ++i) // 申请7次，正好单个线程能走到pc回收cc中span的那一步
    {
        void* ptr = concurrentAlloc(6); // 申请的都是8B的块空间
        v.push_back(ptr);
    }

    for (auto e : v)
    {
        concurrentFree(e);
    }
}

void MultiThreadAlloc2()
{
    std::vector<void*> v;
    for (size_t i = 0; i < 7; ++i)
    {
        void* ptr = concurrentAlloc(16); // 申请的都是16B的块空间
        v.push_back(ptr);
    }

    for (int i = 0; i < 7; ++i)
    {
        concurrentFree(v[i]);
    }
}

void TestMultiThread()
{
    std::thread t1(MultiThreadAlloc1);
    std::thread t2(MultiThreadAlloc2);

    t1.join();
    t2.join();
}

void bigAlloc() {
    void* ptr1 = concurrentAlloc(257 * 1024);
    concurrentFree(ptr1);

    void* ptr2 = concurrentAlloc(129 * 8 * 1024);
    concurrentFree(ptr2);
}


void AllocTest() {
    std::thread t1(Alloc1);
    t1.join();

    std::thread t2(Alloc2);
    t2.join();
}

void AllocTest1() {
    concurrentAlloc1();
    concurrentAlloc2();
}

int main() {
//    AllocTest();
//    AllocTest1();
//    testConcurrentFree1();
//    TestMultiThread();
//    bigAlloc();
    std::cout << sizeof(void*) << std::endl;

    return 0;
}
