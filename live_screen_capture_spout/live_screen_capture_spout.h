// live_screen_capture_spout.h
#ifndef LIVE_SCREEN_CAPTURE_SPOUT_H
#define LIVE_SCREEN_CAPTURE_SPOUT_H

#include "core/object/object.h"
#include "core/object/class_db.h"
#include <d3d11.h>
#include <dxgi1_2.h>
#include <thread>
#include <atomic>

#include "SpoutDX/SpoutDX.h"

class LiveScreenCaptureSpout : public Object {
    GDCLASS(LiveScreenCaptureSpout, Object);

private:
    // DX11 device/context
    ID3D11Device* dx_device = nullptr;
    ID3D11DeviceContext* dx_context = nullptr;

    // Shared texture that will hold screen capture
    ID3D11Texture2D* shared_tex = nullptr;

    // DXGI duplication interface
    IDXGIOutputDuplication* duplication = nullptr;

    // Thread for continuous capture
    std::thread capture_thread;
    std::atomic_bool capturing = false;

    uint32_t width = 1920;
    uint32_t height = 1080;

    spoutDX spout;

public:
    // Start capturing the monitor
    void start_capture(int monitor_index, uint32_t w, uint32_t h, const String &spout_name);

    // Stop capturing
    void stop_capture();

protected:
    static void _bind_methods();
};

#endif // LIVE_SCREEN_CAPTURE_SPOUT_H
