#include "PerformanceDetector.h"
#include <dxgi.h>
#include <cwchar>

namespace eage::graphics
{
    bool PerformanceDetector::Initialize(ID3D11Device* device)
    {
        if (!device)
        {
            return false;
        }

        Shutdown();

        Microsoft::WRL::ComPtr<IDXGIDevice> dxgiDevice;
        if (SUCCEEDED(device->QueryInterface(IID_PPV_ARGS(&dxgiDevice))))
        {
            Microsoft::WRL::ComPtr<IDXGIAdapter> adapter;
            if (SUCCEEDED(dxgiDevice->GetAdapter(&adapter)))
            {
                DXGI_ADAPTER_DESC desc{};
                if (SUCCEEDED(adapter->GetDesc(&desc)))
                {
                    const bool isNvidia = (desc.VendorId == 0x10DE);
                    const bool isGtx560Id = (desc.DeviceId == 0x1200 || desc.DeviceId == 0x1201 || desc.DeviceId == 0x1087);
                    const bool has560Name = (std::wcsstr(desc.Description, L"GTX 560") != nullptr);
                    m_isGtx560Class = (isNvidia && isGtx560Id) || has560Name;
                }
            }
        }

        D3D11_QUERY_DESC disjointDesc{};
        disjointDesc.Query = D3D11_QUERY_TIMESTAMP_DISJOINT;

        D3D11_QUERY_DESC timestampDesc{};
        timestampDesc.Query = D3D11_QUERY_TIMESTAMP;

        for (auto& slot : m_slots)
        {
            if (FAILED(device->CreateQuery(&disjointDesc, &slot.disjointQuery)))
            {
                Shutdown();
                return false;
            }
            if (FAILED(device->CreateQuery(&timestampDesc, &slot.timestampStart)))
            {
                Shutdown();
                return false;
            }
            if (FAILED(device->CreateQuery(&timestampDesc, &slot.timestampEnd)))
            {
                Shutdown();
                return false;
            }
            slot.inFlight = false;
        }

        m_writeIndex = 0;
        m_stats = FramePerformanceStats{};
        if (m_isGtx560Class)
        {
            m_stats.recommendedPreset = QualityPreset::Medium;
        }
        m_initialized = true;
        return true;
    }

    void PerformanceDetector::Shutdown()
    {
        for (auto& slot : m_slots)
        {
            slot.disjointQuery.Reset();
            slot.timestampStart.Reset();
            slot.timestampEnd.Reset();
            slot.inFlight = false;
        }
        m_initialized = false;
        m_isGtx560Class = false;
        m_slowFrames = 0;
        m_fastFrames = 0;
    }

    void PerformanceDetector::BeginFrame(ID3D11DeviceContext* context)
    {
        if (!m_initialized || !context)
        {
            return;
        }

        m_stats.gpuTimingValid = false;
        PollOldestQueryNonBlocking(context);

        m_stats.drawCalls    = 0;
        m_stats.triangles    = 0;
        m_stats.stateChanges = 0;

        QueryFrameSlot& current = m_slots[m_writeIndex];
        if (!current.inFlight)
        {
            context->Begin(current.disjointQuery.Get());
            context->End(current.timestampStart.Get());
        }
    }

    void PerformanceDetector::RecordDraw(uint32_t indexCount, uint32_t instanceCount)
    {
        ++m_stats.drawCalls;
        m_stats.triangles += (indexCount / 3) * instanceCount;
    }

    void PerformanceDetector::RecordDrawNonIndexed(uint32_t vertexCount, uint32_t instanceCount)
    {
        ++m_stats.drawCalls;
        m_stats.triangles += (vertexCount / 3) * instanceCount;
    }

    void PerformanceDetector::RecordStateChange(uint32_t count)
    {
        m_stats.stateChanges += count;
    }

    void PerformanceDetector::EndFrame(ID3D11DeviceContext* context, double cpuFrameMs)
    {
        m_stats.cpuFrameMs = cpuFrameMs;

        if (!m_initialized || !context)
        {
            return;
        }

        QueryFrameSlot& current = m_slots[m_writeIndex];
        if (!current.inFlight)
        {
            context->End(current.timestampEnd.Get());
            context->End(current.disjointQuery.Get());
            current.inFlight = true;
        }

        m_writeIndex = (m_writeIndex + 1) % kQueryRingSize;
        EvaluatePresetRecommendation();
    }

    void PerformanceDetector::PollOldestQueryNonBlocking(ID3D11DeviceContext* context)
    {
        const size_t readIndex = (m_writeIndex + 1) % kQueryRingSize;
        QueryFrameSlot& oldest = m_slots[readIndex];

        if (!oldest.inFlight)
        {
            return;
        }

        D3D11_QUERY_DATA_TIMESTAMP_DISJOINT disjointData{};
        const HRESULT hrDisjoint = context->GetData(
            oldest.disjointQuery.Get(),
            &disjointData,
            sizeof(disjointData),
            D3D11_ASYNC_GETDATA_DONOTFLUSH
        );

        if (hrDisjoint != S_OK)
        {
            return;
        }

        if (disjointData.Disjoint || disjointData.Frequency == 0)
        {
            oldest.inFlight = false;
            m_stats.gpuTimingValid = false;
            return;
        }

        UINT64 startTicks = 0;
        UINT64 endTicks = 0;

        const HRESULT hrStart = context->GetData(
            oldest.timestampStart.Get(),
            &startTicks,
            sizeof(startTicks),
            D3D11_ASYNC_GETDATA_DONOTFLUSH
        );

        const HRESULT hrEnd = context->GetData(
            oldest.timestampEnd.Get(),
            &endTicks,
            sizeof(endTicks),
            D3D11_ASYNC_GETDATA_DONOTFLUSH
        );

        if (hrStart == S_OK && hrEnd == S_OK && endTicks >= startTicks)
        {
            const double deltaTicks = static_cast<double>(endTicks - startTicks);
            m_stats.gpuFrameMs = (deltaTicks / static_cast<double>(disjointData.Frequency)) * 1000.0;
            m_stats.gpuTimingValid = true;
            oldest.inFlight = false;
        }
    }

    void PerformanceDetector::EvaluatePresetRecommendation()
    {
        const double frameTimeMs = m_stats.gpuTimingValid ? m_stats.gpuFrameMs : m_stats.cpuFrameMs;
        const bool overloaded = (frameTimeMs > 22.2) || (m_stats.drawCalls > 1500);
        const bool comfortable = (frameTimeMs < 13.5) && (m_stats.drawCalls < 900);

        if (overloaded)
        {
            ++m_slowFrames;
            m_fastFrames = 0;

            if (m_slowFrames >= 30)
            {
                if (m_stats.recommendedPreset == QualityPreset::High)
                {
                    m_stats.recommendedPreset = QualityPreset::Medium;
                }
                else if (m_stats.recommendedPreset == QualityPreset::Medium)
                {
                    m_stats.recommendedPreset = QualityPreset::Low;
                }
                m_slowFrames = 0;
            }
        }
        else if (comfortable)
        {
            ++m_fastFrames;
            m_slowFrames = 0;

            if (m_fastFrames >= 120)
            {
                if (m_stats.recommendedPreset == QualityPreset::Low)
                {
                    m_stats.recommendedPreset = QualityPreset::Medium;
                }
                else if (m_stats.recommendedPreset == QualityPreset::Medium && !m_isGtx560Class)
                {
                    m_stats.recommendedPreset = QualityPreset::High;
                }
                m_fastFrames = 0;
            }
        }
        else
        {
            m_slowFrames = 0;
            m_fastFrames = 0;
        }
    }
}
