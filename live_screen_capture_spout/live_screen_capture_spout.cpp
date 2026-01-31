// live_screen_capture_spout.cpp
#include "live_screen_capture_spout.h"
#include "core/io/logger.h"
#include "servers/rendering/rendering_device.h"
#include <d3d11.h>
#include <dxgi1_2.h>
#include <dxgi.h>
#include <thread>
#include <atomic>

void LiveScreenCaptureSpout::_bind_methods() {
    ClassDB::bind_method(D_METHOD("start_capture", "monitor_index", "width", "height", "spout_name"), &LiveScreenCaptureSpout::start_capture);
    ClassDB::bind_method(D_METHOD("stop_capture"), &LiveScreenCaptureSpout::stop_capture);
}


void LiveScreenCaptureSpout::start_capture(int monitor_index, uint32_t w, uint32_t h, const String &spout_name) {
    if (capturing) return;

    width = w;
    height = h;

    // ---- D3D11 Device ----
    HRESULT hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
                                   nullptr, 0, D3D11_SDK_VERSION,
                                   &dx_device, nullptr, &dx_context);
    if (FAILED(hr)) { ERR_PRINT("Failed to create D3D11 Device"); return; }


    // --- Set maximum frame latency to reduce GPU queue ---
    IDXGIDevice1* dxgiDevice1 = nullptr;
    if (SUCCEEDED(dx_device->QueryInterface(__uuidof(IDXGIDevice1), (void**)&dxgiDevice1))) {
        dxgiDevice1->SetMaximumFrameLatency(1); // lowest latency
        dxgiDevice1->Release();
    }

    // ---- Create shared DX11 texture ----
    D3D11_TEXTURE2D_DESC desc{};
    desc.Width = width;
    desc.Height = height;
    desc.MipLevels = 1;
    desc.ArraySize = 1;
    desc.Format = DXGI_FORMAT_B8G8R8A8_UNORM;
    desc.SampleDesc.Count = 1;
    desc.Usage = D3D11_USAGE_DEFAULT;
    desc.BindFlags = D3D11_BIND_SHADER_RESOURCE | D3D11_BIND_RENDER_TARGET;
    //desc.MiscFlags = D3D11_RESOURCE_MISC_SHARED;

    dx_device->CreateTexture2D(&desc, nullptr, &shared_tex);
    spout.OpenDirectX11(dx_device);
    spout.SetSenderName(spout_name.utf8().get_data());


    //dx_device->ShowCursor(TRUE);

    // ---- Start capture thread ----
    capturing = true;
    capture_thread = std::thread([this, monitor_index]() {
        CoInitializeEx(nullptr, COINIT_MULTITHREADED);

        SetThreadPriority(GetCurrentThread(), THREAD_PRIORITY_HIGHEST);

        IDXGIDevice* dxgi_device = nullptr;
        IDXGIAdapter* adapter = nullptr;
        IDXGIOutput* output = nullptr;
        IDXGIOutput1* output1 = nullptr;

        dx_device->QueryInterface(__uuidof(IDXGIDevice), (void**)&dxgi_device);
        dxgi_device->GetParent(__uuidof(IDXGIAdapter), (void**)&adapter);

        adapter->EnumOutputs(monitor_index, &output);
        output->QueryInterface(__uuidof(IDXGIOutput1), (void**)&output1);
        output1->DuplicateOutput(dx_device, &duplication);

        IDXGIResource* dxgi_resource = nullptr;
        ID3D11Texture2D* frame_tex = nullptr;
        DXGI_OUTDUPL_FRAME_INFO info{};

        while (capturing) {
            IDXGIResource* resource = nullptr;
            HRESULT hr = duplication->AcquireNextFrame(0, &info, &resource);
            if (hr == DXGI_ERROR_WAIT_TIMEOUT) continue;
            if (FAILED(hr)) break;

            resource->QueryInterface(__uuidof(ID3D11Texture2D), (void**)&frame_tex);
            //dx_context->CopyResource(shared_tex, frame_tex);

            spout.SendTexture(frame_tex);

            //if (spout.IsInitialized()) {
                //print_line("Spout initialized: TRUE");
            //} else {
                //print_line("Spout initialized: FALSE");
            //}

            frame_tex->Release();
            resource->Release();
            duplication->ReleaseFrame();
        }

        if (dxgi_device) dxgi_device->Release();
        if (adapter) adapter->Release();
        if (output1) output1->Release();
        if (output) output->Release();

        CoUninitialize();
    });
}

void LiveScreenCaptureSpout::stop_capture() {
    if (!capturing) return;
    capturing = false;
    if (capture_thread.joinable()) capture_thread.join();

    if (shared_tex) shared_tex->Release();
    if (duplication) duplication->Release();
    if (dx_context) dx_context->Release();
    if (dx_device) dx_device->Release();

}
