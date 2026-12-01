#pragma once

#include "Core.hpp"

namespace Pierre
{
    struct Color
    {
        uint8 R = 0;
        uint8 G = 0;
        uint8 B = 0;
        uint8 A = 0;

        static constexpr array<float, 4> ToNormalizedFloatingPoint(const Color& color)
        {
            constexpr float inv255 = 1.0f / 255.0f;
            return {
                Uint8ToF32(color.R) * inv255,
                Uint8ToF32(color.G) * inv255,
                Uint8ToF32(color.B) * inv255,
                Uint8ToF32(color.A) * inv255};
        }

        static constexpr Color FromNormalizedFloatingPoint(const array<float, 4> color)
        {
            return {
                F32ToUint8(std::clamp(color[0], 0.0f, 1.0f) * 255.0f + 0.5f),
                F32ToUint8(std::clamp(color[1], 0.0f, 1.0f) * 255.0f + 0.5f),
                F32ToUint8(std::clamp(color[2], 0.0f, 1.0f) * 255.0f + 0.5f),
                F32ToUint8(std::clamp(color[3], 0.0f, 1.0f) * 255.0f + 0.5f)};
        }

        static constexpr float Uint8ToF32(const uint8 val)
        {
            return static_cast<float>(val);
        }

        static constexpr uint8 F32ToUint8(const float val)
        {
            return static_cast<uint8>(val);
        }
    };

    template<typename T>
    class FrameBuffer
    {
    private:
        unique_ptr<T[]> allocation = nullptr;
        uint width{};
        uint height{};
        uint pixelCount{};
        T clearColor{};

    public:
        FrameBuffer(uint width,
            uint height,
            T clearColor)
            : width(width)
            , height(height)
            , pixelCount(width * height)
            , clearColor(clearColor)
        {
            if (width == 0 || height == 0)
            {
                RenderingError("Can't Create FrameBuffer with Width: {} and Height: {}!",
                    width,
                    height);
            }

            allocation = std::make_unique<T[]>(pixelCount);
            Clear();
        }

        void Clear()
        {
            std::fill_n(allocation.get(), pixelCount, clearColor);
        }

        void Reallocate(uint newWidth, uint newHeight)
        {
            if (newWidth == 0 || newHeight == 0)
            {
                RenderingError("Can't Reallocate FrameBuffer with Width: {} and Height: {}!",
                    newWidth,
                    newHeight);
            }

            width = newWidth;
            height = newHeight;
            pixelCount = newWidth * newHeight;

            allocation.reset();
            allocation = std::make_unique<T[]>(pixelCount);
            Clear();
        }

        bool ReallocateIfNeeded(uint newWidth, uint newHeight)
        {
            if (newWidth == width && newHeight == height)
                return false;

            Reallocate(newWidth, newHeight);
            return true;
        }

        [[nodiscard]] T GetPixel(const uint x, const uint y) const
        {
            const uint clampedX = std::min(x, width - 1);
            const uint clampedY = std::min(y, height - 1);
            return allocation[FlattenCoord(clampedX, clampedY, width)];
        }

        void SetPixel(const uint x, const uint y, const T val)
        {
            if (x >= width || y >= height)
                return;

            allocation[FlattenCoord(x, y, width)] = val;
        }

        [[nodiscard]] T* GetData() { return allocation.get(); }
        [[nodiscard]] const T* GetData() const { return allocation.get(); }
        [[nodiscard]] uint GetWidth() const { return width; }
        [[nodiscard]] uint GetHeight() const { return height; }
        [[nodiscard]] uint GetPixelCount() const { return pixelCount; }
        [[nodiscard]] size_t GetAllocationSize() const { return (size_t)pixelCount * sizeof(T); }

        inline static uint FlattenCoord(const uint x, const uint y, const uint width)
        {
            return y * width + x;
        }

        inline static void ExpandIndex(const uint i,
            const uint width,
            uint& outX,
            uint& outY)
        {
            outX = i % width;
            outY = i / width;
        }
    };

    using ColorBuffer = FrameBuffer<Color>;
    using DepthBuffer = FrameBuffer<float>;
} // namespace Pierre
