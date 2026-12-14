//==============================================================================
// SpectralCanvas.h — drawing + interaction for the Spectral Synth editor.
//
// The canvas is pure UI code: it knows nothing about VST3. It renders with
// GDI+ into any HDC and talks to the plugin through the ParamHost bridge.
// That keeps the layout testable outside a host.
//==============================================================================

#pragma once

#ifndef WIN32_LEAN_AND_MEAN
    #define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
    #define NOMINMAX
#endif

#include <windows.h>
#include <objidl.h>
#include <gdiplus.h>

#include <memory>

namespace spectral {
namespace ui {

//------------------------------------------------------------------------------
// Bridge between the drawing code and whoever owns the parameter state.
//------------------------------------------------------------------------------
class ParamHost
{
public:
    virtual ~ParamHost() = default;

    // Current normalized value (0..1) of a parameter.
    virtual float getParamValue(int paramId) const = 0;

    // Normalized default value, used by double-click reset.
    virtual float getParamDefault(int paramId) const = 0;

    // Step count for list parameters (0 for continuous).
    virtual int getParamStepCount(int paramId) const = 0;

    // Human readable value, e.g. "-6.0 dB" or "Saw".
    virtual bool getParamDisplay(int paramId, wchar_t* text, int textCapacity) const = 0;

    // Gesture brackets so the host records proper automation lanes.
    virtual void beginGesture(int paramId) = 0;
    virtual void setParamValue(int paramId, float normalized) = 0;
    virtual void endGesture(int paramId) = 0;
};

//------------------------------------------------------------------------------
// Fixed-size panel, 760x460 logical pixels.
//------------------------------------------------------------------------------
class Canvas
{
public:
    static constexpr int kWidth  = 760;
    static constexpr int kHeight = 460;

    explicit Canvas(ParamHost* host);
    ~Canvas();

    Canvas(const Canvas&) = delete;
    Canvas& operator=(const Canvas&) = delete;

    void paint(HDC hdc);

    // Mouse input, in canvas coordinates.
    bool mouseDown(int x, int y);
    void mouseMove(int x, int y);
    void mouseUp();
    bool mouseDoubleClick(int x, int y);
    bool mouseWheel(int x, int y, int wheelDelta);

    bool isDragging() const { return dragParam_ >= 0; }

    // Drops GDI+ objects. Must be called before GdiplusShutdown.
    void releaseResources();

private:
    enum class Kind { Knob, Toggle, Choice };

    struct Widget
    {
        Kind kind;
        int param;
        int x, y, w, h;
        const wchar_t* label;
    };

    struct Fonts;

    static const Widget kWidgets[];
    static const int kWidgetCount;

    const Widget* hitTest(int x, int y) const;
    void commitValue(const Widget& widget, float normalized);

    void paintHeader(Gdiplus::Graphics& g, const Fonts& fonts);
    void paintCard(Gdiplus::Graphics& g, const Fonts& fonts,
                   float x, float y, float w, float h, const wchar_t* title);
    void paintKnob(Gdiplus::Graphics& g, const Fonts& fonts, const Widget& widget);
    void paintToggle(Gdiplus::Graphics& g, const Fonts& fonts, const Widget& widget);
    void paintChoice(Gdiplus::Graphics& g, const Fonts& fonts, const Widget& widget);
    void paintMasterExtras(Gdiplus::Graphics& g, const Fonts& fonts);
    void paintInfo(Gdiplus::Graphics& g, const Fonts& fonts);

    ParamHost* host_ = nullptr;

    std::unique_ptr<Fonts> fonts_;

    int dragParam_ = -1;
    int dragStartY_ = 0;
    float dragStartValue_ = 0.0f;
};

} // namespace ui
} // namespace spectral
