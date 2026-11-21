#include "drivers/d3d7/graphics_device_d3d7.h"

bool FixedFunctionGraphicsDeviceD3D7::prefers_direct_window_rendering() const {
	if (_window == nullptr || !_capabilities.max_texture_width || !_capabilities.max_texture_height) {
		return false;
	}
	const Size2i screen = D3D7ResolutionPolicy::get_screen_size(_window);
	RECT client = {};
	GetClientRect(_window, &client);
	// Include the actual window for windows spanning more than one monitor.
	return MAX(screen.x, MAX(int(client.right), int(_requested_width))) > int(_capabilities.max_texture_width) ||
			MAX(screen.y, MAX(int(client.bottom), int(_requested_height))) > int(_capabilities.max_texture_height);
}

Error FixedFunctionGraphicsDeviceD3D7::set_window_viewport(const Rect2i &p_rect) {
	const Error error = _check_thread();
	if (error != OK) {
		return error;
	}
	if (_frame_active || p_rect.position.x < 0 || p_rect.position.y < 0 || p_rect.size.x <= 0 || p_rect.size.y <= 0 ||
			int64_t(p_rect.position.x) + p_rect.size.x > _width || int64_t(p_rect.position.y) + p_rect.size.y > _height) {
		return ERR_UNAVAILABLE;
	}
	if (_window_viewport != p_rect) {
		_window_viewport = p_rect;
		_native_window_viewport = D3D7ResolutionPolicy::get_native_clip(p_rect, Size2i(_width, _height), _native_size);
	}
	_window_viewport_pending = true;
	return (_native_window_viewport.size.x > 0 && _native_window_viewport.size.y > 0) ? OK : ERR_SKIP;
}

Rect2i FixedFunctionGraphicsDeviceD3D7::_get_native_target_viewport() const {
	return _render_target.is_valid() ? Rect2i(Point2i(), _get_native_target_size()) : _native_window_viewport;
}
