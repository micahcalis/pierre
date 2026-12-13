#pragma once

#include "Core.hpp"

namespace Pierre
{
    template<typename T>
    class StructuredBuffer
    {
    private:
        unique_ptr<T[]> allocation = nullptr;
        uint elementCount{};
        T clearValue{};

    public:
        StructuredBuffer(const uint elementCount, const T clearValue)
            : elementCount(elementCount), clearValue(clearValue)
        {
            if (elementCount == 0)
            {
                RenderingError("Can't Create Structured Buffer with Count 0!");
            }

            allocation = std::make_unique<T[]>(elementCount);
            Clear();
        }

        StructuredBuffer(T* data,
            const uint elementCount,
            const T clearValue)
            : elementCount(elementCount), clearValue(clearValue)
        {
            if (elementCount == 0)
            {
                RenderingError("Can't Create Structured Buffer with Count 0!");
            }

            allocation = std::make_unique<T[]>(elementCount);
            memcpy(allocation.get(), data, GetAllocationSize());
        }

        void Clear()
        {
            std::fill_n(allocation.get(), elementCount, clearValue);
        }

        void Reallocate(const uint newElementCount)
        {
            if (newElementCount == 0)
            {
                RenderingError("Can't Reallocate StructuredBuffer with Count 0!");
            }

            elementCount = newElementCount;
            allocation.reset();
            allocation = std::make_unique<T[]>(elementCount);
            Clear();
        }

        bool ReallocateIfNeeded(const uint newElementCount)
        {
            if (newElementCount == elementCount)
                return false;

            Reallocate(newElementCount);
            return true;
        }

        [[nodiscard]] T GetElement(const uint i) const
        {
            const uint index = std::min(i, elementCount - 1);
            return allocation[index];
        }

        void SetElement(const uint i, const T val)
        {
            if (i >= elementCount)
                return;

            allocation[i] = val;
        }

        [[nodiscard]] T* GetData() { return allocation.get(); }
        [[nodiscard]] const T* GetData() const { return allocation.get(); }
        [[nodiscard]] uint GetElementCount() const { return elementCount; }
        [[nodiscard]] size_t GetAllocationSize() const { return (size_t)elementCount * sizeof(T); }
    };
} // namespace Pierre
