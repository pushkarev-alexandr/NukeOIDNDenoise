//
//  oidnDenoise.hpp
//  NukeOIDNDenoise
//
//  Created by Hengxing Wang on 2025/7/13.
//

#ifndef oidnDenoise_hpp
#define oidnDenoise_hpp

#include <stdio.h>
#include "DDImage/PlanarIop.h"
#include "DDImage/Knobs.h"

#include <OpenImageDenoise/oidn.hpp>

static const char* const CLASS = "oidnDenoise";
static const char* const HELP = "The Nuke plugin for Intel® Open Image Denoise library.";

static const char* const DeviceTypes[] = {"default", "cpu", "cuda", nullptr};
static const char* const FilterTypes[] = {"RT", "RTLightmap", 0};
static const char* const QualityTypes[] = {"default", "high", "balanced",
#if OIDN_VERSION >= 20300
    "fast",
#endif
    nullptr};


class NukeOIDNDenoise: public DD::Image::PlanarIop
{
    int m_deviceType;
    int m_filterType;
    bool m_hdr;
    bool m_srgb;
    bool m_directional;
    bool m_cleanAux;
    float m_inputScale;
    int m_quality;
    int m_threads;
    bool m_affinity;
    int m_maxMem;
    int m_timesTorun;
    
    oidn::DeviceRef m_device;
    int m_activeDeviceType = -1;
    int m_activeThreads = -1;
    bool m_activeAffinity = false;

    void setupDevice();

public:
    NukeOIDNDenoise(Node* node): PlanarIop(node)
    {
        inputs(3);
        
        m_deviceType = 0;
        m_filterType = 0;
        m_hdr = true;
        m_srgb = false;
        m_directional = false;
        m_cleanAux = false;
        m_inputScale = 0.0f;
        m_quality = 0;
        m_threads = 0;
        m_affinity = true;
        m_maxMem = 0;
        m_timesTorun = 1;

    }
    
    const char* input_label(int n, char*) const override;
    
    void _validate(bool) override;
        
    void getRequests(const DD::Image::Box& box, const DD::Image::ChannelSet& channels, int count, DD::Image::RequestOutput &reqData) const override;
        
    void renderStripe(DD::Image::ImagePlane& outputPlane) override;
        
    void knobs(DD::Image::Knob_Callback) override;

    
    virtual bool useStripes() const override;
    virtual bool renderFullPlanes() const override;
    
    const char* Class() const override { return CLASS; }
    const char* node_help() const override { return HELP; }
    static const Iop::Description description;
    
};


bool NukeOIDNDenoise::useStripes() const
{
    return false;
}


bool NukeOIDNDenoise::renderFullPlanes() const
{
    return true;
}


static DD::Image::Iop* build(Node* node)
{
  return new NukeOIDNDenoise(node);
}


/* The Iop::Description is how NUKE knows what the name of the operator is,
   how to create one, and the menu item to show the user. The menu item may be
   0 if you do not want the operator to be visible.
 */
const DD::Image::Iop::Description NukeOIDNDenoise::description(CLASS, nullptr,  build);

#endif /* oidnDenoise_hpp */
