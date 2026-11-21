#include "vulkan_context_windows_nt.h"

#include "servers/rendering/renderer_rd/renderer_compositor_rd.h"
#include "servers/rendering/rendering_device.h"

#include "platform/windows/rendering_context_driver_vulkan_windows.h"

using namespace DisplayServerEnums;

Error VulkanContextWindowsNT::initialize(HWND p_window, const Size2i &p_size, VSyncMode p_vsync) {
	ERR_FAIL_COND_V(_context, ERR_ALREADY_IN_USE);
	_context = memnew(RenderingContextDriverVulkanWindows);
	Error error = _context->initialize();
	if (error != OK) {
		return error;
	}

	RenderingContextDriverVulkanWindows::WindowPlatformData data;
	data.window = p_window;
	data.instance = GetModuleHandleW(nullptr);
	error = _context->window_create(MAIN_WINDOW_ID, &data);
	if (error != OK) {
		return error;
	}
	_window_created = true;
	resize(p_size);
	set_vsync_mode(p_vsync);

	_device = memnew(RenderingDevice);
	error = _device->initialize(_context, MAIN_WINDOW_ID);
	if (error != OK) {
		return error;
	}
	error = _device->screen_create(MAIN_WINDOW_ID);
	if (error != OK) {
		return error;
	}
	_screen_created = true;
	RendererCompositorRD::make_current();
	return OK;
}

void VulkanContextWindowsNT::resize(const Size2i &p_size) {
	if (_window_created && _size != p_size) {
		_context->window_set_size(MAIN_WINDOW_ID, MAX(0, p_size.x), MAX(0, p_size.y));
		_size = p_size;
	}
}

void VulkanContextWindowsNT::set_vsync_mode(VSyncMode p_mode) {
	if (_window_created) {
		_context->window_set_vsync_mode(MAIN_WINDOW_ID, p_mode);
	}
}

VSyncMode VulkanContextWindowsNT::get_vsync_mode() const {
	return _window_created ? _context->window_get_vsync_mode(MAIN_WINDOW_ID) : VSYNC_ENABLED;
}

VulkanContextWindowsNT::~VulkanContextWindowsNT() {
	if (_device != nullptr) {
		// RenderingServer has stopped its render worker before DisplayServer is
		// destroyed. Reclaim ownership for screen and device cleanup here.
		_device->make_current();
		if (_screen_created) {
			_device->screen_free(MAIN_WINDOW_ID);
		}
		memdelete(_device);
	}
	if (_context != nullptr) {
		if (_window_created) {
			_context->window_destroy(MAIN_WINDOW_ID);
		}
		memdelete(_context);
	}
}
