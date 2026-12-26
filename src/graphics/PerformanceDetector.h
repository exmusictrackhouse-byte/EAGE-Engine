#pragma once

#include "GraphicsTypes.h"
#include <d3d11.h>
#include <wrl/client.h>
#include <array>
#include <cstdint>

namespace eage::graphics
{
    class PerformanceDetector
    {
    public:
        PerformanceDetector() = default;
        ~PerformanceDetector() = default;

        PerformanceDetector(const PerformanceDetector&) = delete;
        PerformanceDetector& operator=(const PerformanceDetector&) = delete;

        bool Initialize(ID3D11Device* device);
        void Shutdown();

        void BeginFrame(ID3D11DeviceContext* context);
        void RecordDraw(uint32_t indexCount, uint32_t instanceCount = 1);
        void RecordDrawNonIndexed(uint32_t vertexCount, uint32_t instanceCount = 1);
        void RecordStateChange(uint32_t count = 1);
        void EndFrame(ID3D11DeviceContext* context, double cpuFrameMs);

        [[nodiscard]] const FramePerformanceStats& GetStats() const noexcept { return m_stats; }
        [[nodiscard]] QualityPreset GetRecommendedPreset() const noexcept { return m_stats.recommendedPreset; }
        [[nodiscard]] bool IsGtx560ClassHardware() const noexcept { return m_isGtx560Class; }

    private:
        static constexpr size_t kQueryRingSize = 4;

        struct QueryFrameSlot
        {
            Microsoft::WRL::ComPtr<ID3D11Query> disjointQuery;
            Microsoft::WRL::ComPtr<ID3D11Query> timestampStart;
            Microsoft::WRL::ComPtr<ID3D11Query> timestampEnd;
            bool inFlight = false;
        };

        void PollOldestQueryNonBlocking(ID3D11DeviceContext* context);
        void EvaluatePresetRecommendation();

        std::array<QueryFrameSlot, kQueryRingSize> m_slots{};
        size_t                m_writeIndex      = 0;
        FramePerformanceStats m_stats{};
        uint32_t              m_slowFrames      = 0;
        uint32_t              m_fastFrames      = 0;
        bool                  m_initialized     = false;
        bool                  m_isGtx560Class   = false;
    };
}
