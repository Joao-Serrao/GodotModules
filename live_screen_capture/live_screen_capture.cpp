#include "live_screen_capture.h"
#include "core/object/class_db.h"

#include <iostream>
#include <vector>
#include <cstdint>
#include <windows.h>
#include <d3d11.h>
#include <dxgi1_2.h>

using namespace godot;

void LiveScreenCapture::_bind_methods() {
    ClassDB::bind_method(D_METHOD("start_capture", "monitor_index", "force_width", "force_height", "rotation"), &LiveScreenCapture::start_capture);
    ClassDB::bind_method(D_METHOD("stop_capture"), &LiveScreenCapture::stop_capture);
    ClassDB::bind_method(D_METHOD("get_image_copy"), &LiveScreenCapture::get_image_copy);
}

LiveScreenCapture::LiveScreenCapture() {
    D3D_FEATURE_LEVEL level;
    HRESULT hr = D3D11CreateDevice(
        nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
        nullptr, 0, D3D11_SDK_VERSION, &device, &level, &context
    );

    if (FAILED(hr)) {
        std::cerr << "[LiveScreenCapture] Failed to create D3D11 device\n";
        device = nullptr;
    }
}

LiveScreenCapture::~LiveScreenCapture() {
    stop_capture();
    if (cpu_tex) cpu_tex->Release();
    if (duplication) duplication->Release();
    if (context) context->Release();
    if (device) device->Release();
}

void draw_cursor_to_buffer(uint8_t* buffer, int width, int height, int x, int y, HCURSOR hCursor) {
    ICONINFO icon_info;
    if (!GetIconInfo(hCursor, &icon_info)) return;

    int w = 0, h = 0;
    std::vector<uint32_t> colorPixels;
    std::vector<uint8_t> maskPixels;

    if (icon_info.hbmColor) {
        BITMAP bmpColor;
        GetObject(icon_info.hbmColor, sizeof(BITMAP), &bmpColor);
        w = bmpColor.bmWidth;
        h = bmpColor.bmHeight;

        HDC hdcScreen = GetDC(nullptr);
        HDC hdcMem = CreateCompatibleDC(hdcScreen);

        HBITMAP hBmp = CreateCompatibleBitmap(hdcScreen, w, h);
        HBITMAP oldBmp = (HBITMAP)SelectObject(hdcMem, hBmp);

        DrawIconEx(hdcMem, 0, 0, hCursor, w, h, 0, nullptr, DI_NORMAL);

        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -h;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;

        colorPixels.resize(w * h);
        GetDIBits(hdcMem, hBmp, 0, h, reinterpret_cast<void*>(colorPixels.data()), &bi, DIB_RGB_COLORS);

        SelectObject(hdcMem, oldBmp);
        DeleteObject(hBmp);
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);

        for (int cy = 0; cy < h; cy++) {
            for (int cx = 0; cx < w; cx++) {
                int px = x + cx;
                int py = (y + cy);
                if (px < 0 || px >= width || py < 0 || py >= height) continue;

                uint32_t pixel = colorPixels[cy * w + cx];
                uint8_t a = (pixel >> 24) & 0xFF;
                uint8_t r = (pixel >> 16) & 0xFF;
                uint8_t g = (pixel >> 8) & 0xFF;
                uint8_t b = pixel & 0xFF;

                uint8_t* dst = buffer + (py * width + px) * 4;
                float alpha = a / 255.0f;

                dst[0] = static_cast<uint8_t>(b * alpha + dst[0] * (1 - alpha));
                dst[1] = static_cast<uint8_t>(g * alpha + dst[1] * (1 - alpha));
                dst[2] = static_cast<uint8_t>(r * alpha + dst[2] * (1 - alpha));
            }
        }
    }
    else if (icon_info.hbmMask) {
        BITMAP bmpMask;
        GetObject(icon_info.hbmMask, sizeof(BITMAP), &bmpMask);
        w = bmpMask.bmWidth;
        h = bmpMask.bmHeight / 2;

        maskPixels.resize(w * h * 2);
        HDC hdcScreen = GetDC(nullptr);
        HDC hdcMem = CreateCompatibleDC(hdcScreen);

        HBITMAP oldBmp = (HBITMAP)SelectObject(hdcMem, icon_info.hbmMask);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = w;
        bi.bmiHeader.biHeight = -bmpMask.bmHeight;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 1;
        bi.bmiHeader.biCompression = BI_RGB;

        GetDIBits(hdcMem, icon_info.hbmMask, 0, bmpMask.bmHeight, maskPixels.data(), &bi, DIB_RGB_COLORS);
        SelectObject(hdcMem, oldBmp);
        DeleteDC(hdcMem);
        ReleaseDC(nullptr, hdcScreen);

        for (int cy = 0; cy < h; cy++) {
            for (int cx = 0; cx < w; cx++) {
                int px = x + cx;
                int py = (y + cy);
                if (px < 0 || px >= width || py < 0 || py >= height) continue;

                int maskIndex = cy * w + cx;
                bool and_bit = (maskPixels[maskIndex / 8] >> (7 - (maskIndex % 8))) & 1;
                bool xor_bit = (maskPixels[(maskIndex + w * h) / 8] >> (7 - ((maskIndex + w * h) % 8))) & 1;

                uint8_t* dst = buffer + (py * width + px) * 4;

                if (!and_bit && xor_bit) {
                    dst[0] = 255; dst[1] = 255; dst[2] = 255;
                } else if (!and_bit && !xor_bit) {
                    dst[0] = 0; dst[1] = 0; dst[2] = 0;
                } else if (and_bit && xor_bit) {
                    dst[0] = 255 - dst[0];
                    dst[1] = 255 - dst[1];
                    dst[2] = 255 - dst[2];
                }
            }
        }
    }

    if (icon_info.hbmColor) DeleteObject(icon_info.hbmColor);
    if (icon_info.hbmMask) DeleteObject(icon_info.hbmMask);
}

bool LiveScreenCapture::start_capture(int monitor_index, int force_width, int force_height, int rotation) {
    if (!device || capturing) return false;

    forced_w = width  = force_width;
    forced_h = height = force_height;
    monitor_rotation = rotation;

    pixel_buffer.resize(width * height * 4);
    capturing = true;

    capture_thread = std::thread([this, monitor_index]() {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);

        IDXGIDevice* dxgi_device = nullptr;
        IDXGIAdapter* adapter = nullptr;
        IDXGIOutput* output = nullptr;
        IDXGIOutput1* output1 = nullptr;

        if (FAILED(device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgi_device))) goto cleanup;
        if (FAILED(dxgi_device->GetParent(__uuidof(IDXGIAdapter), (void**)&adapter))) goto cleanup;
        if (adapter->EnumOutputs(monitor_index, &output) != S_OK) goto cleanup;
        if (FAILED(output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1))) goto cleanup;
        if (FAILED(output1->DuplicateOutput(device, &duplication))) goto cleanup;

        // Get monitor bounds
        DXGI_OUTPUT_DESC output_desc;
        output->GetDesc(&output_desc);
        monitor_rect = output_desc.DesktopCoordinates;

        // Create CPU staging texture
        D3D11_TEXTURE2D_DESC desc; // declare first
        ZeroMemory(&desc, sizeof(desc)); // initialize
        desc.Width  = width;
        desc.Height = height;
        desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
        desc.Usage = D3D11_USAGE_STAGING;
        desc.CPUAccessFlags = D3D11_CPU_ACCESS_READ;
        desc.MipLevels = 1;
        desc.ArraySize = 1;
        desc.SampleDesc.Count = 1;

        if (FAILED(device->CreateTexture2D(&desc, nullptr, &cpu_tex))) goto cleanup;

        while (capturing) {
            IDXGIResource* resource = nullptr;
            ID3D11Texture2D* gpu_tex = nullptr;
            DXGI_OUTDUPL_FRAME_INFO info;

            HRESULT hr = duplication->AcquireNextFrame(0, &info, &resource);
            if (hr == DXGI_ERROR_WAIT_TIMEOUT) continue;
            if (FAILED(hr)) break;

            resource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&gpu_tex);
            context->CopyResource(cpu_tex, gpu_tex);

            D3D11_MAPPED_SUBRESOURCE map;
            if (SUCCEEDED(context->Map(cpu_tex, 0, D3D11_MAP_READ, 0, &map))) {
                MutexLock lock(buffer_mutex);
                uint8_t* dst = pixel_buffer.ptrw();
                const uint8_t* src = (const uint8_t*)map.pData;

                // Copy pixels from GPU texture to CPU buffer (flip vertically)
                for (int y = 0; y < height; y++) {
                    memcpy(dst + y * width * 4,
                           src + (height - 1 - y) * map.RowPitch,
                           width * 4);
                }



                frame_ready = true;
                context->Unmap(cpu_tex, 0);
            }

            if (gpu_tex) gpu_tex->Release();
            if (resource) resource->Release();
            duplication->ReleaseFrame();
        }

    cleanup:
        if (output1) output1->Release();
        if (output) output->Release();
        if (adapter) adapter->Release();
        if (dxgi_device) dxgi_device->Release();
        CoUninitialize();
    });


    return true;
}

void LiveScreenCapture::stop_capture() {
    if (!capturing) return;
    capturing = false;
    if (capture_thread.joinable()) capture_thread.join();
}

// Rotate 90° counter-clockwise and flip horizontally
void rotate_image_90_ccw(const uint8_t* src, uint8_t* dst, int src_w, int src_h) {
    for (int y = 0; y < src_h; y++) {
        for (int x = 0; x < src_w; x++) {
            int src_index = (y * src_w + x) * 4;
            int dst_index = ((src_w - 1 - x) * src_h + (src_h - 1 - y)) * 4; // flip horizontally
            memcpy(dst + dst_index, src + src_index, 4);
        }
    }
}

// Rotate 180° clockwise
void rotate_image_180(const uint8_t* src, uint8_t* dst, int width, int height) {
    for (int y = 0; y < height; y++) {
        for (int x = 0; x < width; x++) {
            int src_index = (y * width + x) * 4;
            int dst_index = ((height - 1 - y) * width + (width - 1 - x)) * 4;
            memcpy(dst + dst_index, src + src_index, 4);
        }
    }
}

// Rotate 270° counter-clockwise (or 90° clockwise)
void rotate_image_270_ccw(const uint8_t* src, uint8_t* dst, int src_w, int src_h) {
    for (int y = 0; y < src_h; y++) {
        for (int x = 0; x < src_w; x++) {
            int src_index = (y * src_w + x) * 4;
            int dst_index = (x * src_h + (src_h - 1 - y)) * 4;
            memcpy(dst + dst_index, src + src_index, 4);
        }
    }
}




Ref<Image> LiveScreenCapture::get_image_copy() {
    if (!frame_ready) return nullptr;

    MutexLock lock(buffer_mutex);

    // Determine final width/height after rotation
    int final_w = (monitor_rotation == 90 || monitor_rotation == 270) ? height : width;
    int final_h = (monitor_rotation == 90 || monitor_rotation == 270) ? width : height;

    // Resize pixel_copy to match final image size
    if (pixel_copy.size() != final_w * final_h * 4)
        pixel_copy.resize(final_w * final_h * 4);

    uint8_t* dst = pixel_copy.ptrw();
    const uint8_t* src = pixel_buffer.ptr();

    // Rotate according to monitor rotation
   switch (monitor_rotation) {
        case 0:
            for (int y = 0; y < height; y++)
                memcpy(dst + y * width * 4, src + (height - 1 - y) * width * 4, width * 4);
            break;
        case 90:
            rotate_image_90_ccw(src, dst, width, height);
            break;
        case 180:
            rotate_image_180(src, dst, width, height);
            break;
        case 270:
            rotate_image_270_ccw(src, dst, width, height);
            break;
    }

    CURSORINFO ci{};
    ci.cbSize = sizeof(CURSORINFO);
    if (GetCursorInfo(&ci) && (ci.flags & CURSOR_SHOWING)) {
        int cursor_x = ci.ptScreenPos.x - monitor_rect.left;
        int cursor_y = ci.ptScreenPos.y - monitor_rect.top;

        draw_cursor_to_buffer(dst, final_w, final_h, cursor_x, cursor_y, ci.hCursor);
    }



    // Create Godot Image
    Ref<Image> img;
    img.instantiate();
    img->create_empty(final_w, final_h, false, Image::FORMAT_RGBA8);
    img->set_data(final_w, final_h, false, Image::FORMAT_RGBA8, pixel_copy);

    return img;
}


