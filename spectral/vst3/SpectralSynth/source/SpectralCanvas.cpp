//==============================================================================
// SpectralCanvas.cpp — GDI+ painting and mouse handling for the editor.
//
// Palette: deep violet-black background, violet accents, mint-green indicators.
// Layout is a fixed 760x460 grid shared with SpectralEditor's ViewRect.
//==============================================================================

#include "SpectralCanvas.h"

#include <algorithm>
#include <cmath>
#include <string>

namespace spectral {
namespace ui {

using namespace Gdiplus;

namespace {

//--- Palette ------------------------------------------------------------------
const Color kCanvasBg   (255, 15, 13, 24);   // #0F0D18
const Color kCardBg     (255, 24, 21, 42);   // #18152A
const Color kCardBorder (255, 44, 38, 74);   // #2C264A
const Color kInset      (255, 12, 10, 21);   // #0C0A15
const Color kTrack      (255, 46, 41, 76);   // #2E294C
const Color kViolet     (255, 139, 92, 246); // #8B5CF6
const Color kGreen      (255, 52, 211, 153); // #34D399
const Color kText       (255, 236, 233, 246);
const Color kTextDim    (255, 150, 143, 176);
const Color kTextFaint  (255, 104, 97, 131);
const Color kTitle      (255, 185, 166, 245);
const Color kOnFill     (255, 34, 27, 62);
const Color kOffLed     (255, 58, 52, 80);

//--- Helpers ------------------------------------------------------------------
void addRoundRect(GraphicsPath& path, float x, float y, float w, float h, float r)
{
    const float d = r * 2.0f;
    path.AddArc(x, y, d, d, 180.0f, 90.0f);
    path.AddArc(x + w - d, y, d, d, 270.0f, 90.0f);
    path.AddArc(x + w - d, y + h - d, d, d, 0.0f, 90.0f);
    path.AddArc(x, y + h - d, d, d, 90.0f, 90.0f);
    path.CloseFigure();
}

void fillRoundRect(Graphics& g, const RectF& box, float radius, const Color& fill, const Color& border)
{
    GraphicsPath path;
    addRoundRect(path, box.X, box.Y, box.Width, box.Height, radius);

    SolidBrush brush(fill);
    g.FillPath(&brush, &path);

    Pen pen(border, 1.0f);
    g.DrawPath(&pen, &path);
}

void drawText(Graphics& g, const std::wstring& text, const Font& font, const Color& color,
              float x, float y, float w, float h, StringAlignment align)
{
    if (text.empty()) return;

    SolidBrush brush(color);
    StringFormat format;
    format.SetAlignment(align);
    format.SetLineAlignment(StringAlignmentCenter);
    format.SetFormatFlags(StringFormatFlagsNoWrap);
    format.SetTrimming(StringTrimmingNone);

    g.DrawString(text.c_str(), static_cast<INT>(text.size()), &font,
                 RectF(x, y, w, h), &format, &brush);
}

} // namespace

//------------------------------------------------------------------------------
// Cached fonts, rebuilt once per paint call.
//------------------------------------------------------------------------------
struct Canvas::Fonts
{
    Font title{ L"Segoe UI", 25.0f, FontStyleBold,      UnitPixel };
    Font card { L"Segoe UI", 11.0f, FontStyleBold,      UnitPixel };
    Font label{ L"Segoe UI", 11.0f, FontStyleRegular,   UnitPixel };
    Font value{ L"Segoe UI", 12.0f, FontStyleBold,      UnitPixel };
    Font small{ L"Segoe UI", 10.0f, FontStyleRegular,   UnitPixel };
    Font tiny { L"Segoe UI",  9.0f, FontStyleRegular,   UnitPixel };
};

//------------------------------------------------------------------------------
// Widget table. Rects are the interactable areas; knobs use their circle.
//------------------------------------------------------------------------------
const Canvas::Widget Canvas::kWidgets[] = {
    // Oscillator card
    { Kind::Toggle,  1,  32, 110,  92, 26, L"OSC 1" },
    { Kind::Knob,    2,  56, 172,  48, 48, L"LEVEL" },
    { Kind::Choice,  3, 136, 186,  96, 28, L"WAVETABLE" },
    // Filter card
    { Kind::Toggle,  4, 272, 110,  92, 26, L"FILTER 1" },
    { Kind::Toggle,  7, 368, 110, 100, 26, L"OSC 1 IN" },
    { Kind::Knob,    5, 292, 172,  48, 48, L"CUTOFF" },
    { Kind::Knob,    6, 406, 172,  48, 48, L"RESONANCE" },
    // Envelope card
    { Kind::Knob,    8, 548, 130,  40, 40, L"ATTACK" },
    { Kind::Knob,    9, 656, 130,  40, 40, L"DECAY" },
    { Kind::Knob,   10, 548, 206,  40, 40, L"SUSTAIN" },
    { Kind::Knob,   11, 656, 206,  40, 40, L"RELEASE" },
    // Reverb card
    { Kind::Toggle, 12,  32, 312,  92, 26, L"REVERB" },
    { Kind::Knob,   13,  66, 364,  44, 44, L"DRY / WET" },
    { Kind::Knob,   14, 154, 364,  44, 44, L"DECAY" },
    // Master card
    { Kind::Knob,    0, 344, 342,  56, 56, L"VOLUME" },
};

const int Canvas::kWidgetCount = static_cast<int>(sizeof(kWidgets) / sizeof(kWidgets[0]));

//------------------------------------------------------------------------------
Canvas::Canvas(ParamHost* host)
    : host_(host)
{
}

Canvas::~Canvas() = default;

//------------------------------------------------------------------------------
void Canvas::releaseResources()
{
    fonts_.reset();
}

//------------------------------------------------------------------------------
// Painting
//------------------------------------------------------------------------------
void Canvas::paint(HDC hdc)
{
    if (!host_)
        return;

    if (!fonts_)
        fonts_ = std::make_unique<Fonts>();

    Graphics g(hdc);
    g.SetSmoothingMode(SmoothingModeAntiAlias);
    g.SetPixelOffsetMode(PixelOffsetModeHalf);
    g.SetTextRenderingHint(TextRenderingHintAntiAliasGridFit);

    const Fonts& fonts = *fonts_;

    SolidBrush background(kCanvasBg);
    g.FillRectangle(&background, 0, 0, kWidth, kHeight);

    paintHeader(g, fonts);

    struct CardDef { float x, y, w, h; const wchar_t* title; };
    static const CardDef kCards[] = {
        {  16.0f,  76.0f, 232.0f, 190.0f, L"OSCILLATOR 1" },
        { 256.0f,  76.0f, 232.0f, 190.0f, L"FILTER 1" },
        { 496.0f,  76.0f, 248.0f, 190.0f, L"ENVELOPE 1" },
        {  16.0f, 278.0f, 232.0f, 166.0f, L"REVERB" },
        { 256.0f, 278.0f, 232.0f, 166.0f, L"MASTER" },
        { 496.0f, 278.0f, 248.0f, 166.0f, L"ENGINE" },
    };
    for (const CardDef& card : kCards)
        paintCard(g, fonts, card.x, card.y, card.w, card.h, card.title);

    for (int i = 0; i < kWidgetCount; ++i)
    {
        const Widget& widget = kWidgets[i];
        switch (widget.kind)
        {
            case Kind::Knob:   paintKnob(g, fonts, widget);   break;
            case Kind::Toggle: paintToggle(g, fonts, widget); break;
            case Kind::Choice: paintChoice(g, fonts, widget); break;
        }
    }

    paintMasterExtras(g, fonts);
    paintInfo(g, fonts);
}

//------------------------------------------------------------------------------
void Canvas::paintHeader(Graphics& g, const Fonts& fonts)
{
    fillRoundRect(g, RectF(16.0f, 21.0f, 6.0f, 28.0f), 3.0f, kViolet, kViolet);

    const std::wstring first = L"SPECTRAL";
    drawText(g, first, fonts.title, kText, 32.0f, 8.0f, 400.0f, 34.0f, StringAlignmentNear);

    RectF measured;
    g.MeasureString(first.c_str(), static_cast<INT>(first.size()), &fonts.title,
                    PointF(0.0f, 0.0f), &measured);
    drawText(g, L"SYNTH", fonts.title, kGreen,
             32.0f + measured.Width + 8.0f, 8.0f, 240.0f, 34.0f, StringAlignmentNear);

    drawText(g, L"SPECTRAL SYNTH ENGINE  \u00B7  VST3 INSTRUMENT  \u00B7  GPLv3",
             fonts.small, kTextDim, 33.0f, 40.0f, 560.0f, 14.0f, StringAlignmentNear);
    drawText(g, L"v1.0.0", fonts.small, kTextFaint,
             640.0f, 40.0f, 104.0f, 14.0f, StringAlignmentFar);

    Pen separator(kCardBorder, 1.0f);
    g.DrawLine(&separator, 16.0f, 64.0f, 744.0f, 64.0f);
}

//------------------------------------------------------------------------------
void Canvas::paintCard(Graphics& g, const Fonts& fonts,
                       float x, float y, float w, float h, const wchar_t* title)
{
    fillRoundRect(g, RectF(x, y, w, h), 10.0f, kCardBg, kCardBorder);

    SolidBrush accent(kViolet);
    g.FillRectangle(&accent, RectF(x + 14.0f, y + 13.0f, 3.0f, 12.0f));

    drawText(g, title, fonts.card, kTitle,
             x + 24.0f, y + 8.0f, w - 40.0f, 20.0f, StringAlignmentNear);
}

//------------------------------------------------------------------------------
void Canvas::paintKnob(Graphics& g, const Fonts& fonts, const Widget& widget)
{
    const float cx = static_cast<float>(widget.x) + static_cast<float>(widget.w) * 0.5f;
    const float cy = static_cast<float>(widget.y) + static_cast<float>(widget.h) * 0.5f;
    const float radius = static_cast<float>(widget.w) * 0.5f;

    drawText(g, widget.label, fonts.tiny, kTextDim,
             cx - 52.0f, static_cast<float>(widget.y) - 16.0f, 104.0f, 13.0f,
             StringAlignmentCenter);

    SolidBrush body(kInset);
    g.FillEllipse(&body, RectF(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f));
    Pen rim(kCardBorder, 1.0f);
    g.DrawEllipse(&rim, RectF(cx - radius, cy - radius, radius * 2.0f, radius * 2.0f));

    const float arcRadius = radius - 3.5f;
    const RectF arcBox(cx - arcRadius, cy - arcRadius, arcRadius * 2.0f, arcRadius * 2.0f);

    Pen track(kTrack, 3.5f);
    track.SetStartCap(LineCapRound);
    track.SetEndCap(LineCapRound);
    g.DrawArc(&track, arcBox, 135.0f, 270.0f);

    float value = host_->getParamValue(widget.param);
    value = std::clamp(value, 0.0f, 1.0f);

    if (value > 0.002f)
    {
        Pen active(kViolet, 3.5f);
        active.SetStartCap(LineCapRound);
        active.SetEndCap(LineCapRound);
        g.DrawArc(&active, arcBox, 135.0f, 270.0f * value);
    }

    const float angle = (135.0f + 270.0f * value) * 3.14159265358979f / 180.0f;
    const float dotX = cx + arcRadius * std::cos(angle);
    const float dotY = cy + arcRadius * std::sin(angle);
    SolidBrush dot(kGreen);
    g.FillEllipse(&dot, RectF(dotX - 2.4f, dotY - 2.4f, 4.8f, 4.8f));

    wchar_t text[40] = {};
    if (!host_->getParamDisplay(widget.param, text, 40))
        text[0] = 0;

    drawText(g, text, fonts.value, kText,
             cx - 52.0f, static_cast<float>(widget.y) + static_cast<float>(widget.h) + 2.0f,
             104.0f, 14.0f, StringAlignmentCenter);
}

//------------------------------------------------------------------------------
void Canvas::paintToggle(Graphics& g, const Fonts& fonts, const Widget& widget)
{
    const bool on = host_->getParamValue(widget.param) > 0.5f;
    const RectF box(static_cast<float>(widget.x), static_cast<float>(widget.y),
                    static_cast<float>(widget.w), static_cast<float>(widget.h));

    if (on)
        fillRoundRect(g, box, 13.0f, kOnFill, kViolet);
    else
        fillRoundRect(g, box, 13.0f, kInset, kCardBorder);

    const float ledX = static_cast<float>(widget.x) + 14.0f;
    const float ledY = static_cast<float>(widget.y) + static_cast<float>(widget.h) * 0.5f;
    SolidBrush led(on ? kGreen : kOffLed);
    g.FillEllipse(&led, RectF(ledX - 3.5f, ledY - 3.5f, 7.0f, 7.0f));

    drawText(g, widget.label, fonts.label, on ? kText : kTextDim,
             static_cast<float>(widget.x) + 24.0f, static_cast<float>(widget.y),
             static_cast<float>(widget.w) - 30.0f, static_cast<float>(widget.h),
             StringAlignmentNear);
}

//------------------------------------------------------------------------------
void Canvas::paintChoice(Graphics& g, const Fonts& fonts, const Widget& widget)
{
    const float x = static_cast<float>(widget.x);
    const float y = static_cast<float>(widget.y);
    const float w = static_cast<float>(widget.w);
    const float h = static_cast<float>(widget.h);
    const float cy = y + h * 0.5f;

    fillRoundRect(g, RectF(x, y, w, h), 8.0f, kInset, kCardBorder);

    Pen chevron(kTextFaint, 1.7f);
    chevron.SetStartCap(LineCapRound);
    chevron.SetEndCap(LineCapRound);

    g.DrawLine(&chevron, x + 15.0f, cy - 4.0f, x + 10.0f, cy);
    g.DrawLine(&chevron, x + 10.0f, cy, x + 15.0f, cy + 4.0f);
    g.DrawLine(&chevron, x + w - 15.0f, cy - 4.0f, x + w - 10.0f, cy);
    g.DrawLine(&chevron, x + w - 10.0f, cy, x + w - 15.0f, cy + 4.0f);

    wchar_t text[48] = {};
    if (!host_->getParamDisplay(widget.param, text, 48))
        text[0] = 0;

    drawText(g, text, fonts.value, kText, x + 18.0f, y, w - 36.0f, h, StringAlignmentCenter);

    drawText(g, widget.label, fonts.small, kTextFaint,
             x - 8.0f, y - 16.0f, w + 16.0f, 13.0f, StringAlignmentCenter);
}

//------------------------------------------------------------------------------
void Canvas::paintMasterExtras(Graphics& g, const Fonts& fonts)
{
    drawText(g, L"STEREO OUT  \u00B7  32 VOICES", fonts.small, kTextFaint,
             272.0f, 416.0f, 200.0f, 14.0f, StringAlignmentCenter);
}

//------------------------------------------------------------------------------
void Canvas::paintInfo(Graphics& g, const Fonts& fonts)
{
    const float x = 512.0f;
    const float w = 216.0f;

    drawText(g, L"MIDI IN  \u2192  STEREO OUT", fonts.label, kText, x, 314.0f, w, 16.0f,
             StringAlignmentNear);
    drawText(g, L"64-bit VST3  \u00B7  GPLv3  \u00B7  no telemetry", fonts.tiny, kTextDim,
             x, 332.0f, w, 14.0f, StringAlignmentNear);

    Pen separator(kCardBorder, 1.0f);
    g.DrawLine(&separator, x, 356.0f, x + w, 356.0f);

    drawText(g, L"Drag", fonts.small, kText, x, 364.0f, 52.0f, 14.0f, StringAlignmentNear);
    drawText(g, L"adjust value", fonts.small, kTextDim, x + 56.0f, 364.0f, w - 56.0f, 14.0f,
             StringAlignmentNear);

    drawText(g, L"Double-click", fonts.small, kText, x, 384.0f, 84.0f, 14.0f, StringAlignmentNear);
    drawText(g, L"reset to default", fonts.small, kTextDim, x + 86.0f, 384.0f, w - 86.0f, 14.0f,
             StringAlignmentNear);

    drawText(g, L"Wheel", fonts.small, kText, x, 404.0f, 52.0f, 14.0f, StringAlignmentNear);
    drawText(g, L"fine adjustment", fonts.small, kTextDim, x + 56.0f, 404.0f, w - 56.0f, 14.0f,
             StringAlignmentNear);

    SolidBrush dot(kGreen);
    g.FillEllipse(&dot, RectF(x, 422.0f, 5.0f, 5.0f));
    drawText(g, L"dsp core online", fonts.tiny, kTextFaint, x + 10.0f, 418.0f, w - 10.0f, 14.0f,
             StringAlignmentNear);
}

//------------------------------------------------------------------------------
// Hit testing and interaction
//------------------------------------------------------------------------------
const Canvas::Widget* Canvas::hitTest(int x, int y) const
{
    for (int i = 0; i < kWidgetCount; ++i)
    {
        const Widget& widget = kWidgets[i];

        if (widget.kind == Kind::Knob)
        {
            const float cx = static_cast<float>(widget.x) + static_cast<float>(widget.w) * 0.5f;
            const float cy = static_cast<float>(widget.y) + static_cast<float>(widget.h) * 0.5f;
            const float radius = static_cast<float>(widget.w) * 0.5f;
            const float dx = static_cast<float>(x) - cx;
            const float dy = static_cast<float>(y) - cy;
            if (dx * dx + dy * dy <= radius * radius)
                return &widget;
        }
        else if (x >= widget.x && x < widget.x + widget.w &&
                 y >= widget.y && y < widget.y + widget.h)
        {
            return &widget;
        }
    }
    return nullptr;
}

//------------------------------------------------------------------------------
void Canvas::commitValue(const Widget& widget, float normalized)
{
    host_->beginGesture(widget.param);
    host_->setParamValue(widget.param, std::clamp(normalized, 0.0f, 1.0f));
    host_->endGesture(widget.param);
}

//------------------------------------------------------------------------------
bool Canvas::mouseDown(int x, int y)
{
    const Widget* widget = hitTest(x, y);
    if (!widget) return false;

    switch (widget->kind)
    {
        case Kind::Toggle:
        {
            const float current = host_->getParamValue(widget->param);
            commitValue(*widget, current > 0.5f ? 0.0f : 1.0f);
            return true;
        }
        case Kind::Choice:
        {
            const int steps = host_->getParamStepCount(widget->param);
            if (steps <= 0) return false;

            const float current = host_->getParamValue(widget->param);
            int index = static_cast<int>(std::lround(current * static_cast<float>(steps)));
            index += (x < widget->x + widget->w / 2) ? -1 : 1;
            index = std::clamp(index, 0, steps);
            commitValue(*widget, static_cast<float>(index) / static_cast<float>(steps));
            return true;
        }
        case Kind::Knob:
            dragParam_ = widget->param;
            dragStartY_ = y;
            dragStartValue_ = host_->getParamValue(widget->param);
            host_->beginGesture(widget->param);
            return true;
    }
    return false;
}

//------------------------------------------------------------------------------
void Canvas::mouseMove(int x, int y)
{
    (void)x;
    if (dragParam_ < 0) return;

    constexpr float kTravelPixels = 220.0f;
    const float delta = static_cast<float>(dragStartY_ - y) / kTravelPixels;
    host_->setParamValue(dragParam_, std::clamp(dragStartValue_ + delta, 0.0f, 1.0f));
}

//------------------------------------------------------------------------------
void Canvas::mouseUp()
{
    if (dragParam_ < 0) return;
    host_->endGesture(dragParam_);
    dragParam_ = -1;
}

//------------------------------------------------------------------------------
bool Canvas::mouseDoubleClick(int x, int y)
{
    // A double click must not leave a knob drag half-open.
    if (dragParam_ >= 0)
    {
        host_->endGesture(dragParam_);
        dragParam_ = -1;
    }

    const Widget* widget = hitTest(x, y);
    if (!widget) return false;

    commitValue(*widget, host_->getParamDefault(widget->param));
    return true;
}

//------------------------------------------------------------------------------
bool Canvas::mouseWheel(int x, int y, int wheelDelta)
{
    if (wheelDelta == 0) return false;

    const Widget* widget = hitTest(x, y);
    if (!widget || widget->kind == Kind::Toggle) return false;

    if (widget->kind == Kind::Choice)
    {
        const int steps = host_->getParamStepCount(widget->param);
        if (steps <= 0) return false;

        const float current = host_->getParamValue(widget->param);
        int index = static_cast<int>(std::lround(current * static_cast<float>(steps)));
        index += (wheelDelta > 0) ? 1 : -1;
        index = std::clamp(index, 0, steps);
        commitValue(*widget, static_cast<float>(index) / static_cast<float>(steps));
        return true;
    }

    const float step = (wheelDelta > 0) ? 0.02f : -0.02f;
    commitValue(*widget, std::clamp(host_->getParamValue(widget->param) + step, 0.0f, 1.0f));
    return true;
}

} // namespace ui
} // namespace spectral
