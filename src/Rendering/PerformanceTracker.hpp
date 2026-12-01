#pragma once

#include "Core.hpp"

namespace Pierre
{
    struct TimeStamp
    {
        string Name;
        float Milliseconds;
    };

    class PerformanceTracker
    {
    private:
        vector<TimeStamp> timeStamps;
        unordered_map<string, float> windowCollection;
        Time startTime;
        bool frameStarted = false;
        Time windowStartTime;
        bool windowStarted = false;
        float windowMS = 0;
        uint windowFrames = 0;

    public:
        PerformanceTracker(float windowMS = 1000.0f, uint estimatedStampCount = 0);
        void Start();
        void MarkTimeStamp(const string_view);
        void FrameReset(string& outFormat);
        void WindowReset(string& outFormat);
        string FormatWindow(float elapsedMS) const;
    };
} // namespace Pierre
