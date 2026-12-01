#include "PerformanceTracker.hpp"

namespace Pierre
{
    PerformanceTracker::PerformanceTracker(float windowMS, uint estimatedStampCount)
        : windowMS(windowMS)
    {
        if (windowMS < 1.0f)
        {
            RenderingError("Can't Create Performance Tracker with Window smaller than 1ms");
        }

        if (estimatedStampCount != 0)
        {
            timeStamps.reserve(estimatedStampCount);
            windowCollection.reserve(estimatedStampCount);
        }
    }

    void PerformanceTracker::Start()
    {
        const auto now = Clock::now();

        if (!windowStarted)
        {
            windowStarted = true;
            windowStartTime = now;
        }

        timeStamps.clear();
        frameStarted = true;
        startTime = now;
    }

    void PerformanceTracker::MarkTimeStamp(string_view stampName)
    {
        if (!frameStarted || !windowStarted)
            return;

        const auto endTime = Clock::now();
        const float ms = Milliseconds(endTime - startTime).count();
        timeStamps.emplace_back(string(stampName), ms);
        startTime = endTime;
    }

    void PerformanceTracker::FrameReset(string& outFormat)
    {
        outFormat.clear();

        if (!frameStarted)
            return;

        for (const auto& stamp : timeStamps)
        {
            windowCollection[stamp.Name] += stamp.Milliseconds;
        }

        timeStamps.clear();
        frameStarted = false;
        windowFrames++;

        WindowReset(outFormat);
    }

    void PerformanceTracker::WindowReset(string& outFormat)
    {
        outFormat.clear();

        if (!windowStarted || windowFrames == 0)
            return;

        const float elapsedMs = Milliseconds(Clock::now() - windowStartTime).count();

        if (elapsedMs >= windowMS)
        {
            outFormat = FormatWindow(elapsedMs);

            windowCollection.clear();
            windowStarted = false;
            windowFrames = 0;
        }
    }

    string PerformanceTracker::FormatWindow(float elapsedMs) const
    {
        const float fps = static_cast<float>(windowFrames) / (elapsedMs * 0.001f);
        const float invFrames = 1.0f / static_cast<float>(windowFrames);

        string format = std::format("FPS: {:.1f}\n", fps);

        for (const auto& [name, totalMs] : windowCollection)
        {
            format += std::format("{}: {:.3f} ms\n", name, totalMs * invFrames);
        }

        return format;
    }
} // namespace Pierre
