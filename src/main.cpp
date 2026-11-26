#include "MultiThreading/ThreadPool.hpp"
#include <iostream>
#include <chrono>

using namespace Beer;

static void BigLoop(int index)
{
    float value = static_cast<float>(index) + 0.54f;

    for (int i = 0; i < 1e+6; i++)
    {
        value += static_cast<float>(index);
    }

    std::println("Value at {} = {}", index, value);
}

int main()
{
    try
    {
        unique_ptr<ThreadPool> threadPool = std::make_unique<ThreadPool>();

        for (int i = 0; i < 10000; i++)
        {
            threadPool->EnqueueJob([i]() -> void { BigLoop(i); }, i);
        }

    } catch (const std::exception& exc)
    {
        std::cerr << "[ERROR] " << exc.what() << "\n";
    }

    return EXIT_SUCCESS;
}
