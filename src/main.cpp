#include "MultiThreading/Dispatch.hpp"
#include "Rendering/Window.hpp"
#include "Rendering/FrameBuffer.hpp"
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

struct TestContext
{
    std::vector<float>& results;
};

static void TestDispatch(const DispatchArgs& args, const TestContext& context)
{
    context.results[args.threadId] = BigLoop(args.threadId);
}

int main()
{
    try
    {
        // unique_ptr<ThreadPool> threadPool = std::make_unique<ThreadPool>();
        // unique_ptr<Dispatcher<DispatcherSize::S64>> dispatcher = std::make_unique<Dispatcher<DispatcherSize::S64>>(threadPool.get());
        // std::vector<float> results(10000);

        // TestContext context(results);

        // DispatchConfig<TestContext> config{};
        // config.context = &context;
        // config.dispatchFunc = [](const DispatchArgs& args, const TestContext& context) -> void {
        //     TestDispatch(args, context);
        // };

        // config.callback = []() -> void { std::println("Calculations Complete"); };
        // config.groupSize = 32;
        // config.taskCount = 10000;
        // config.priority = JobPriority::High;

        // auto start = std::chrono::high_resolution_clock::now();

        // auto& latch = dispatcher->Dispatch<TestContext>(config);
        // latch.Wait();

        // auto end = std::chrono::high_resolution_clock::now();
        // auto time = end - start;
        // std::println("Time it took to compute: {}ms", time / std::chrono::milliseconds(1));
        //
        //
        WindowConfig config{};
        config.Width = 640;
        config.Height = 480;
        config.Mode = WindowMode::Windowed;

        unique_ptr<Window> window = std::make_unique<Window>(config);
        unique_ptr<ColorBuffer> colorBuffer = std::make_unique<ColorBuffer>(1, 1, Color{255, 0, 0, 255});

        while (!window->ShouldClose())
        {
            WindowEvents events{};
            events.Key = TK_SPACE;

            window->PollEvents(events);
            colorBuffer->ReallocateIfNeeded(window->GetWidth(), window->GetHeight());
            window->Present(colorBuffer->GetData(), colorBuffer->GetAllocationSize());
        }

    } catch (const std::exception& exc)
    {
        std::cerr << exc.what() << "\n";
    }

    return EXIT_SUCCESS;
}
