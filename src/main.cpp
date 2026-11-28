#include "MultiThreading/ThreadPool.hpp"
#include <iostream>
#include <chrono>

using namespace Pierre;

#define LOOP_ITER 10000

static float BigLoop(int index)
{
    float value = static_cast<float>(index) + 0.54f;
    for (int i = 0; i < 1'000'000; i++)
    {
        value += static_cast<float>(index);
    }
    return value;
}

int main()
{
    try
    {
        unique_ptr<ThreadPool> threadPool = std::make_unique<ThreadPool>();
        std::vector<float> results(10000);

        for (int j = 0; j < NUM_JOB_PRIORITIES; j++)
        {
            auto start = std::chrono::high_resolution_clock::now();

            for (uint i = 0; i < LOOP_ITER; i++)
            {
                threadPool->EnqueueJob(static_cast<JobPriority>(j), [i, &results]() -> void { results[i] = BigLoop(i); });
            }

            threadPool->WaitAll();

            auto end = std::chrono::high_resolution_clock::now();
            auto time = end - start;
            std::println("Time to Compute Multi-Thread with Priority {}: {}ms", j, time / std::chrono::milliseconds(1));
        }

        // start = std::chrono::high_resolution_clock::now();

        // for (uint i = 0; i < LOOP_ITER; i++)
        // {
        //     results[i] = BigLoop(i);
        // }

        // end = std::chrono::high_resolution_clock::now();
        // time = end - start;
        // std::println("Time to Compute Single-Thread: {}ms", time / std::chrono::milliseconds(1));

    } catch (const std::exception& exc)
    {
        std::cerr << "[ERROR] " << exc.what() << "\n";
    }

    return EXIT_SUCCESS;
}
