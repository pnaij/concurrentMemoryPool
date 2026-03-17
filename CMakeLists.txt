cmake_minimum_required(VERSION 4.0)
project(concurrentMemoryPool)

set(CMAKE_CXX_STANDARD 20)

# 设置C++标准（匹配你的代码，建议c++17）
set(CMAKE_CXX_STANDARD_REQUIRED ON)

#set(CMAKE_C_FLAGS "${CMAKE_C_FLAGS} -m32")
#set(CMAKE_CXX_FLAGS "${CMAKE_CXX_FLAGS} -m32")

# 核心：列出所有需要编译的源文件（必须包含threadCache.cpp）
add_executable(
        unitTest  # 生成的可执行程序名（和你手动编译的一致）
        source/unitTest.cpp  # 测试文件
        source/threadCache.cpp  # threadCache的实现文件（关键！必须加）
        source/centralCache.cpp
        source/pageCache.cpp
        # 若还有其他依赖文件（如centralCache.cpp、pageCache.cpp），都加在这里
)

add_executable(
        benchmarktest
        source/benchmark.cpp
        source/threadCache.cpp  # threadCache的实现文件（关键！必须加）
        source/centralCache.cpp
        source/pageCache.cpp
)

# 若代码用到线程（如std::thread），需链接MinGW的线程库
target_link_libraries(unitTest pthread)