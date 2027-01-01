// license:BSD-3-Clause
//
// Shared Dear ImGui plumbing for every window that paints the panel: the
// main windows (window_sdl.cpp / window_win.cpp / window_mac.mm), the
// plug-in windows (vst3/view_win.cpp / vst3/view_mac.mm) and the headless
// shot (ui/shot.h). Contexts and GPU targets stay per window (they cannot
// be shared); only the code is. The PC editor windows (ui/pc_window*)
// make their own contexts; on Windows they share the device handling here.
//
// The SDL family lives in imgui_shell_sdl.h next to this file: macOS
// plug-ins must not gain an SDL dependency through this header.

#ifndef S_MU2000_UI_IMGUI_SHELL_H
#define S_MU2000_UI_IMGUI_SHELL_H

#pragma once

#include "ui/draw_imgui.h"
#include "ui/font_file.h"
#include "ui/tex.h"

#include "imgui.h"

#include <functional>

#if defined(_WIN32)
#ifndef NOMINMAX
#define NOMINMAX
#endif
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include "backends/imgui_impl_dx11.h"
#include "backends/imgui_impl_dx12.h"
#include "backends/imgui_impl_win32.h"
#include "dxgi_stay.h"
#include <d3d11.h>
#include <d3d12.h>
#include <dxgi1_4.h>
#include <windows.h>
#elif defined(__APPLE__)
// The Metal definitions, but ONLY for Objective-C++: this header is also read by
// plain C++ translation units (ui/app.h -> ui/shot.h reaches it from gui_mac.cpp),
// and Metal.h pulls in Foundation, which is not C++-clean - including it from a
// .cpp fails in NSObjCRuntime.h with "expected unqualified-id" and broke the mac
// build. The __OBJC__ section further down only forward-declares CAMetalLayer for
// C++, which is all plain C++ ever needs from here; the metal_* helpers that use
// the real types live inside #ifdef __OBJC__ themselves.
#ifdef __OBJC__
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#endif
#include "backends/imgui_impl_metal.h"
#else
#include <fontconfig/fontconfig.h>
#endif

#ifdef __OBJC__
@class NSView;
@class UIView;
@class CAMetalLayer;
@protocol CAMetalDrawable;
@protocol MTLCommandQueue;
#endif

// rpcndr's legacy `#define small char` is re-live in TUs that reached the
// windows.h chain only through the includes above; fonts.h's guard can help
// before, this one helps at every f.small below (see the comment there).
#if defined(_MSC_VER) && defined(small)
#undef small
#endif

namespace ui {
namespace imshell {

// ---- fonts ---------------------------------------------------------------
//
// One CJK font in all three slots at 16 px, from ui/font_file.h. Falls back
// to the embedded font (slots stay null: English only). Adds to the current
// context, so call it after SetCurrentContext (new_context below does both).
//
// **This set is only for the window's own pieces** -- the button strip, the
// popups. The panel picture does not use it: panel.cpp rasterizes its own six
// sizes whenever the window changes size, because the LCD lettering is 4-9 px
// and one 16 px font scaled down is unreadable there.
inline im::fonts panel_fonts()
{
	im::fonts f{};
	const float em = cjk_face_em(false);
	f.label = f.small = f.tiny = add_cjk_ui_font(ImGui::GetIO().Fonts, 16.0f * em);
	f.label_px = 13.0f * em;
	f.small_px = 8.5f * em;
	f.tiny_px = 6.5f * em;
	// The strip at the top of the window: its own size, not a panel slot.
	//
	// This is GDI's 13 (toolbar.h), the same number as the panel's label slot,
	// and it is what the strip draws at on macOS and for Latin everywhere.
	// Windows CJK labels are scaled up inside toolbar::paint, because kanji
	// fill the em and Latin caps reach only 0.70 of it, so one size cannot suit
	// both in a 26 px band. It is a window fixed size: the strip does not scale
	// with the window, so a resize must not make it jump around.
	f.bar_px = 13.0f * em;
	return f;
}

// A context for one more panel window, current on return.
inline ImGuiContext *new_context()
{
	IMGUI_CHECKVERSION();
	ImGuiContext *ctx = ImGui::CreateContext();
	ImGui::SetCurrentContext(ctx);
	ImGuiIO &io = ImGui::GetIO();
	io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
	io.IniFilename = nullptr;    // no imgui.ini beside the ROMs or project
	return ctx;
}

#ifdef _WIN32

// ---- Direct3D family: main window, plug-in window, PC windows, headless shot
//
// A window draws with Direct3D 12 when it can and with Direct3D 11 otherwise.
// The choice is made when the window opens, and once more if the device is lost
// or frames keep failing: from then on the window uses Direct3D 11. The ImGui
// context outlives the switch, so the contents carry on where they were.

struct dx11_state {
	ID3D11Device *dev = nullptr;
	ID3D11DeviceContext *ctx = nullptr;
	IDXGISwapChain *swap = nullptr;      // null for the headless shot
	ID3D11RenderTargetView *rtv = nullptr;
	ImGuiContext *imgui = nullptr;
	im::fonts fonts{};
	int resize_w = 0, resize_h = 0;      // pending, applied before the next frame

	HWND hwnd = nullptr;                 // null for the headless shot
	HRESULT hr = S_OK;                   // why the last open failed
	bool renderer = false;               // an ImGui renderer backend is attached
	// A window that has had a flip model swap chain cannot go back to the blt
	// model, even after that swap chain is gone
	bool flip_only = false;
	int reopen_left = 8;                 // tries left, see gpu_ready
	ULONGLONG reopen_wait = 1000, reopen_at = 0, opened_at = 0;

	bool use_dx12 = false;
	ID3D12Device *d12_dev = nullptr;
	ID3D12CommandQueue *d12_queue = nullptr;
	IDXGISwapChain3 *d12_swap = nullptr;
	ID3D12DescriptorHeap *d12_rtv_heap = nullptr, *d12_srv_heap = nullptr;
	ID3D12CommandAllocator *d12_alloc[2] = {};
	ID3D12GraphicsCommandList *d12_list = nullptr;
	ID3D12Resource *d12_targets[2] = {};
	ID3D12Fence *d12_fence = nullptr;
	HANDLE d12_fence_event = nullptr;
	UINT64 d12_fence_values[2] = {}, d12_next_fence = 0;
	bool d12_has_submitted_work = false;
	bool d12_failed = false;             // give Direct3D 12 up before the next frame
	int d12_misses = 0;                  // frames in a row that could not be drawn
	UINT d12_frame_index = 0;            // matches the renderer backend's own two-slot ring
	UINT d12_rtv_step = 0, d12_srv_step = 0;
	bool d12_srv_used[128] = {};
};

// ---- Direct3D 12

inline void dx12_release_targets(dx11_state &st)
{
	for (auto &target : st.d12_targets)
		if (target) { target->Release(); target = nullptr; }
}

inline bool dx12_make_targets(dx11_state &st)
{
	D3D12_CPU_DESCRIPTOR_HANDLE h = st.d12_rtv_heap->GetCPUDescriptorHandleForHeapStart();
	for (UINT i = 0; i < 2; ++i) {
		if (FAILED(st.d12_swap->GetBuffer(i, IID_PPV_ARGS(&st.d12_targets[i])))) {
			dx12_release_targets(st);
			return false;
		}
		st.d12_dev->CreateRenderTargetView(st.d12_targets[i], nullptr, h);
		h.ptr += st.d12_rtv_step;
	}
	return true;
}

inline bool dx12_device_removed(dx11_state &st)
{
	return (st.d12_fence && st.d12_fence->GetCompletedValue() == (~UINT64(0))) ||
	       (st.d12_dev && FAILED(st.d12_dev->GetDeviceRemovedReason()));
}

// Waits until the queue has passed a fence value, or the time is up. Polls
// where the event cannot be used; never takes a failed wait for completion.
inline bool dx12_wait_fence(dx11_state &st, UINT64 value, DWORD ms)
{
	if (!st.d12_fence)
		return false;
	const ULONGLONG started = GetTickCount64();
	for (;;) {
		const UINT64 completed = st.d12_fence->GetCompletedValue();
		if (completed == (~UINT64(0)))       // the device is gone
			return false;
		if (completed >= value)
			return true;
		const ULONGLONG spent = GetTickCount64() - started;
		if (spent >= ms || dx12_device_removed(st))
			return false;
		if (!st.d12_fence_event ||
		    FAILED(st.d12_fence->SetEventOnCompletion(value, st.d12_fence_event)) ||
		    WaitForSingleObject(st.d12_fence_event, DWORD(ms - spent)) == WAIT_FAILED)
			Sleep(1);
	}
}

// True once nothing on the GPU can still use this window's objects. A removed
// device runs nothing any more, so that counts too.
inline bool dx12_wait_idle(dx11_state &st, DWORD ms)
{
	if (!st.d12_has_submitted_work)
		return true;
	if (!dx12_device_removed(st)) {
		const UINT64 v = ++st.d12_next_fence;
		if ((FAILED(st.d12_queue->Signal(st.d12_fence, v)) || !dx12_wait_fence(st, v, ms)) &&
		    !dx12_device_removed(st))
			return false;
	}
	st.d12_has_submitted_work = false;
	return true;
}

// The caller has made sure the GPU is idle
inline void dx12_close(dx11_state &st)
{
	dx12_release_targets(st);
	for (auto &p : st.d12_alloc)
		if (p) { p->Release(); p = nullptr; }
	if (st.d12_list) { st.d12_list->Release(); st.d12_list = nullptr; }
	if (st.d12_swap) { st.d12_swap->Release(); st.d12_swap = nullptr; }
	if (st.d12_rtv_heap) { st.d12_rtv_heap->Release(); st.d12_rtv_heap = nullptr; }
	if (st.d12_srv_heap) { st.d12_srv_heap->Release(); st.d12_srv_heap = nullptr; }
	if (st.d12_queue) { st.d12_queue->Release(); st.d12_queue = nullptr; }
	if (st.d12_fence) { st.d12_fence->Release(); st.d12_fence = nullptr; }
	if (st.d12_fence_event) { CloseHandle(st.d12_fence_event); st.d12_fence_event = nullptr; }
	if (st.d12_dev) { st.d12_dev->Release(); st.d12_dev = nullptr; }
	st.use_dx12 = false;
}

// The last slot is a spare. The renderer backend does not check what it is
// given, so when the others run out it gets that one: a picture may be wrong
// for a frame, and then the window moves to Direct3D 11, which has no such limit.
constexpr UINT DX12_SRV_SPARE = 127;

inline void dx12_srv_alloc(ImGui_ImplDX12_InitInfo *info, D3D12_CPU_DESCRIPTOR_HANDLE *cpu, D3D12_GPU_DESCRIPTOR_HANDLE *gpu)
{
	auto *st = static_cast<dx11_state *>(info->UserData);
	UINT i = 0;
	while (i < DX12_SRV_SPARE && st->d12_srv_used[i])
		++i;
	if (i == DX12_SRV_SPARE)
		st->d12_failed = true;
	st->d12_srv_used[i] = true;
	*cpu = st->d12_srv_heap->GetCPUDescriptorHandleForHeapStart();
	*gpu = st->d12_srv_heap->GetGPUDescriptorHandleForHeapStart();
	cpu->ptr += SIZE_T(i) * st->d12_srv_step;
	gpu->ptr += UINT64(i) * st->d12_srv_step;
}

inline void dx12_srv_free(ImGui_ImplDX12_InitInfo *info, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE)
{
	auto *st = static_cast<dx11_state *>(info->UserData);
	const SIZE_T base = st->d12_srv_heap->GetCPUDescriptorHandleForHeapStart().ptr;
	st->d12_srv_used[(cpu.ptr - base) / st->d12_srv_step] = false;
}

// Looked up by name rather than linked: Windows before 10 has no d3d12.dll, and
// an import would stop the program from loading before Direct3D 11 is tried.
// Only the system's own copy will do, not one lying beside the program. The
// renderer backend then uses the one loaded here.
inline HRESULT dx12_create_device(ID3D12Device **dev)
{
	const HMODULE dll = LoadLibraryExW(L"d3d12.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	if (!dll)
		return E_FAIL;
	const auto create = reinterpret_cast<PFN_D3D12_CREATE_DEVICE>(
		reinterpret_cast<void *>(GetProcAddress(dll, "D3D12CreateDevice")));
	if (!create)
		return E_FAIL;
	return create(nullptr, D3D_FEATURE_LEVEL_11_0, __uuidof(ID3D12Device), reinterpret_cast<void **>(dev));
}

inline HRESULT dx12_create_objects(dx11_state &st)
{
	HRESULT hr = dx12_create_device(&st.d12_dev);
	if (FAILED(hr))
		return hr;

	D3D12_COMMAND_QUEUE_DESC q{};
	q.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
	if (FAILED(hr = st.d12_dev->CreateCommandQueue(&q, IID_PPV_ARGS(&st.d12_queue))))
		return hr;

	D3D12_DESCRIPTOR_HEAP_DESC d{};
	d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV;
	d.NumDescriptors = 2;
	if (FAILED(hr = st.d12_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&st.d12_rtv_heap))))
		return hr;
	d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV;
	d.NumDescriptors = DX12_SRV_SPARE + 1;
	d.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
	if (FAILED(hr = st.d12_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&st.d12_srv_heap))))
		return hr;
	st.d12_rtv_step = st.d12_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
	st.d12_srv_step = st.d12_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);

	for (auto &a : st.d12_alloc)
		if (FAILED(hr = st.d12_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a))))
			return hr;
	if (FAILED(hr = st.d12_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, st.d12_alloc[0], nullptr, IID_PPV_ARGS(&st.d12_list))) ||
	    FAILED(hr = st.d12_list->Close()) ||
	    FAILED(hr = st.d12_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&st.d12_fence))))
		return hr;
	st.d12_fence_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	if (!st.d12_fence_event)
		return E_FAIL;

	// Last, since it is the one step that marks the window (flip_only)
	IDXGIFactory4 *factory = nullptr;
	if (FAILED(hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory))))
		return hr;
	DXGI_SWAP_CHAIN_DESC1 sd{};
	sd.BufferCount = 2;
	sd.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
	sd.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT;
	sd.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
	sd.SampleDesc.Count = 1;
	IDXGISwapChain1 *s1 = nullptr;
	hr = factory->CreateSwapChainForHwnd(st.d12_queue, st.hwnd, &sd, nullptr, nullptr, &s1);
	factory->Release();
	if (FAILED(hr))
		return hr;
	st.flip_only = true;
	hr = s1->QueryInterface(IID_PPV_ARGS(&st.d12_swap));
	s1->Release();
	if (FAILED(hr))
		return hr;
	ui::dxgi_stay(st.d12_swap, st.hwnd);
	HMODULE pinned = nullptr;
	GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, L"d3d12.dll", &pinned);
	return dx12_make_targets(st) ? S_OK : E_FAIL;
}

// Everything up to the renderer backend, whose device objects are made here
// too: left to the first frame, a failure there would stop the program.
// Needs the window's ImGui context. Leaves nothing behind when it fails.
inline bool dx12_open(dx11_state &st)
{
	st.hr = dx12_create_objects(st);
	if (SUCCEEDED(st.hr)) {
		ImGui_ImplDX12_InitInfo info{};
		info.Device = st.d12_dev;
		info.CommandQueue = st.d12_queue;
		info.NumFramesInFlight = 2;
		info.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
		info.UserData = &st;
		info.SrvDescriptorHeap = st.d12_srv_heap;
		info.SrvDescriptorAllocFn = dx12_srv_alloc;
		info.SrvDescriptorFreeFn = dx12_srv_free;
		if (ImGui_ImplDX12_Init(&info)) {
			if (ImGui_ImplDX12_CreateDeviceObjects()) {
				st.use_dx12 = st.renderer = true;
				return true;
			}
			ImGui_ImplDX12_Shutdown();
		}
		st.hr = E_FAIL;
	}
	dx12_close(st);
	return false;
}

// One frame. False when nothing could be drawn; if that goes on, or the device
// is lost, d12_failed is set and gpu_ready moves the window to Direct3D 11.
inline bool dx12_frame(dx11_state &st, int w, int h,
                       const std::function<void()> &ui, const float clear[4])
{
	const auto miss = [&] {
		if (++st.d12_misses >= 30)           // about a second
			st.d12_failed = true;
		return false;
	};
	if (st.resize_w > 0 && st.resize_h > 0) {
		if (!dx12_wait_idle(st, 5000)) {
			st.d12_failed = true;
			return false;
		}
		// Stays pending until it has worked: never draw into released targets
		dx12_release_targets(st);
		if (FAILED(st.d12_swap->ResizeBuffers(0, UINT(st.resize_w), UINT(st.resize_h), DXGI_FORMAT_UNKNOWN, 0)) ||
		    !dx12_make_targets(st))
			return miss();
		st.resize_w = st.resize_h = 0;
	}
	const UINT slot = st.d12_frame_index % 2;
	if (!dx12_wait_fence(st, st.d12_fence_values[slot], 5000)) {
		st.d12_failed = true;
		return false;
	}
	const UINT i = st.d12_swap->GetCurrentBackBufferIndex();
	if (FAILED(st.d12_alloc[slot]->Reset()) || FAILED(st.d12_list->Reset(st.d12_alloc[slot], nullptr)))
		return miss();

	D3D12_RESOURCE_BARRIER b{};
	b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	b.Transition.pResource = st.d12_targets[i];
	b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT;
	b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	st.d12_list->ResourceBarrier(1, &b);
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = st.d12_rtv_heap->GetCPUDescriptorHandleForHeapStart();
	rtv.ptr += SIZE_T(i) * st.d12_rtv_step;
	st.d12_list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
	st.d12_list->ClearRenderTargetView(rtv, clear, 0, nullptr);
	const D3D12_VIEWPORT vp{ 0, 0, float(w), float(h), 0, 1 };
	const D3D12_RECT rc{ 0, 0, w, h };
	st.d12_list->RSSetViewports(1, &vp);
	st.d12_list->RSSetScissorRects(1, &rc);
	st.d12_list->SetDescriptorHeaps(1, &st.d12_srv_heap);

	ImGui_ImplDX12_NewFrame();
	ui();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), st.d12_list);
	++st.d12_frame_index;                    // with the backend, whatever happens below

	b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET;
	b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	st.d12_list->ResourceBarrier(1, &b);
	if (FAILED(st.d12_list->Close()))
		return miss();
	ID3D12CommandList *lists[] = { st.d12_list };
	st.d12_queue->ExecuteCommandLists(1, lists);
	st.d12_has_submitted_work = true;
	const HRESULT shown = st.d12_swap->Present(0, 0);   // no wait: the 30 Hz timers decide the pace
	st.d12_fence_values[slot] = ++st.d12_next_fence;
	if (FAILED(st.d12_queue->Signal(st.d12_fence, st.d12_next_fence)) || FAILED(shown)) {
		st.d12_failed = true;
		return false;
	}
	st.d12_misses = 0;
	return true;
}

// ---- Direct3D 11

inline void dx11_make_target(dx11_state &st)
{
	ID3D11Texture2D *back = nullptr;
	if (SUCCEEDED(st.swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&back))) {
		st.dev->CreateRenderTargetView(back, nullptr, &st.rtv);
		back->Release();
	}
}

inline void dx11_close(dx11_state &st)
{
	if (st.rtv) { st.rtv->Release(); st.rtv = nullptr; }
	if (st.swap) { st.swap->Release(); st.swap = nullptr; }
	if (st.ctx) { st.ctx->Release(); st.ctx = nullptr; }
	if (st.dev) { st.dev->Release(); st.dev = nullptr; }
}

// A swap chain for the window, or a WARP device without one (shot), and the
// renderer backend. Needs the ImGui context, like dx12_open.
inline bool dx11_open(dx11_state &st)
{
	const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
	D3D_FEATURE_LEVEL got;
	if (st.hwnd) {
		DXGI_SWAP_CHAIN_DESC sd{};
		sd.BufferCount       = 2;
		sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		sd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		sd.OutputWindow      = st.hwnd;
		sd.SampleDesc.Count  = 1;
		sd.Windowed          = TRUE;
		sd.SwapEffect        = st.flip_only ? DXGI_SWAP_EFFECT_FLIP_DISCARD : DXGI_SWAP_EFFECT_DISCARD;
		st.hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
		                                      levels, 2, D3D11_SDK_VERSION,
		                                      &sd, &st.swap, &st.dev, &got, &st.ctx);
		if (st.hr == DXGI_ERROR_UNSUPPORTED)     // no GPU: software rasterizer
			st.hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
			                                      levels, 2, D3D11_SDK_VERSION,
			                                      &sd, &st.swap, &st.dev, &got, &st.ctx);
	} else {
		st.hr = D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
		                          levels, 2, D3D11_SDK_VERSION, &st.dev, &got, &st.ctx);
	}
	if (FAILED(st.hr)) {
		dx11_close(st);
		return false;
	}
	ui::dxgi_stay(st.swap, st.hwnd);
	if (st.swap)
		dx11_make_target(st);
	st.renderer = ImGui_ImplDX11_Init(st.dev, st.ctx);
	return st.renderer;
}

inline void dx11_frame(dx11_state &st, const std::function<void()> &ui, const float clear[4])
{
	if (st.swap && st.resize_w) {
		if (st.rtv) { st.rtv->Release(); st.rtv = nullptr; }
		st.swap->ResizeBuffers(0, st.resize_w, st.resize_h, DXGI_FORMAT_UNKNOWN, 0);
		st.resize_w = st.resize_h = 0;
		dx11_make_target(st);
	}
	ImGui_ImplDX11_NewFrame();
	ui();
	if (st.rtv) {
		st.ctx->OMSetRenderTargets(1, &st.rtv, nullptr);
		st.ctx->ClearRenderTargetView(st.rtv, clear);
	}
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	if (st.swap)
		st.swap->Present(0, 0);   // no wait: the 30 Hz timers decide the pace
}

// ---- Either one

// Opens the window's device and attaches it to the current ImGui context.
inline bool gpu_open(dx11_state &st, HWND hwnd)
{
	st.hwnd = hwnd;
	st.imgui = ImGui::GetCurrentContext();
	st.opened_at = GetTickCount64();
	return (hwnd && dx12_open(st)) || dx11_open(st);
}

// Before every frame: is there a device to draw with? When the one in use has
// been lost (a driver update, a GPU reset) or has given up, it is replaced with
// Direct3D 11. The waits between tries double and the tries run out, so a
// machine that cannot recover is not asked for ever; a device that has worked
// for a minute earns them back.
inline bool gpu_ready(dx11_state &st)
{
	if (!st.hwnd)
		return st.renderer;
	const ULONGLONG now = GetTickCount64();
	if (st.renderer) {
		const bool lost = st.use_dx12 ? st.d12_failed || dx12_device_removed(st)
		                              : FAILED(st.dev->GetDeviceRemovedReason());
		if (!lost)
			return true;
		if (st.opened_at && now - st.opened_at > 60000) {
			st.reopen_left = 8;
			st.reopen_wait = 1000;
			st.reopen_at = 0;
		}
		st.opened_at = 0;
	}
	if (st.reopen_left <= 0 || now < st.reopen_at)
		return false;
	--st.reopen_left;
	st.reopen_at = now + st.reopen_wait;
	st.reopen_wait *= 2;
	if (st.use_dx12) {
		if (!dx12_wait_idle(st, 100))
			return false;                    // still busy: freeing now could crash
		if (st.renderer)
			ImGui_ImplDX12_Shutdown();
		dx12_close(st);
	} else {
		if (st.renderer)
			ImGui_ImplDX11_Shutdown();
		dx11_close(st);
	}
	st.renderer = false;
	if (!dx11_open(st))
		return false;
	st.opened_at = GetTickCount64();
	return true;
}

// Applies a pending resize, runs ui() inside an ImGui frame, submits and
// presents. Headless leaves the caller-set target for readback.
inline void gpu_frame(dx11_state &st, int w, int h,
                      const std::function<void()> &ui, const float clear[4])
{
	ImGui::SetCurrentContext(st.imgui);
	if (!gpu_ready(st))
		return;
	const auto body = [&] {
		if (st.hwnd)
			ImGui_ImplWin32_NewFrame();
		else
			ImGui::GetIO().DisplaySize = ImVec2(float(w), float(h));
		ensure_cjk_ui_fonts(ImGui::GetIO().Fonts);
		ImGui::NewFrame();
		ui();
		ImGui::Render();
	};
	if (st.use_dx12)
		dx12_frame(st, w, h, body, clear);
	else
		dx11_frame(st, body, clear);
}

// Closes the ImGui context and everything under it. False when the GPU would
// not finish: then all of it is left as it is, st included, because freeing
// what the GPU may still be reading could crash.
inline bool gpu_close(dx11_state &st)
{
	if (st.use_dx12 && !dx12_wait_idle(st, 5000)) {
		st.d12_failed = true;
		return false;
	}
	if (st.imgui) {
		ImGui::SetCurrentContext(st.imgui);
		// 絵のテクスチャは panel が見ている。まだ panel があるうちに
		// 登録を消さないと、窓のあとで panel が残る場合に参照が残る。
		// GPU の側を片付けるのは Shutdown なので、登録を消すのはそのあと
		if (st.renderer) {
			if (st.use_dx12)
				ImGui_ImplDX12_Shutdown();
			else
				ImGui_ImplDX11_Shutdown();
		}
		if (ImGui::GetIO().BackendPlatformUserData)
			ImGui_ImplWin32_Shutdown();
		im::drop_user_textures();
		ImGui::DestroyContext(st.imgui);
	}
	dx12_close(st);
	dx11_close(st);
	st = dx11_state{};
	return true;
}

// A panel window for hwnd, or a headless one when hwnd is null (shot).
inline bool dx11_start(dx11_state &st, HWND hwnd)
{
	st = dx11_state{};
	new_context();
	st.fonts = panel_fonts();
	if (hwnd)
		ImGui_ImplWin32_Init(hwnd);
	if (gpu_open(st, hwnd))
		return true;
	gpu_close(st);
	return false;
}

inline void dx11_stop(dx11_state &st)
{
	gpu_close(st);
}

// The caller's paint goes into the background list.
inline void dx11_paint(dx11_state &st, int w, int h,
                       const std::function<void(ImDrawList *)> &paint)
{
	const float clear[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	gpu_frame(st, w, h, [&] { paint(ImGui::GetBackgroundDrawList()); }, clear);
}

#endif // defined(_WIN32)

#ifdef __OBJC__

// ---- Metal family: main view, plug-in view (.mm only) ----------------------
//
// Only metal_attach and metal_sync mention a platform view class. metal_paint,
// metal_stop, new_context and panel_fonts below take a layer or nothing at all,
// and are shared as they stand: they speak CAMetalLayer/MTL and no AppKit.

#if TARGET_OS_IPHONE

// iOS: the layer comes from +layerClass rather than being set afterwards.
// UIView honours the override (it has to - that is the documented way to get a
// Metal-backed view), so there is no setLayer/wantsLayer dance here.
inline CAMetalLayer *metal_attach(UIView *view, id<MTLDevice> __strong &dev,
                                  id<MTLCommandQueue> __strong &queue)
{
	dev = MTLCreateSystemDefaultDevice();
	if (!dev)
		return nil;
	queue = [dev newCommandQueue];
	CAMetalLayer *layer = (CAMetalLayer *)view.layer;
	if (![layer isKindOfClass:CAMetalLayer.class])
		return nil;
	layer.device = dev;
	layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
	layer.framebufferOnly = YES;
	return layer;
}

// UIKit has no window.backingScaleFactor, and a view's own contentScaleFactor
// is the same number: the backing store multiplier for this screen.
inline void metal_sync(CAMetalLayer *layer, UIView *view)
{
	if (!layer)
		return;
	const CGRect b = [view bounds];
	const CGFloat s = [view contentScaleFactor];
	layer.drawableSize = CGSizeMake(b.size.width * s, b.size.height * s);
}

#else // TARGET_OS_IPHONE

// macOS: the hosted layer (not +layerClass: AppKit's backing layer does not always
// honour the override) with its device and queue. Returns the layer, or nil.
inline CAMetalLayer *metal_attach(NSView *view, id<MTLDevice> __strong &dev,
                                  id<MTLCommandQueue> __strong &queue)
{
	dev = MTLCreateSystemDefaultDevice();
	if (!dev)
		return nil;
	queue = [dev newCommandQueue];
	CAMetalLayer *layer = [CAMetalLayer layer];
	layer.device = dev;
	layer.pixelFormat = MTLPixelFormatBGRA8Unorm;
	layer.framebufferOnly = YES;
	[view setLayer:layer];
	[view setWantsLayer:YES];
	return layer;
}

inline void metal_sync(CAMetalLayer *layer, NSView *view)
{
	if (!layer)
		return;
	const NSRect b = [view bounds];
	const CGFloat s = [view.window backingScaleFactor];
	layer.drawableSize = CGSizeMake(b.size.width * s, b.size.height * s);
}

#endif // TARGET_OS_IPHONE

// One frame at the view's size: the caller's paint into the background
// list, then submit + present. Quietly skips when no drawable is ready.
inline void metal_paint(ImGuiContext *ctx, CAMetalLayer *layer,
                        id<MTLCommandQueue> queue, float w, float h, float scale,
                        const std::function<void(ImDrawList *)> &paint)
{
	if (!ctx || !layer)
		return;
	ImGui::SetCurrentContext(ctx);
	ImGuiIO &io = ImGui::GetIO();
	io.DisplaySize = ImVec2(w, h);
	io.DisplayFramebufferScale = ImVec2(scale, scale);
	id<CAMetalDrawable> drawable = [layer nextDrawable];
	if (!drawable)
		return;
	MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
	pass.colorAttachments[0].texture = drawable.texture;
	pass.colorAttachments[0].loadAction = MTLLoadActionClear;
	pass.colorAttachments[0].clearColor = MTLClearColorMake(0, 0, 0, 1);
	pass.colorAttachments[0].storeAction = MTLStoreActionStore;
	ImGui_ImplMetal_NewFrame(pass);
	ensure_cjk_ui_fonts(ImGui::GetIO().Fonts);
	ImGui::NewFrame();
	paint(ImGui::GetBackgroundDrawList());
	ImGui::Render();
	id<MTLCommandBuffer> buf = [queue commandBuffer];
	id<MTLRenderCommandEncoder> enc = [buf renderCommandEncoderWithDescriptor:pass];
	ImGui_ImplMetal_RenderDrawData(ImGui::GetDrawData(), buf, enc);
	[enc endEncoding];
	[buf presentDrawable:drawable];
	[buf commit];
}

inline void metal_stop(ImGuiContext *&ctx)
{
	if (!ctx)
		return;
	ImGui::SetCurrentContext(ctx);
	ImGui_ImplMetal_Shutdown();
	im::drop_user_textures();      // the panel's textures, see dx11_stop
	ImGui::DestroyContext(ctx);
	ctx = nullptr;
}

#endif // defined(__OBJC__)

} // namespace imshell
} // namespace ui

#endif // S_MU2000_UI_IMGUI_SHELL_H
