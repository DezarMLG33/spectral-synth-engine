//==============================================================================
// SpectralEditor.cpp â€” Win32 child window hosting the SpectralCanvas.
//==============================================================================

#include "SpectralEditor.h"
#include "SpectralSynth.h"

#include <windowsx.h>

#include <cstring>

namespace spectral {
namespace vst3 {

using Steinberg::kResultFalse;
using Steinberg::kResultTrue;

using ParamID = Steinberg::Vst::ParamID;
using String128 = Steinberg::Vst::String128;

namespace {

constexpr UINT kMsgParamChanged = WM_APP + 1;
constexpr wchar_t kWindowClass[] = L"SpectralSynthEditorWindow";

} // namespace

//------------------------------------------------------------------------------
SpectralEditor::SpectralEditor(Steinberg::Vst::SpectralSynth* owner)
    : owner_(owner)
    , canvas_(this)
{
    Gdiplus::GdiplusStartupInput input;
    gdiplusStarted_ = (Gdiplus::GdiplusStartup(&gdiplusToken_, &input, nullptr) == Gdiplus::Ok);
}

//------------------------------------------------------------------------------
SpectralEditor::~SpectralEditor()
{
    if (hwnd_)
    {
        HWND window = hwnd_;
        hwnd_ = nullptr;
        DestroyWindow(window);
    }

    if (owner_)
        owner_->attachEditor(nullptr);

    canvas_.releaseResources();

    if (gdiplusStarted_)
    {
        Gdiplus::GdiplusShutdown(gdiplusToken_);
        gdiplusToken_ = 0;
        gdiplusStarted_ = false;
    }
}

//------------------------------------------------------------------------------
// IPlugView
//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::isPlatformTypeSupported(Steinberg::FIDString type)
{
    if (type && std::strcmp(type, Steinberg::kPlatformTypeHWND) == 0)
        return kResultTrue;
    return kResultFalse;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::attached(void* parent, Steinberg::FIDString type)
{
    if (!parent)
        return kResultFalse;
    if (isPlatformTypeSupported(type) != kResultTrue)
        return kResultFalse;
    if (hwnd_)
        return kResultTrue;

    HINSTANCE instance = GetModuleHandleW(nullptr);

    WNDCLASSEXW windowClass = {};
    windowClass.cbSize = sizeof(windowClass);
    windowClass.style = CS_DBLCLKS;
    windowClass.lpfnWndProc = &SpectralEditor::wndProc;
    windowClass.hInstance = instance;
    windowClass.hCursor = LoadCursorW(nullptr, MAKEINTRESOURCEW(32512));
    windowClass.lpszClassName = kWindowClass;
    RegisterClassExW(&windowClass);

    hwnd_ = CreateWindowExW(0, kWindowClass, L"Spectral Synth",
                            WS_CHILD | WS_VISIBLE | WS_CLIPSIBLINGS | WS_CLIPCHILDREN,
                            0, 0, rect_.getWidth(), rect_.getHeight(),
                            static_cast<HWND>(parent), nullptr, instance, this);

    if (!hwnd_)
        return kResultFalse;

    return kResultTrue;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::removed()
{
    if (hwnd_)
    {
        HWND window = hwnd_;
        hwnd_ = nullptr;
        ReleaseCapture();
        DestroyWindow(window);
    }
    return kResultTrue;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::onWheel(float distance)
{
    (void)distance;
    return kResultFalse;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::onKeyDown(Steinberg::char16 key,
                                                       Steinberg::int16 keyCode,
                                                       Steinberg::int16 modifiers)
{
    (void)key;
    (void)keyCode;
    (void)modifiers;
    return kResultFalse;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::onKeyUp(Steinberg::char16 key,
                                                     Steinberg::int16 keyCode,
                                                     Steinberg::int16 modifiers)
{
    (void)key;
    (void)keyCode;
    (void)modifiers;
    return kResultFalse;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::getSize(Steinberg::ViewRect* size)
{
    if (!size)
        return kResultFalse;
    *size = rect_;
    return kResultTrue;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::onSize(Steinberg::ViewRect* newSize)
{
    (void)newSize;

    rect_ = Steinberg::ViewRect(0, 0, spectral::ui::Canvas::kWidth, spectral::ui::Canvas::kHeight);

    if (hwnd_)
    {
        SetWindowPos(hwnd_, nullptr, 0, 0, rect_.getWidth(), rect_.getHeight(),
                     SWP_NOZORDER | SWP_NOACTIVATE);
        InvalidateRect(hwnd_, nullptr, FALSE);
    }

    return kResultTrue;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::onFocus(Steinberg::TBool state)
{
    (void)state;
    return kResultFalse;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::setFrame(Steinberg::IPlugFrame* frame)
{
    frame_ = frame;
    return kResultTrue;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::canResize()
{
    return kResultFalse;
}

//------------------------------------------------------------------------------
Steinberg::tresult PLUGIN_API SpectralEditor::checkSizeConstraint(Steinberg::ViewRect* rect)
{
    if (!rect)
        return kResultFalse;

    rect->right = rect->left + spectral::ui::Canvas::kWidth;
    rect->bottom = rect->top + spectral::ui::Canvas::kHeight;
    return kResultTrue;
}

//------------------------------------------------------------------------------
void SpectralEditor::invalidateFromHost()
{
    if (hwnd_)
        PostMessageW(hwnd_, kMsgParamChanged, 0, 0);
}

//------------------------------------------------------------------------------
void SpectralEditor::detachOwner()
{
    owner_ = nullptr;
}

//------------------------------------------------------------------------------
// ParamHost
//------------------------------------------------------------------------------
float SpectralEditor::getParamValue(int paramId) const
{
    if (!owner_ || paramId < 0 || paramId >= Steinberg::Vst::kParamCount)
        return 0.0f;

    return owner_->getParamNormalized(static_cast<ParamID>(paramId));
}

//------------------------------------------------------------------------------
float SpectralEditor::getParamDefault(int paramId) const
{
    if (paramId < 0 || paramId >= Steinberg::Vst::kParamCount)
        return 0.0f;

    return Steinberg::Vst::kParamDefaults[paramId];
}

//------------------------------------------------------------------------------
int SpectralEditor::getParamStepCount(int paramId) const
{
    if (paramId < 0 || paramId >= Steinberg::Vst::kParamCount)
        return 0;

    return Steinberg::Vst::kParamStepCounts[paramId];
}

//------------------------------------------------------------------------------
bool SpectralEditor::getParamDisplay(int paramId, wchar_t* text, int textCapacity) const
{
    if (!owner_ || !text || textCapacity <= 1)
        return false;
    if (paramId < 0 || paramId >= Steinberg::Vst::kParamCount)
        return false;

    const auto tag = static_cast<ParamID>(paramId);

    String128 display = {};
    if (owner_->getParamStringByValue(tag, owner_->getParamNormalized(tag), display) !=
        Steinberg::kResultOk)
        return false;

    int index = 0;
    for (; index + 1 < textCapacity && display[index] != 0; ++index)
        text[index] = static_cast<wchar_t>(display[index]);
    text[index] = 0;

    return true;
}

//------------------------------------------------------------------------------
void SpectralEditor::beginGesture(int paramId)
{
    if (!owner_)
        return;
    owner_->beginEdit(static_cast<ParamID>(paramId));
}

//------------------------------------------------------------------------------
void SpectralEditor::setParamValue(int paramId, float normalized)
{
    if (!owner_)
        return;

    const auto tag = static_cast<ParamID>(paramId);
    owner_->setParamNormalized(tag, normalized);
    owner_->performEdit(tag, normalized);
}

//------------------------------------------------------------------------------
void SpectralEditor::endGesture(int paramId)
{
    if (!owner_)
        return;
    owner_->endEdit(static_cast<ParamID>(paramId));
}

//------------------------------------------------------------------------------
// Win32 window procedure
//------------------------------------------------------------------------------
LRESULT CALLBACK SpectralEditor::wndProc(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    if (message == WM_NCCREATE)
    {
        auto* create = reinterpret_cast<CREATESTRUCTW*>(lParam);
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, reinterpret_cast<LONG_PTR>(create->lpCreateParams));
        return DefWindowProcW(hwnd, message, wParam, lParam);
    }

    auto* self = reinterpret_cast<SpectralEditor*>(GetWindowLongPtrW(hwnd, GWLP_USERDATA));
    if (self)
        return self->handleMessage(hwnd, message, wParam, lParam);

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

//------------------------------------------------------------------------------
LRESULT SpectralEditor::handleMessage(HWND hwnd, UINT message, WPARAM wParam, LPARAM lParam)
{
    switch (message)
    {
        case WM_ERASEBKGND:
            return 1;

        case kMsgParamChanged:
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;

        case WM_PAINT:
        {
            PAINTSTRUCT paint = {};
            HDC dc = BeginPaint(hwnd, &paint);
            paintTo(hwnd, dc);
            EndPaint(hwnd, &paint);
            return 0;
        }

        case WM_LBUTTONDOWN:
        {
            SetFocus(hwnd);
            SetCapture(hwnd);
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            if (canvas_.mouseDown(x, y))
                InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_MOUSEMOVE:
            if (canvas_.isDragging())
            {
                canvas_.mouseMove(GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam));
                InvalidateRect(hwnd, nullptr, FALSE);
            }
            return 0;

        case WM_LBUTTONUP:
        {
            canvas_.mouseUp();
            if (GetCapture() == hwnd)
                ReleaseCapture();
            InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_LBUTTONDBLCLK:
        {
            const int x = GET_X_LPARAM(lParam);
            const int y = GET_Y_LPARAM(lParam);
            if (canvas_.mouseDoubleClick(x, y))
                InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_MOUSEWHEEL:
        {
            POINT point = { GET_X_LPARAM(lParam), GET_Y_LPARAM(lParam) };
            ScreenToClient(hwnd, &point);
            if (canvas_.mouseWheel(point.x, point.y, GET_WHEEL_DELTA_WPARAM(wParam)))
                InvalidateRect(hwnd, nullptr, FALSE);
            return 0;
        }

        case WM_DESTROY:
            if (hwnd == hwnd_)
                hwnd_ = nullptr;
            return 0;

        default:
            break;
    }

    return DefWindowProcW(hwnd, message, wParam, lParam);
}

//------------------------------------------------------------------------------
void SpectralEditor::paintTo(HWND hwnd, HDC dc)
{
    RECT client = {};
    GetClientRect(hwnd, &client);

    const int width = client.right - client.left;
    const int height = client.bottom - client.top;
    if (width <= 0 || height <= 0)
        return;

    HDC memory = CreateCompatibleDC(dc);
    if (!memory)
        return;

    HBITMAP bitmap = CreateCompatibleBitmap(dc, width, height);
    if (!bitmap)
    {
        DeleteDC(memory);
        return;
    }

    HGDIOBJ previous = SelectObject(memory, bitmap);
    canvas_.paint(memory);
    BitBlt(dc, 0, 0, width, height, memory, 0, 0, SRCCOPY);
    SelectObject(memory, previous);

    DeleteObject(bitmap);
    DeleteDC(memory);
}

} // namespace vst3
} // namespace spectral
