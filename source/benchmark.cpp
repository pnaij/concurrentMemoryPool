//
// Created by jianp on 2026/1/5.
//

#include "../header/concurrentAlloc.h"

// ntimes 一轮申请和释放内存的次数
// rounds 轮次
// nwors表示创建多少个线程
void BenchmarkMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
    std::vector<std::thread> vthread(nworks);
    std::atomic<size_t> malloc_costtime = 0;
    std::atomic<size_t> free_costtime = 0;

    for (size_t k = 0; k < nworks; ++k)
    {
        vthread[k] = std::thread([&, k]() {
            std::vector<void*> v;
            v.reserve(ntimes);

            for (size_t j = 0; j < rounds; ++j)
            {
                size_t begin1 = clock();
                for (size_t i = 0; i < ntimes; i++)
                {
//                    v.push_back(malloc(16)); // 每一次申请同一个桶中的块
                    v.push_back(malloc((16 + i) % 8192 + 1));// 每一次申请不同桶中的块
                }
                size_t end1 = clock();

                size_t begin2 = clock();
                for (size_t i = 0; i < ntimes; i++)
                {
                    free(v[i]);
                }
                size_t end2 = clock();
                v.clear();

                malloc_costtime += (end1 - begin1);
                free_costtime += (end2 - begin2);
            }
        });
    }

    for (auto& t : vthread)
    {
        t.join();
    }

    printf("%u个线程%u轮次，每轮次malloc %u次: 花费：%u ms\n",
           nworks, rounds, ntimes, malloc_costtime.load());

    printf("%u个线程并发执行%u轮次，每轮次free %u次: 花费：%u ms\n",
           nworks, rounds, ntimes, free_costtime.load());

    printf("%u个线程并发malloc&free %u次，总计花费：%u ms\n",
           nworks, nworks * rounds * ntimes, malloc_costtime.load() + free_costtime.load());
}


// 								单轮次申请释放次数 线程数 轮次
void BenchmarkConcurrentMalloc(size_t ntimes, size_t nworks, size_t rounds)
{
    std::vector<std::thread> vthread(nworks);
    std::atomic<size_t> malloc_costtime = 0;
    std::atomic<size_t> free_costtime = 0;

    for (size_t k = 0; k < nworks; ++k)
    {
        vthread[k] = std::thread([&]() {
            std::vector<void*> v;
            v.reserve(ntimes);

            for (size_t j = 0; j < rounds; ++j)
            {
                size_t begin1 = clock();
                for (size_t i = 0; i < ntimes; i++)
                {
//                    v.push_back(concurrentAlloc(16));
                    v.push_back(concurrentAlloc((16 + i) % 8192 + 1));
                }
                size_t end1 = clock();

                size_t begin2 = clock();
                for (size_t i = 0; i < ntimes; i++)
                {
                    concurrentFree(v[i]);
                }
                size_t end2 = clock();
                v.clear();

                malloc_costtime += (end1 - begin1);
                free_costtime += (end2 - begin2);
            }
        });
    }

    for (auto& t : vthread)
    {
        t.join();
    }

    printf("%u个线程并发执行%u轮次，每轮次concurrent alloc %u次: 花费：%u ms\n",
           nworks, rounds, ntimes, malloc_costtime.load());

    printf("%u个线程并发执行%u轮次，每轮次concurrent dealloc %u次: 花费：%u ms\n",
           nworks, rounds, ntimes, free_costtime.load());

    printf("%u个线程并发concurrent alloc&dealloc %u次，总计花费：%u ms\n",
           nworks, nworks * rounds * ntimes, malloc_costtime.load() + free_costtime.load());
}

int main()
{
    size_t n = 1000;
    std::cout << "==========================================================" << std::endl;
    // 这里表示10个线程，每个线程申请1万次，总共申请100万次
    BenchmarkConcurrentMalloc(n, 100, 10);
    std::cout << std::endl << std::endl;

    // 这里表示10个线程，每个线程申请1万次，总共申请100万次
    BenchmarkMalloc(n, 100, 10);
    std::cout << "==========================================================" << std::endl;

    return 0;
}