// license:BSD-3-Clause
//
// Shared Dear ImGui plumbing for every window that paints the panel: the
// main windows (window_sdl.cpp / window_win.cpp / window_mac.mm), the
// plug-in windows (vst3/view_win.cpp / vst3/view_mac.mm) and the headless
// shot (ui/shot.h). Contexts and GPU targets stay per window (they cannot
// be shared); only the code is. The PC editor windows (ui/pc_window*)
// keep their independent contexts and windows, but use the same Metal renderer
// selection and frame-submission helpers on macOS.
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
#include <cstdint>
#include <cstdio>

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
#import <TargetConditionals.h>
#if !TARGET_OS_IPHONE
#import <AppKit/AppKit.h>
#endif
#import <Metal/Metal.h>
#import <QuartzCore/CAMetalLayer.h>
#endif
#include "backends/imgui_impl_metal.h"
#if defined(__OBJC__) && !TARGET_OS_IPHONE
#include "backends/imgui_impl_metal4.h"
#endif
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

// ---- Direct3D 11 family: main window, plug-in window, headless shot -------

struct dx11_state {
	ID3D11Device *dev = nullptr;
	ID3D11DeviceContext *ctx = nullptr;
	IDXGISwapChain *swap = nullptr;      // null for the headless shot
	ID3D11RenderTargetView *rtv = nullptr;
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
	bool d12_has_submitted_work = false, d12_failed = false;
	bool d12_first_frame_logged = false;
	bool d12_runtime_error_logged = false;
	UINT d12_frame_index = 0;   // matches the renderer backend's own two-slot ring
	UINT d12_rtv_step = 0, d12_srv_step = 0;
	bool d12_srv_used[128] = {};
	ImGuiContext *imgui = nullptr;
	im::fonts fonts{};
	int resize_w = 0, resize_h = 0;
};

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
inline void dx12_log_runtime_error(dx11_state &st, const char *operation, HRESULT hr)
{
	if (st.d12_runtime_error_logged)
		return;
	st.d12_runtime_error_logged = true;
	const HRESULT removed_reason = st.d12_dev ? st.d12_dev->GetDeviceRemovedReason() : S_OK;
	char message[320]{};
	std::snprintf(message, sizeof(message),
	              "[S-MU2000] Direct3D 12 runtime failure: %s (HRESULT=0x%08lX, DeviceRemovedReason=0x%08lX).\n",
	              operation, static_cast<unsigned long>(hr),
	              static_cast<unsigned long>(removed_reason));
	OutputDebugStringA(message);
}

// Wait for a known queue fence value without hanging the UI thread forever.
// A timeout is not success: callers must stop reusing GPU-owned resources.
inline bool dx12_wait_fence(dx11_state &st, UINT64 value)
{
	if (!st.d12_fence)
		return false;
	UINT64 completed = st.d12_fence->GetCompletedValue();
	if (completed == (~UINT64(0))) {
		st.d12_failed = true;
		return false;
	}
	if (completed >= value)
		return true;

	if (st.d12_fence_event &&
	    SUCCEEDED(st.d12_fence->SetEventOnCompletion(value, st.d12_fence_event))) {
		const DWORD result = WaitForSingleObject(st.d12_fence_event, 5000);
		if (result == WAIT_OBJECT_0) {
			completed = st.d12_fence->GetCompletedValue();
			if (completed == (~UINT64(0))) {
				st.d12_failed = true;
				return false;
			}
			return completed >= value;
		}
		if (result != WAIT_FAILED)
			return false;
	}

	// Event creation/registration/wait can fail independently. Poll for a
	// bounded interval; never infer completion from a failed wait operation.
	const ULONGLONG started = GetTickCount64();
	for (;;) {
		completed = st.d12_fence->GetCompletedValue();
		if (completed == (~UINT64(0))) {
			st.d12_failed = true;
			return false;
		}
		if (completed >= value)
			return true;
		if (dx12_device_removed(st)) {
			st.d12_failed = true;
			return false;
		}
		if (GetTickCount64() - started >= 5000)
			return false;
		Sleep(1);
	}
}

inline bool dx12_wait_idle(dx11_state &st)
{
	if (!st.d12_has_submitted_work)
		return true;
	if (!st.d12_queue || !st.d12_fence)
		return false;
	if (dx12_device_removed(st)) {
		st.d12_failed = true;
		return true; // Device removal ends execution; teardown is now safe.
	}

	const UINT64 v = ++st.d12_next_fence;
	if (FAILED(st.d12_queue->Signal(st.d12_fence, v))) {
		if (dx12_device_removed(st)) {
			st.d12_failed = true;
			return true;
		}
		return false;
	}
	if (!dx12_wait_fence(st, v)) {
		if (dx12_device_removed(st)) {
			st.d12_failed = true;
			return true;
		}
		return false;
	}
	st.d12_has_submitted_work = false;
	return true;
}
inline bool dx12_cleanup(dx11_state &st, bool wait_for_gpu = true)
{
	if (wait_for_gpu && !dx12_wait_idle(st))
		return false; // Keep every GPU-owned object alive if completion is unknown.
	dx12_release_targets(st);
	for (auto &p : st.d12_alloc) if (p) { p->Release(); p = nullptr; }
	if (st.d12_list) { st.d12_list->Release(); st.d12_list = nullptr; }
	if (st.d12_swap) { st.d12_swap->Release(); st.d12_swap = nullptr; }
	if (st.d12_rtv_heap) { st.d12_rtv_heap->Release(); st.d12_rtv_heap = nullptr; }
	if (st.d12_srv_heap) { st.d12_srv_heap->Release(); st.d12_srv_heap = nullptr; }
	if (st.d12_queue) { st.d12_queue->Release(); st.d12_queue = nullptr; }
	if (st.d12_fence) { st.d12_fence->Release(); st.d12_fence = nullptr; }
	if (st.d12_fence_event) { CloseHandle(st.d12_fence_event); st.d12_fence_event = nullptr; }
	if (st.d12_dev) { st.d12_dev->Release(); st.d12_dev = nullptr; }
	st.d12_next_fence = st.d12_fence_values[0] = st.d12_fence_values[1] = 0;
	st.d12_frame_index = 0;
	st.d12_rtv_step = st.d12_srv_step = 0;
	st.d12_has_submitted_work = st.d12_failed = false;
	st.d12_first_frame_logged = false;
	st.d12_runtime_error_logged = false;
	ZeroMemory(st.d12_srv_used, sizeof(st.d12_srv_used));
	st.use_dx12 = false;
	return true;
}
inline void dx12_srv_alloc(ImGui_ImplDX12_InitInfo *info, D3D12_CPU_DESCRIPTOR_HANDLE *cpu, D3D12_GPU_DESCRIPTOR_HANDLE *gpu)
{
	auto *st = static_cast<dx11_state *>(info->UserData);
	for (UINT i = 0; i < 128; ++i) if (!st->d12_srv_used[i]) {
		st->d12_srv_used[i] = true;
		*cpu = st->d12_srv_heap->GetCPUDescriptorHandleForHeapStart();
		*gpu = st->d12_srv_heap->GetGPUDescriptorHandleForHeapStart();
		cpu->ptr += SIZE_T(i) * st->d12_srv_step;
		gpu->ptr += UINT64(i) * st->d12_srv_step;
		return;
	}
	*cpu = {}; *gpu = {};
}
inline void dx12_srv_free(ImGui_ImplDX12_InitInfo *info, D3D12_CPU_DESCRIPTOR_HANDLE cpu, D3D12_GPU_DESCRIPTOR_HANDLE)
{
	auto *st = static_cast<dx11_state *>(info->UserData);
	const SIZE_T base = st->d12_srv_heap->GetCPUDescriptorHandleForHeapStart().ptr;
	if (st->d12_srv_step && cpu.ptr >= base) {
		const SIZE_T i = (cpu.ptr - base) / st->d12_srv_step;
		if (i < 128) st->d12_srv_used[i] = false;
	}
}
inline bool dx12_start(dx11_state &st, HWND hwnd, bool make_panel_fonts = true)
{
	// Keep these before every goto target: C++ forbids jumping over initialization.
	ImGui_ImplDX12_InitInfo info{};
	const char *failure_stage = "D3D12CreateDevice";
	HRESULT hr = E_FAIL;
	DWORD win32_error = ERROR_SUCCESS;
	if (!hwnd) return false;
	hr = D3D12CreateDevice(nullptr, D3D_FEATURE_LEVEL_11_0, IID_PPV_ARGS(&st.d12_dev));
	if (FAILED(hr)) goto fail;
	{
		D3D12_COMMAND_QUEUE_DESC q{}; q.Type = D3D12_COMMAND_LIST_TYPE_DIRECT;
		failure_stage = "ID3D12Device::CreateCommandQueue";
		hr = st.d12_dev->CreateCommandQueue(&q, IID_PPV_ARGS(&st.d12_queue));
		if (FAILED(hr)) goto fail;
	}
	{
		IDXGIFactory4 *factory = nullptr;
		failure_stage = "CreateDXGIFactory1";
		hr = CreateDXGIFactory1(IID_PPV_ARGS(&factory));
		if (FAILED(hr)) goto fail;
		DXGI_SWAP_CHAIN_DESC1 d{}; d.BufferCount = 2; d.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		d.BufferUsage = DXGI_USAGE_RENDER_TARGET_OUTPUT; d.SwapEffect = DXGI_SWAP_EFFECT_FLIP_DISCARD;
		d.SampleDesc.Count = 1;
		IDXGISwapChain1 *s1 = nullptr;
		failure_stage = "CreateSwapChainForHwnd/IDXGISwapChain1::QueryInterface";
		hr = factory->CreateSwapChainForHwnd(st.d12_queue, hwnd, &d, nullptr, nullptr, &s1);
		if (SUCCEEDED(hr)) hr = s1->QueryInterface(IID_PPV_ARGS(&st.d12_swap));
		if (s1) s1->Release();
		if (SUCCEEDED(hr)) factory->MakeWindowAssociation(hwnd, DXGI_MWA_NO_WINDOW_CHANGES | DXGI_MWA_NO_ALT_ENTER | DXGI_MWA_NO_PRINT_SCREEN);
		factory->Release();
		if (FAILED(hr)) goto fail;
	}
	{
		D3D12_DESCRIPTOR_HEAP_DESC d{}; d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_RTV; d.NumDescriptors = 2;
		failure_stage = "CreateDescriptorHeap(RTV)";
		hr = st.d12_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&st.d12_rtv_heap));
		if (FAILED(hr)) goto fail;
		d.Type = D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV; d.NumDescriptors = 128; d.Flags = D3D12_DESCRIPTOR_HEAP_FLAG_SHADER_VISIBLE;
		failure_stage = "CreateDescriptorHeap(SRV)";
		hr = st.d12_dev->CreateDescriptorHeap(&d, IID_PPV_ARGS(&st.d12_srv_heap));
		if (FAILED(hr)) goto fail;
		st.d12_rtv_step = st.d12_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_RTV);
		st.d12_srv_step = st.d12_dev->GetDescriptorHandleIncrementSize(D3D12_DESCRIPTOR_HEAP_TYPE_CBV_SRV_UAV);
	}
	failure_stage = "CreateCommandAllocator";
	for (auto &a : st.d12_alloc) {
		hr = st.d12_dev->CreateCommandAllocator(D3D12_COMMAND_LIST_TYPE_DIRECT, IID_PPV_ARGS(&a));
		if (FAILED(hr)) goto fail;
	}
	failure_stage = "CreateCommandList";
	hr = st.d12_dev->CreateCommandList(0, D3D12_COMMAND_LIST_TYPE_DIRECT, st.d12_alloc[0], nullptr, IID_PPV_ARGS(&st.d12_list));
	if (FAILED(hr)) goto fail;
	hr = st.d12_list->Close();
	if (FAILED(hr)) goto fail;
	failure_stage = "CreateFence";
	hr = st.d12_dev->CreateFence(0, D3D12_FENCE_FLAG_NONE, IID_PPV_ARGS(&st.d12_fence));
	if (FAILED(hr)) goto fail;
	failure_stage = "CreateEventW(fence)";
	st.d12_fence_event = CreateEventW(nullptr, FALSE, FALSE, nullptr);
	if (!st.d12_fence_event) { win32_error = GetLastError(); goto fail; }
	failure_stage = "GetBuffer/CreateRenderTargetView";
	hr = E_FAIL;
	if (!dx12_make_targets(st)) goto fail;
	for (const wchar_t *name : { L"dxgi.dll", L"d3d12.dll" }) { HMODULE pinned = nullptr; GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_PIN, name, &pinned); }
	st.imgui = new_context(); if (make_panel_fonts) st.fonts = panel_fonts();
	ImGui_ImplWin32_Init(hwnd);
	info.Device = st.d12_dev; info.CommandQueue = st.d12_queue;
	info.NumFramesInFlight = 2; info.RTVFormat = DXGI_FORMAT_R8G8B8A8_UNORM;
	info.UserData = &st; info.SrvDescriptorHeap = st.d12_srv_heap;
	info.SrvDescriptorAllocFn = dx12_srv_alloc; info.SrvDescriptorFreeFn = dx12_srv_free;
	failure_stage = "ImGui_ImplDX12_Init";
	if (!ImGui_ImplDX12_Init(&info)) {
		ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(st.imgui); st.imgui = nullptr; st.fonts = im::fonts{};
		hr = E_FAIL;
		goto fail;
	}
	st.use_dx12 = true;
	{
		wchar_t window_title[256]{};
		char window_name[768] = "Unknown";
		if (GetWindowTextW(hwnd, window_title, int(sizeof(window_title) / sizeof(window_title[0])))) {
			if (!WideCharToMultiByte(CP_UTF8, 0, window_title, -1, window_name,
			                        int(sizeof(window_name)), nullptr, nullptr))
				std::snprintf(window_name, sizeof(window_name), "Unknown");
		}
		char message[1024]{};
		std::snprintf(message, sizeof(message),
		              "[S-MU2000] Renderer: Direct3D 12 initialized successfully. Window=\"%s\" HWND=%p\n",
		              window_name, static_cast<void *>(hwnd));
		OutputDebugStringA(message);
	}
	return true;
fail:
	{
		char message[320]{};
		std::snprintf(message, sizeof(message),
		              "[S-MU2000] Direct3D 12 initialization failed at %s (HRESULT=0x%08lX, Win32Error=%lu); trying Direct3D 11.\n",
		              failure_stage, static_cast<unsigned long>(hr), static_cast<unsigned long>(win32_error));
		OutputDebugStringA(message);
	}
	if (st.imgui) {
		ImGui::SetCurrentContext(st.imgui);
		if (ImGui::GetIO().BackendRendererUserData) ImGui_ImplDX12_Shutdown();
		ImGui::DestroyContext(st.imgui); st.imgui = nullptr;
	}
	dx12_cleanup(st, false); return false;
}
inline void dx12_paint(dx11_state &st, int w, int h, const std::function<void(ImDrawList *)> &paint)
{
	if (st.d12_failed) return;
	if (st.resize_w > 0 && st.resize_h > 0) {
		if (!dx12_wait_idle(st)) { st.d12_failed = true; return; }
		if (st.d12_failed) return;
		dx12_release_targets(st);
		const HRESULT resize_hr = st.d12_swap->ResizeBuffers(0, UINT(st.resize_w), UINT(st.resize_h), DXGI_FORMAT_UNKNOWN, 0);
		if (FAILED(resize_hr)) {
			dx12_log_runtime_error(st, "IDXGISwapChain3::ResizeBuffers", resize_hr);
			return; // Keep the pending size and retry; never render through released targets.
		}
		if (!dx12_make_targets(st))
			return;
		st.resize_w = st.resize_h = 0;
	}
	const UINT i = st.d12_swap->GetCurrentBackBufferIndex();
	if (!st.d12_targets[i]) return;
	const UINT slot = st.d12_frame_index % 2;
	if (!dx12_wait_fence(st, st.d12_fence_values[slot])) {
		dx12_log_runtime_error(st, "ID3D12Fence frame-slot wait (timeout/device removal)", E_FAIL);
		st.d12_failed = true;
		return;
	}
	ID3D12CommandAllocator *a = st.d12_alloc[slot];
	HRESULT hr = a->Reset();
	if (FAILED(hr)) { dx12_log_runtime_error(st, "ID3D12CommandAllocator::Reset", hr); return; }
	hr = st.d12_list->Reset(a, nullptr);
	if (FAILED(hr)) { dx12_log_runtime_error(st, "ID3D12GraphicsCommandList::Reset", hr); return; }
	D3D12_RESOURCE_BARRIER b{}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	b.Transition.pResource = st.d12_targets[i]; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT; b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	st.d12_list->ResourceBarrier(1, &b);
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = st.d12_rtv_heap->GetCPUDescriptorHandleForHeapStart(); rtv.ptr += SIZE_T(i) * st.d12_rtv_step;
	st.d12_list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
	const float clear[4] = {0,0,0,1}; st.d12_list->ClearRenderTargetView(rtv, clear, 0, nullptr);
	D3D12_VIEWPORT vp{0,0,float(w),float(h),0,1}; D3D12_RECT rc{0,0,w,h};
	st.d12_list->RSSetViewports(1,&vp); st.d12_list->RSSetScissorRects(1,&rc);
	ID3D12DescriptorHeap *heaps[] = {st.d12_srv_heap}; st.d12_list->SetDescriptorHeaps(1,heaps);
	ImGui_ImplDX12_NewFrame(); ImGui_ImplWin32_NewFrame(); ensure_cjk_ui_fonts(ImGui::GetIO().Fonts);
	ImGui::NewFrame(); paint(ImGui::GetBackgroundDrawList()); ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), st.d12_list);
	++st.d12_frame_index;  // advance with the backend, even if command-list close later fails
	b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET; b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	st.d12_list->ResourceBarrier(1,&b);
	hr = st.d12_list->Close();
	if (FAILED(hr)) { dx12_log_runtime_error(st, "ID3D12GraphicsCommandList::Close", hr); return; }
	ID3D12CommandList *lists[] = {st.d12_list};
	st.d12_queue->ExecuteCommandLists(1, lists);
	st.d12_has_submitted_work = true;
	if (!st.d12_first_frame_logged) {
		OutputDebugStringA("[S-MU2000] Direct3D 12: first ImGui frame submitted to the GPU.\n");
		st.d12_first_frame_logged = true;
	}
	const HRESULT present_hr = st.d12_swap->Present(0, 0);
	if (FAILED(present_hr)) dx12_log_runtime_error(st, "IDXGISwapChain3::Present", present_hr);
	const UINT64 v = ++st.d12_next_fence;
	hr = st.d12_queue->Signal(st.d12_fence, v);
	if (SUCCEEDED(hr)) {
		st.d12_fence_values[slot] = v;
	} else {
		dx12_log_runtime_error(st, "ID3D12CommandQueue::Signal", hr);
		// The command list was submitted. Only reuse the slot if a later fence
		// proves that all queued work has completed.
		if (!dx12_wait_idle(st)) {
			st.d12_failed = true;
			return;
		}
		if (st.d12_failed) return;
		st.d12_fence_values[slot] = st.d12_next_fence;
	}
	if (FAILED(present_hr))
		st.d12_failed = true;
}

// Paint a normal ImGui widget frame into the same DX12 swap chain. Unlike
// dx12_paint(), this calls a widget callback rather than painting the background
// draw list; the PC editors use this while keeping their own context and fonts.
inline void dx12_paint_ui(dx11_state &st, int w, int h,
                          const std::function<void()> &paint,
                          const float clear[4] = nullptr)
{
	if (!st.use_dx12 || !st.imgui || st.d12_failed)
		return;
	if (st.resize_w > 0 && st.resize_h > 0) {
		if (!dx12_wait_idle(st)) { st.d12_failed = true; return; }
		if (st.d12_failed) return;
		dx12_release_targets(st);
		const HRESULT resize_hr = st.d12_swap->ResizeBuffers(0, UINT(st.resize_w), UINT(st.resize_h), DXGI_FORMAT_UNKNOWN, 0);
		if (FAILED(resize_hr)) {
			dx12_log_runtime_error(st, "IDXGISwapChain3::ResizeBuffers", resize_hr);
			return;
		}
		if (!dx12_make_targets(st))
			return;
		st.resize_w = st.resize_h = 0;
	}
	const UINT i = st.d12_swap->GetCurrentBackBufferIndex();
	if (!st.d12_targets[i]) return;
	const UINT slot = st.d12_frame_index % 2;
	if (!dx12_wait_fence(st, st.d12_fence_values[slot])) {
		dx12_log_runtime_error(st, "ID3D12Fence frame-slot wait (timeout/device removal)", E_FAIL);
		st.d12_failed = true;
		return;
	}
	ID3D12CommandAllocator *a = st.d12_alloc[slot];
	HRESULT hr = a->Reset();
	if (FAILED(hr)) { dx12_log_runtime_error(st, "ID3D12CommandAllocator::Reset", hr); return; }
	hr = st.d12_list->Reset(a, nullptr);
	if (FAILED(hr)) { dx12_log_runtime_error(st, "ID3D12GraphicsCommandList::Reset", hr); return; }
	D3D12_RESOURCE_BARRIER b{}; b.Type = D3D12_RESOURCE_BARRIER_TYPE_TRANSITION;
	b.Transition.pResource = st.d12_targets[i]; b.Transition.Subresource = D3D12_RESOURCE_BARRIER_ALL_SUBRESOURCES;
	b.Transition.StateBefore = D3D12_RESOURCE_STATE_PRESENT; b.Transition.StateAfter = D3D12_RESOURCE_STATE_RENDER_TARGET;
	st.d12_list->ResourceBarrier(1, &b);
	D3D12_CPU_DESCRIPTOR_HANDLE rtv = st.d12_rtv_heap->GetCPUDescriptorHandleForHeapStart(); rtv.ptr += SIZE_T(i) * st.d12_rtv_step;
	st.d12_list->OMSetRenderTargets(1, &rtv, FALSE, nullptr);
	const float fallback_clear[4] = {0,0,0,1};
	st.d12_list->ClearRenderTargetView(rtv, clear ? clear : fallback_clear, 0, nullptr);
	D3D12_VIEWPORT vp{0,0,float(w),float(h),0,1}; D3D12_RECT rc{0,0,w,h};
	st.d12_list->RSSetViewports(1,&vp); st.d12_list->RSSetScissorRects(1,&rc);
	ID3D12DescriptorHeap *heaps[] = {st.d12_srv_heap}; st.d12_list->SetDescriptorHeaps(1,heaps);
	ImGui_ImplDX12_NewFrame(); ImGui_ImplWin32_NewFrame();
	ensure_cjk_ui_fonts(ImGui::GetIO().Fonts);
	ImGui::NewFrame(); paint(); ImGui::Render();
	ImGui_ImplDX12_RenderDrawData(ImGui::GetDrawData(), st.d12_list);
	++st.d12_frame_index;  // advance with the backend, even if command-list close later fails
	b.Transition.StateBefore = D3D12_RESOURCE_STATE_RENDER_TARGET; b.Transition.StateAfter = D3D12_RESOURCE_STATE_PRESENT;
	st.d12_list->ResourceBarrier(1,&b);
	hr = st.d12_list->Close();
	if (FAILED(hr)) { dx12_log_runtime_error(st, "ID3D12GraphicsCommandList::Close", hr); return; }
	ID3D12CommandList *lists[] = {st.d12_list};
	st.d12_queue->ExecuteCommandLists(1, lists);
	st.d12_has_submitted_work = true;
	const HRESULT present_hr = st.d12_swap->Present(0, 0);
	if (FAILED(present_hr)) dx12_log_runtime_error(st, "IDXGISwapChain3::Present", present_hr);
	const UINT64 v = ++st.d12_next_fence;
	hr = st.d12_queue->Signal(st.d12_fence, v);
	if (SUCCEEDED(hr)) {
		st.d12_fence_values[slot] = v;
	} else {
		dx12_log_runtime_error(st, "ID3D12CommandQueue::Signal", hr);
		// The command list was submitted. Only reuse the slot if a later fence
		// proves that all queued work has completed.
		if (!dx12_wait_idle(st)) {
			st.d12_failed = true;
			return;
		}
		if (st.d12_failed) return;
		st.d12_fence_values[slot] = st.d12_next_fence;
	}
	if (FAILED(present_hr))
		st.d12_failed = true;
}

// A windowed device for hwnd, or a WARP device when hwnd is null (shot).
// The shot sets its own target; windows get theirs from the swap chain.
inline bool dx11_start(dx11_state &st, HWND hwnd)
{
	if (dx12_start(st, hwnd)) return true;

	if (hwnd) {
		DXGI_SWAP_CHAIN_DESC sd{};
		sd.BufferCount       = 2;
		sd.BufferDesc.Format = DXGI_FORMAT_R8G8B8A8_UNORM;
		sd.BufferUsage       = DXGI_USAGE_RENDER_TARGET_OUTPUT;
		sd.OutputWindow      = hwnd;
		sd.SampleDesc.Count  = 1;
		sd.Windowed          = TRUE;
		sd.SwapEffect        = DXGI_SWAP_EFFECT_DISCARD;
		const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
		D3D_FEATURE_LEVEL got;
		HRESULT hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_HARDWARE, nullptr, 0,
		                                           levels, 2, D3D11_SDK_VERSION,
		                                           &sd, &st.swap, &st.dev, &got, &st.ctx);
		if (hr == DXGI_ERROR_UNSUPPORTED)    // no GPU: software rasterizer
			hr = D3D11CreateDeviceAndSwapChain(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
			                                   levels, 2, D3D11_SDK_VERSION,
			                                   &sd, &st.swap, &st.dev, &got, &st.ctx);
		if (FAILED(hr))
			return false;
		ID3D11Texture2D *back = nullptr;
		if (SUCCEEDED(st.swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&back))) {
			st.dev->CreateRenderTargetView(back, nullptr, &st.rtv);
			back->Release();
		}
	} else {
		const D3D_FEATURE_LEVEL levels[] = { D3D_FEATURE_LEVEL_11_0, D3D_FEATURE_LEVEL_10_0 };
		D3D_FEATURE_LEVEL got;
		if (FAILED(D3D11CreateDevice(nullptr, D3D_DRIVER_TYPE_WARP, nullptr, 0,
		                             levels, 2, D3D11_SDK_VERSION, &st.dev, &got, &st.ctx)))
			return false;
	}

	ui::dxgi_stay(st.swap, hwnd);
	OutputDebugStringA("[S-MU2000] Renderer: Direct3D 11 initialized (DX12 fallback or headless path).\n");
	st.imgui = new_context();
	st.fonts = panel_fonts();
	if (hwnd)
		ImGui_ImplWin32_Init(hwnd);
	ImGui_ImplDX11_Init(st.dev, st.ctx);
	return true;
}

inline void dx11_stop(dx11_state &st)
{
	if (st.use_dx12) {
		// If the GPU cannot prove completion, leave its objects and ImGui
		// context intact rather than freeing memory still potentially in use.
		if (!dx12_wait_idle(st)) {
			st.d12_failed = true;
			return;
		}
		if (st.imgui) {
			ImGui::SetCurrentContext(st.imgui);
			im::drop_user_textures();
			ImGui_ImplDX12_Shutdown(); ImGui_ImplWin32_Shutdown(); ImGui::DestroyContext(st.imgui); st.imgui = nullptr;
		}
		dx12_cleanup(st, false); st.fonts = im::fonts{}; return;
	}
	if (st.imgui) {
		ImGui::SetCurrentContext(st.imgui);
		// 絵のテクスチャは panel が見ている。まだ panel があるうちに
		// 登録を消さないと、窓のあとで panel が残る場合に参照が残る
		im::drop_user_textures();
		ImGui_ImplDX11_Shutdown();
		if (st.swap)
			ImGui_ImplWin32_Shutdown();
		ImGui::DestroyContext(st.imgui);
		st.imgui = nullptr;
	}
	if (st.rtv) { st.rtv->Release(); st.rtv = nullptr; }
	if (st.swap) { st.swap->Release(); st.swap = nullptr; }
	if (st.ctx) { st.ctx->Release(); st.ctx = nullptr; }
	if (st.dev) { st.dev->Release(); st.dev = nullptr; }
	st.fonts = im::fonts{};
}

// Applies a pending resize, paints the caller's callback into the
// background list, submits. Presents windowed; headless leaves the
// caller-set target for readback.
inline void dx11_paint(dx11_state &st, int w, int h,
                       const std::function<void(ImDrawList *)> &paint)
{
	if (st.use_dx12) { ImGui::SetCurrentContext(st.imgui); dx12_paint(st, w, h, paint); return; }
	ImGui::SetCurrentContext(st.imgui);
	if (st.swap && st.resize_w) {
		if (st.rtv) { st.rtv->Release(); st.rtv = nullptr; }
		st.swap->ResizeBuffers(0, st.resize_w, st.resize_h, DXGI_FORMAT_UNKNOWN, 0);
		st.resize_w = st.resize_h = 0;
		ID3D11Texture2D *back = nullptr;
		if (SUCCEEDED(st.swap->GetBuffer(0, __uuidof(ID3D11Texture2D), (void **)&back))) {
			st.dev->CreateRenderTargetView(back, nullptr, &st.rtv);
			back->Release();
		}
	}
	ImGui_ImplDX11_NewFrame();
	if (st.swap)
		ImGui_ImplWin32_NewFrame();
	else
		ImGui::GetIO().DisplaySize = ImVec2(float(w), float(h));
	ensure_cjk_ui_fonts(ImGui::GetIO().Fonts);
	ImGui::NewFrame();
	paint(ImGui::GetBackgroundDrawList());
	ImGui::Render();
	const float clear[4] = { 0.0f, 0.0f, 0.0f, 1.0f };
	st.ctx->OMSetRenderTargets(1, &st.rtv, nullptr);
	st.ctx->ClearRenderTargetView(st.rtv, clear);
	ImGui_ImplDX11_RenderDrawData(ImGui::GetDrawData());
	if (st.swap)
		st.swap->Present(0, 0);   // no wait: the 30 Hz timers decide the pace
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

// Per-window Metal 4 state. Each ImGui context owns its queue, allocator ring,
// event and frame counter; this prevents independent windows from reusing GPU
// command memory while another window is still executing.
#if TARGET_OS_IPHONE
// iOS deliberately stays on the established Metal backend.
struct metal4_state {};
#else
struct metal4_state {
	static constexpr int frames_in_flight = 2;
	id<MTL4CommandQueue> queue = nil;
	id<MTL4CommandAllocator> allocators[frames_in_flight] = { nil, nil };
	id<MTLSharedEvent> frame_event = nil;
	uint64_t frame_number = 0;
	bool active = false;
};
#endif

#if !TARGET_OS_IPHONE
// If a shared-event wait fails during teardown, keep the GPU-owned objects
// alive until process exit rather than freeing allocators that may still be in use.
inline void metal4_retain_abandoned_resources(metal4_state &state)
{
	static NSMutableArray *retained_resources = [NSMutableArray array];
	if (state.queue) [retained_resources addObject:state.queue];
	if (state.allocators[0]) [retained_resources addObject:state.allocators[0]];
	if (state.allocators[1]) [retained_resources addObject:state.allocators[1]];
	if (state.frame_event) [retained_resources addObject:state.frame_event];
}
#endif

// Select Metal 4 only on macOS 26+ and GPUs advertising Metal 4. Keep the
// legacy Metal queue alive as the fallback if any Metal 4 resource fails.
inline bool metal_renderer_init(ImGuiContext *ctx, id<MTLDevice> device,
                                metal4_state &state)
{
	if (!ctx || !device)
		return false;
#if !TARGET_OS_IPHONE
	if (@available(macOS 26.0, *)) {
		if ([device supportsFamily:MTLGPUFamilyMetal4]) {
			state.queue = [device newMTL4CommandQueue];
			state.allocators[0] = [device newCommandAllocator];
			state.allocators[1] = [device newCommandAllocator];
			state.frame_event = [device newSharedEvent];
			if (state.queue && state.allocators[0] && state.allocators[1] && state.frame_event) {
				ImGui::SetCurrentContext(ctx);
				if (ImGui_ImplMetal4_Init(device, state.queue, metal4_state::frames_in_flight)) {
					// Init() creates backend state only; allocate its GPU objects now so
					// allocation failures can still select the legacy Metal backend.
					if (ImGui_ImplMetal4_CreateDeviceObjects(device)) {
						// The view uses BGRA8Unorm single-sample render targets. Compile
						// the pipeline now as well, before committing to Metal 4.
						MTLTextureDescriptor *descriptor =
							[MTLTextureDescriptor texture2DDescriptorWithPixelFormat:MTLPixelFormatBGRA8Unorm
																												 width:1 height:1 mipmapped:NO];
						descriptor.usage = MTLTextureUsageRenderTarget;
						descriptor.storageMode = MTLStorageModePrivate;
						id<MTLTexture> target = [device newTextureWithDescriptor:descriptor];
						if (target && ImGui_ImplMetal4_CreateRenderPipelineState(target)) {
							state.active = true;
							return true;
						}
					}
					ImGui_ImplMetal4_Shutdown();
				}
			}
			state.queue = nil;
			state.allocators[0] = nil;
			state.allocators[1] = nil;
			state.frame_event = nil;
		}
	}
#else
	(void)state;
#endif
	return false;
}

// One frame at the view's size. Metal 4 uses a per-window allocator ring and a
// shared event so an allocator is reset only after its previous GPU work ends.
inline void metal_paint(ImGuiContext *ctx, CAMetalLayer *layer,
                        id<MTLCommandQueue> queue, metal4_state *metal4,
                        float w, float h, float scale,
                        const std::function<void(ImDrawList *)> &paint,
                        MTLClearColor clear = MTLClearColorMake(0, 0, 0, 1))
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

#if !TARGET_OS_IPHONE
	if (metal4 && metal4->active) {
		if (@available(macOS 26.0, *)) {
		const uint64_t frame = metal4->frame_number;
		const int slot = int(frame % metal4_state::frames_in_flight);
		if (frame >= metal4_state::frames_in_flight &&
		    ![metal4->frame_event waitUntilSignaledValue:frame - metal4_state::frames_in_flight + 1
		                                       timeoutMS:10])
			return;

		[metal4->allocators[slot] reset];
		id<MTL4CommandBuffer> buf = [metal4->queue.device newCommandBuffer];
		if (!buf)
			return;
		[buf beginCommandBufferWithAllocator:metal4->allocators[slot]];

		MTL4RenderPassDescriptor *pass = [[MTL4RenderPassDescriptor alloc] init];
		pass.colorAttachments[0].texture = drawable.texture;
		pass.colorAttachments[0].loadAction = MTLLoadActionClear;
		pass.colorAttachments[0].clearColor = clear;
		pass.colorAttachments[0].storeAction = MTLStoreActionStore;

		ImGui_ImplMetal4_NewFrame(pass, slot);
		ensure_cjk_ui_fonts(ImGui::GetIO().Fonts);
		ImGui::NewFrame();
		paint(ImGui::GetBackgroundDrawList());
		ImGui::Render();

		id<MTL4RenderCommandEncoder> enc = [buf renderCommandEncoderWithDescriptor:pass];
		if (!enc) {
			[buf endCommandBuffer];
			return;
		}
		ImGui_ImplMetal4_RenderDrawData(ImGui::GetDrawData(), buf, enc);
		[enc endEncoding];
		[buf endCommandBuffer];

		[metal4->queue waitForDrawable:drawable];
		[metal4->queue commit:&buf count:1];
		[metal4->queue signalEvent:metal4->frame_event value:frame + 1];
		[metal4->queue signalDrawable:drawable];
		[drawable present];
		metal4->frame_number = frame + 1;
		return;
		}
		return;
	}
#else
	(void)metal4;
#endif

	MTLRenderPassDescriptor *pass = [MTLRenderPassDescriptor renderPassDescriptor];
	pass.colorAttachments[0].texture = drawable.texture;
	pass.colorAttachments[0].loadAction = MTLLoadActionClear;
	pass.colorAttachments[0].clearColor = clear;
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

inline void metal_stop(ImGuiContext *&ctx, metal4_state *metal4 = nullptr)
{
	if (!ctx)
		return;
	ImGui::SetCurrentContext(ctx);
#if !TARGET_OS_IPHONE
	if (metal4 && metal4->active) {
		if (@available(macOS 26.0, *)) {
			// Textures and backend buffers may still be referenced by the GPU.
			// Do not tear them down unless the last submitted frame has completed.
			if (metal4->frame_number &&
			    ![metal4->frame_event waitUntilSignaledValue:metal4->frame_number timeoutMS:5000]) {
				// A timeout is not proof that the GPU is idle. Retain every Metal 4
				// object and intentionally abandon this context until process exit.
				metal4_retain_abandoned_resources(*metal4);
				metal4->active = false;
				metal4->queue = nil;
				metal4->allocators[0] = nil;
				metal4->allocators[1] = nil;
				metal4->frame_event = nil;
				ctx = nullptr;
				return;
			}
			im::drop_user_textures();
			ImGui_ImplMetal4_Shutdown();
		}
		metal4->active = false;
		metal4->queue = nil;
		metal4->allocators[0] = nil;
		metal4->allocators[1] = nil;
		metal4->frame_event = nil;
	} else {
		im::drop_user_textures();
		ImGui_ImplMetal_Shutdown();
	}
#else
	(void)metal4;
	im::drop_user_textures();
	ImGui_ImplMetal_Shutdown();
#endif
	ImGui::DestroyContext(ctx);
	ctx = nullptr;
}

#endif // defined(__OBJC__)

} // namespace imshell
} // namespace ui

#endif // S_MU2000_UI_IMGUI_SHELL_H
