//==============================================================================
// SpectralEditor.h — native Win32/GDI+ VST3 editor view.
//
// Implements IPlugView for kPlatformTypeHWND: creates a child window inside
// the host's parent handle and paints the SpectralCanvas into it. Parameter
// edits go through the single-component controller, so host automation lanes
// and the DSP engine stay in sync.
//==============================================================================

#pragma once

#include "SpectralCanvas.h"

#include "base/source/fobject.h"
#include "pluginterfaces/gui/iplugview.h"

namespace Steinberg {
namespace Vst {
class SpectralSynth;
}
} // namespace Steinberg

namespace spectral {
namespace vst3 {

class SpectralEditor : public Steinberg::FObject,
                       public Steinberg::IPlugView,
                       public spectral::ui::ParamHost
{
public:
    explicit SpectralEditor(Steinberg::Vst::SpectralSynth* owner);
    ~SpectralEditor() override;

    //--- IPlugView ------------------------------------------------------------
    Steinberg::tresult PLUGIN_API isPlatformTypeSupported(Steinberg::FIDString type) override;
    Steinberg::tresult PLUGIN_API attached(void* parent, Steinberg::FIDString type) override;
    Steinberg::tresult PLUGIN_API removed() override;
    Steinberg::tresult PLUGIN_API onWheel(float distance) override;
    Steinberg::tresult PLUGIN_API onKeyDown(Steinberg::char16 key, Steinberg::int16 keyCode,
                                           Steinberg::int16 modifiers) override;
    Steinberg::tresult PLUGIN_API onKeyUp(Steinberg::char16 key, Steinberg::int16 keyCode,
                                         Steinberg::int16 modifiers) override;
    Steinberg::tresult PLUGIN_API getSize(Steinberg::ViewRect* size) override;
    Steinberg::tresult PLUGIN_API onSize(Steinberg::ViewRect* newSize) override;
    Steinberg::tresult PLUGIN_API onFocus(Steinberg::TBool state) override;
    Steinberg::tresult PLUGIN_API setFrame(Steinberg::IPlugFrame* frame) override;
    Steinberg::tresult PLUGIN_API canResize() override;
    Steinberg::tresult PLUGIN_API checkSizeConstraint(Steinberg::ViewRect* rect) override;

    // Called by the controller when a parameter changed from the host side.
    void invalidateFromHost();

    // Called by the controller destructor so the view never dereferences it.
    void detachOwner();

    OBJ_METHODS(SpectralEditor, Steinberg::FObject)
    DEFINE_INTERFACES
        DEF_INTERFACE(Steinberg::IPlugView)
    END_DEFINE_INTERFACES(Steinberg::FObject)
    REFCOUNT_METHODS(Steinberg::FObject)

private:
    //--- ParamHost ------------------------------------------------------------
    float getParamValue(int paramId) const override;
    float getParamDefault(int paramId) const override;
    int getParamStepCount(int paramId) const override;
    bool getParamDisplay(int paramId, wchar_t* text, int textCapacity) const override;
    void beginGesture(int paramId) override;
    void setParamValue(int paramId, float normalized) override;
    void endGesture(int paramId) override;

    //--- Win32 plumbing -------------------------------------------------------
    static LRESULT CALLBACK wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    LRESULT handleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam);
    void paintTo(HWND hwnd, HDC dc);

    Steinberg::Vst::SpectralSynth* owner_ = nullptr;
    spectral::ui::Canvas canvas_;

    HWND hwnd_ = nullptr;
    Steinberg::ViewRect rect_{ 0, 0, spectral::ui::Canvas::kWidth, spectral::ui::Canvas::kHeight };
    Steinberg::IPtr<Steinberg::IPlugFrame> frame_;

    ULONG_PTR gdiplusToken_ = 0;
    bool gdiplusStarted_ = false;
};

} // namespace vst3
} // namespace spectral
