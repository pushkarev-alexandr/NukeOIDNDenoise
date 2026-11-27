//
//  oidnDenoise.cpp
//  NukeOIDNDenoise
//
//  Created by Hengxing Wang on 2025/7/13.
//

#include "oidnDenoise.hpp"
#include "DDImage/Black.h"

#include <algorithm>
#include <stdexcept>

using namespace DD::Image;

namespace {
void checkDevice(oidn::DeviceRef& device)
{
    const char* message = nullptr;
    if (device.getError(message) != oidn::Error::None)
        throw std::runtime_error(message ? message : "OIDN device error");
}

// OIDN's first scanline is the top of the image. Nuke planes can have a
// non-zero origin and either interleaved or planar storage.
size_t offset(const Box& box, int x, int y)
{
    return (static_cast<size_t>(box.t() - 1 - y) * box.w() + (x - box.x())) * 3;
}

oidn::BufferRef imageBuffer(oidn::DeviceRef& device, Iop& source, const Box& box)
{
    const size_t count = static_cast<size_t>(box.w()) * box.h() * 3;
    auto buffer = device.newBuffer(count * sizeof(float));
    checkDevice(device);
    auto pixels = static_cast<float*>(buffer.getData());
    if (!pixels)
        throw std::runtime_error("Could not map input buffer");

    Box bounds = source.info();
    if (!bounds.intersects(box)) {
        std::fill_n(pixels, count, 0.f);
        return buffer;
    }
    bounds.intersect(box);
    if (bounds != box)
        std::fill_n(pixels, count, 0.f);
    ImagePlane plane(bounds, false, Mask_RGB, 3);
    source.fetchPlane(plane);
    if (!plane.readable())
        throw std::runtime_error("Could not read input plane");
    for (int y = bounds.y(); y < bounds.t(); ++y) {
        auto out = pixels + offset(box, bounds.x(), y);
        for (int x = bounds.x(); x < bounds.r(); ++x)
            for (int c = 0; c < 3; ++c)
                *out++ = plane.at(x, y, c);
    }
    return buffer;
}
}

void NukeOIDNDenoise::setupDevice()
{
    if (m_device && m_activeDeviceType == m_deviceType &&
        m_activeThreads == m_threads && m_activeAffinity == m_affinity)
        return;

    oidn::DeviceType type = oidn::DeviceType::Default;
    if (m_deviceType == 1)
        type = oidn::DeviceType::CPU;
    else if (m_deviceType == 2)
        type = oidn::DeviceType::CUDA;
    auto device = oidn::newDevice(type);
    checkDevice(device);
    if (device.get<int>("type") == OIDN_DEVICE_TYPE_CPU) {
        device.set("numThreads", m_threads);
        device.set("setAffinity", m_affinity);
    }
    device.commit();
    checkDevice(device);
    m_device = device;
    m_activeDeviceType = m_deviceType;
    m_activeThreads = m_threads;
    m_activeAffinity = m_affinity;
}


const char* NukeOIDNDenoise::input_label(int n, char*) const
{
    switch (n)
    {
        case 0: return "color";
        case 1: return "albedo";
        default: return "normal";
    }
}


void NukeOIDNDenoise::_validate(bool for_real)
{
    copy_info();
    set_out_channels(Mask_RGB, 0);
}


void NukeOIDNDenoise::getRequests(const DD::Image::Box& box, const DD::Image::ChannelSet& channels, int count, DD::Image::RequestOutput &reqData) const
{
    reqData.request(&input0(), input0().info(), channels + Mask_RGB, count);
    if (m_filterType == 0) {
        for (int i = 1; i < 3; ++i) {
            auto op = input(i);
            if (op && !dynamic_cast<Black*>(op))
                reqData.request(op, input0().info(), Mask_RGB, count);
        }
    }
}


void NukeOIDNDenoise::knobs(DD::Image::Knob_Callback f)
{
    DD::Image::Enumeration_knob(f, &m_deviceType, DeviceTypes, "Device Type");
    DD::Image::Tooltip(f,
                       "default: select the likely fastest device (same as physical device with ID 0)\n"
                       "cpu: CPU device\n"
                       "cuda: CUDA device (requires a supported NVIDIA GPU)");
    
    DD::Image::Enumeration_knob(f, &m_filterType, FilterTypes, "Filter Type");
    DD::Image::Tooltip(f, "The RTLightmap is optimized for denoising HDR and normalized directional lightmaps");
    
    DD::Image::Bool_knob(f, &m_hdr, "HDR");
    DD::Image::SetFlags(f, DD::Image::Knob::STARTLINE);
    DD::Image::Tooltip(f, "the main input image is HDR");
    
    DD::Image::Bool_knob(f, &m_srgb, "sRGB");
    DD::Image::SetFlags(f, DD::Image::Knob::STARTLINE);
    DD::Image::Tooltip(f, "the main input image is encoded with the sRGB (or 2.2 gamma) curve (LDR only) or is linear; the output will be encoded with the same curve");
    
    DD::Image::Bool_knob(f, &m_directional, "Directional");
    DD::Image::SetFlags(f, DD::Image::Knob::STARTLINE);
    DD::Image::Tooltip(f, "whether the input contains normalized coefficients of a directional lightmap");
    
    DD::Image::Bool_knob(f, &m_cleanAux, "Clean Aux");
    DD::Image::SetFlags(f, DD::Image::Knob::STARTLINE);
    DD::Image::Tooltip(f, "the auxiliary feature (albedo, normal) images are noise-free");
    
    DD::Image::Float_knob(f, &m_inputScale, DD::Image::IRange(0.0, 10.0), "Input Scale");
    DD::Image::Tooltip(f, "scales values in the main input image before filtering, without scaling the output too");
    
    DD::Image::Enumeration_knob(f, &m_quality, QualityTypes, "Quality");
    
    DD::Image::Int_knob(f, &m_threads, DD::Image::IRange(0, 10), "Threads");
    DD::Image::Tooltip(f, "0 will set it automatically to get the best performance");
    
    DD::Image::Bool_knob(f, &m_affinity, "Affinity");
    DD::Image::SetFlags(f, DD::Image::Knob::STARTLINE);
    DD::Image::Tooltip(f, "enables thread affinitization if it is necessary for achieving optimal performance");
    
    DD::Image::Int_knob(f, &m_maxMem, DD::Image::IRange(0, 1000), "Max Memory(MB)");
    DD::Image::Int_knob(f, &m_timesTorun, DD::Image::IRange(1, 10), "Times to Run");
}


void NukeOIDNDenoise::renderStripe(ImagePlane& output)
{
    if (aborted() || cancelled())
        return;

    try {
        const Box box = output.bounds();
        const ChannelSet passthrough = output.channels() - Mask_RGB;
        if (!passthrough.empty()) {
            ImagePlane other(box, false, passthrough);
            input0().fetchPlane(other);
            output.copyIntersectionFrom(other, true);
            if (!(output.channels() & Mask_RGB))
                return;
        }
        setupDevice();
        auto filter = m_device.newFilter(FilterTypes[m_filterType]);
        checkDevice(m_device);
        auto color = imageBuffer(m_device, input0(), box);
        auto result = m_device.newBuffer(static_cast<size_t>(box.w()) * box.h() * 3 * sizeof(float));
        checkDevice(m_device);
        filter.setImage("color", color, oidn::Format::Float3, box.w(), box.h());
        filter.setImage("output", result, oidn::Format::Float3, box.w(), box.h());

        if (m_filterType == 0) {
            const char* names[] = {"albedo", "normal"};
            for (int i = 1; i < 3; ++i) {
                auto op = input(i);
                if (op && !dynamic_cast<Black*>(op)) {
                    auto buffer = imageBuffer(m_device, *op, box);
                    filter.setImage(names[i - 1], buffer, oidn::Format::Float3, box.w(), box.h());
                }
            }
            filter.set("hdr", m_hdr);
            filter.set("srgb", m_srgb);
            filter.set("cleanAux", m_cleanAux);
        } else {
            filter.set("directional", m_directional);
        }

        if (m_inputScale > 0)
            filter.set("inputScale", m_inputScale);
        if (m_maxMem > 0)
            filter.set("maxMemoryMB", m_maxMem);
        const oidn::Quality quality[] = {oidn::Quality::Default, oidn::Quality::High,
            oidn::Quality::Balanced,
#if OIDN_VERSION >= 20300
            oidn::Quality::Fast,
#endif
        };
        const size_t qualityCount = sizeof(quality) / sizeof(quality[0]);
        filter.set("quality", static_cast<size_t>(m_quality) < qualityCount
            ? quality[m_quality] : oidn::Quality::Default);
        filter.commit();
        checkDevice(m_device);
        for (int i = 0; i < std::max(1, m_timesTorun); ++i) {
            if (aborted() || cancelled())
                return;
            filter.execute();
            checkDevice(m_device);
        }

        auto pixels = static_cast<const float*>(result.getData());
        if (!pixels)
            throw std::runtime_error("Could not map output buffer");
        output.makeWritable();
        const Channel rgb[] = {Chan_Red, Chan_Green, Chan_Blue};
        for (int c = 0; c < 3; ++c) {
            const int component = output.chanNo(rgb[c]);
            if (component < 0)
                continue;
            for (int y = box.y(); y < box.t(); ++y) {
                const float* row = pixels + offset(box, box.x(), y) + c;
                for (int x = box.x(); x < box.r(); ++x)
                    output.writableAt(x, y, component) = row[(x - box.x()) * 3];
            }
        }
    } catch (const std::exception& e) {
        error("[OIDN] %s", e.what());
    }
}
