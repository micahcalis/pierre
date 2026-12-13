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

    enum class TileSize : uint
    {
        S8 = 8,
        S16 = 16,
        S32 = 32,
        S64 = 64,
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
        TileSize tileSize{};

    public:
        FrameBuffer(const uint width,
            const uint height,
            const T clearColor,
            const TileSize tileSize = TileSize::S32)
            : width(width)
            , height(height)
            , pixelCount(width * height)
            , clearColor(clearColor)
            , tileSize(tileSize)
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

        void Reallocate(const uint newWidth, const uint newHeight)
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

        bool ReallocateIfNeeded(const uint newWidth, const uint newHeight)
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

        void SetPixel(const uint i, const T val)
        {
            if (i >= pixelCount)
                return;

            allocation[i] = val;
        }

        void SetClearColor(const T clearColor)
        {
            this->clearColor = clearColor;
        }

        [[nodiscard]] T* GetData() { return allocation.get(); }
        [[nodiscard]] const T* GetData() const { return allocation.get(); }
        [[nodiscard]] uint GetWidth() const { return width; }
        [[nodiscard]] uint GetHeight() const { return height; }
        [[nodiscard]] uint GetPixelCount() const { return pixelCount; }
        [[nodiscard]] size_t GetAllocationSize() const { return (size_t)pixelCount * sizeof(T); }
        [[nodiscard]] TileSize GetTileSize() const { return tileSize; }

        inline static uint FlattenCoord(const uint x,
            const uint y,
            const uint width)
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

        inline static uint FlattenCoordTile(const uint x,
            const uint y,
            const uint width,
            const TileSize tileSize)
        {
            const uint uTileSize = static_cast<uint>(tileSize);
            const uint tileSizeSquare = uTileSize * uTileSize;
            const uint numTilesX = (width + uTileSize - 1) / uTileSize;
            const uint tileX = x / uTileSize;
            const uint tileY = y / uTileSize;
            const uint tileIndex = tileY * numTilesX + tileX;
            const uint localX = x % uTileSize;
            const uint localY = y % uTileSize;
            const uint subTileIndex = localY * uTileSize + localX;

            return tileIndex * tileSizeSquare + subTileIndex;
        }

        inline static void ExpandIndexTile(const uint i,
            const uint width,
            const TileSize tileSize,
            uint& outX,
            uint& outY)
        {
            const uint uTileSize = static_cast<uint>(tileSize);
            const uint tileSizeSquare = uTileSize * uTileSize;
            const uint tileIndex = i / tileSizeSquare;
            const uint numTilesX = (width + uTileSize - 1) / uTileSize;
            const uint tileX = tileIndex % numTilesX;
            const uint tileY = tileIndex / numTilesX;
            const uint subTileIndex = i % tileSizeSquare;

            outX = (tileX * uTileSize) + (subTileIndex % uTileSize);
            outY = (tileY * uTileSize) + (subTileIndex / uTileSize);
        }

        inline static uint PaddedTilePixelCount(const uint width,
            const uint height,
            const TileSize tileSize)
        {
            const uint uTileSize = static_cast<uint>(tileSize);
            const uint tileSizeSquare = uTileSize * uTileSize;
            const uint numTilesX = (width + uTileSize - 1) / uTileSize;
            const uint numTilesY = (height + uTileSize - 1) / uTileSize;

            return numTilesX * numTilesY * tileSizeSquare;
        }

        inline static void TileLoopStartEnd(const uint width,
            const uint height,
            const TileSize tileSize,
            const uint threadId,
            uint& outStartX,
            uint& outStartY,
            uint& outEndX,
            uint& outEndY)
        {
            const uint uTileSize = static_cast<uint>(tileSize);
            const uint numTilesX = (width + uTileSize - 1) / uTileSize;

            const uint tileX = threadId % numTilesX;
            const uint tileY = threadId / numTilesX;

            outStartX = tileX * uTileSize;
            outStartY = tileY * uTileSize;
            outEndX = std::min(outStartX + uTileSize, width);
            outEndY = std::min(outStartY + uTileSize, height);
        }

        inline static uint GetTaskCount(const uint width,
            const uint height,
            const TileSize tileSize)
        {
            const uint uTileSize = static_cast<uint>(tileSize);
            const uint numTilesX = (width + uTileSize - 1) / uTileSize;
            const uint numTilesY = (height + uTileSize - 1) / uTileSize;
            return numTilesX * numTilesY;
        }
    };

    using ColorBuffer = FrameBuffer<Color>;
    using DepthBuffer = FrameBuffer<float>;
} // namespace Pierre
