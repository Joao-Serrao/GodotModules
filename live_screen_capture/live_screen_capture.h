#ifndef LIVE_SCREEN_CAPTURE_H
#define LIVE_SCREEN_CAPTURE_H

#include "core/templates/vector.h"
#include "core/object/ref_counted.h"
#include "core/os/mutex.h"
#include "core/io/image.h"

#include <d3d11.h>
#include <dxgi1_2.h>
#include <thread>
#include <atomic>

namespace godot {

class LiveScreenCapture : public RefCounted {
    GDCLASS(LiveScreenCapture, RefCounted);

private:
    ID3D11Device* device = nullptr;
    ID3D11DeviceContext* context = nullptr;
    IDXGIOutputDuplication* duplication = nullptr;
    ID3D11Texture2D* cpu_tex = nullptr;

    std::thread capture_thread;
    std::atomic<bool> capturing = false;
    std::atomic<bool> frame_ready = false;

    int width = 0;
    int height = 0;
    int forced_w = 0;
    int forced_h = 0;
    int monitor_rotation = 0;        // Add this

    RECT monitor_rect{};              // Add this

    Vector<uint8_t> pixel_buffer;
    Vector<uint8_t> pixel_copy;
    Mutex buffer_mutex;

protected:
    static void _bind_methods();

public:
    LiveScreenCapture();
    ~LiveScreenCapture();

    // Make this match the cpp file exactly
    bool start_capture(int monitor_index, int force_width = 0, int force_height = 0, int rotation = 0);
    void stop_capture();
    Ref<Image> get_image_copy();
};

} // namespace godot

#endif
