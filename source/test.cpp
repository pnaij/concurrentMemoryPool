//
// Created by jianp on 2025/12/29.
//

#include "../header/objectPool.h"

#include <iostream>
#include <vector>

struct TreeNode {
    int val;
    TreeNode *left, *right;

    TreeNode() : val(0), left(nullptr), right(nullptr) {}
};

void testObjectPool() {
    const size_t rounds = 10;
    const size_t N = 1000000;

    std::vector<TreeNode*> v1;
    v1.reserve(N);

    size_t begin1 = clock();
    for(size_t j = 0;j < rounds; j++) {
        for(int i = 0;i < N; i++) {
            v1.push_back(new TreeNode);
        }

        for(int i = 0;i < N; i++) {
            delete v1[i];
        }
        v1.clear();
    }
    size_t end1 = clock();

    std::vector<TreeNode*> v2;
    v2.reserve(N);

    objectPool<TreeNode> pool;
    size_t begin2 = clock();
    for(size_t j = 0;j < rounds; j++) {
        for(int i = 0;i < N; i++) {
            v2.push_back(pool.New());
        }
        for(int i = 0;i < N; i++) {
            pool.Delete(v2[i]);
        }
        v2.clear();
    }
    size_t end2 = clock();

    std::cout << "new cost time:" << end1 - begin1 << std::endl;
    std::cout << "object pool cost time:" << end2 - begin2 << std::endl;
}

int main() {
    testObjectPool();

    return 0;
}

