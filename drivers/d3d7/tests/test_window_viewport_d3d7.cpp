#include "drivers/d3d7/tests/test_graphics_device_d3d7.h"

#include "drivers/d3d7/graphics_device_d3d7.h"

#include <stdio.h>

#define CHECK(m_condition)                                                    \
	do {                                                                      \
		if (!(m_condition)) {                                                 \
			printf("Direct window FAIL at %d: %s\n", __LINE__, #m_condition); \
			return false;                                                     \
		}                                                                     \
	} while (false)

bool TestFixedFunctionGraphicsDeviceD3D7::_test_direct_window(const HWND p_window, const bool p_force_rgb) {
	FixedFunctionGraphicsDeviceD3D7 device(D3D7ResolutionPolicy::D3D7_OVERSIZE_RESTRICTED, p_force_rgb);
	CHECK(device.initialize(p_window, 1280, 720, false) == OK);
	CHECK(device.get_capabilities().render_direct_to_screen);
	CHECK(device.get_native_window_size() == Size2i(1280, 720));
	device._capabilities.max_texture_width = device._capabilities.max_texture_height = 1024;
	CHECK(device.prefers_direct_window_rendering());
	CHECK(device.set_window_viewport(Rect2i(0, 0, 1280, 720)) == OK);
	CameraMatrix projection;
	projection.set_orthogonal(0, 1280, 720, 0, -1, 1);
	const FixedFunctionVertex line[] = {
		{ 1100, 100, 0, 0xffff0000, 0, 0 }, { 1101, 100, 0, 0xffff0000, 0, 0 }, { 1101, 160, 0, 0xffff0000, 0, 0 },
		{ 1100, 100, 0, 0xffff0000, 0, 0 }, { 1101, 160, 0, 0xffff0000, 0, 0 }, { 1100, 160, 0, 0xffff0000, 0, 0 }
	};
	CHECK(device.begin_frame(0xff000000) == OK);
	CHECK(device.draw_triangles(line, 6, projection) == OK);
	CHECK(device.end_frame(false) == OK);
	std::vector<uint32_t> pixels(1280 * 720);
	CHECK(device.read_frame(pixels.data(), pixels.size()) == OK);
	CHECK(pixels[110 * 1280 + 1100] == 0xffff0000);
	CHECK(pixels[110 * 1280 + 1099] == 0xff000000 && pixels[110 * 1280 + 1101] == 0xff000000);
	// A smaller offscreen viewport must remain usable between direct window passes.
	RID target;
	CHECK(device.texture_create_render_target(32, 16, target) == OK);
	CHECK(device.begin_frame(0xff0000ff, target) == OK && device.end_frame(false) == OK);
	const FixedFunctionVertex quad[] = {
		{ 1150, 180, 0, 0xffffffff, 0, 0 }, { 1182, 180, 0, 0xffffffff, 1, 0 }, { 1182, 196, 0, 0xffffffff, 1, 1 },
		{ 1150, 180, 0, 0xffffffff, 0, 0 }, { 1182, 196, 0, 0xffffffff, 1, 1 }, { 1150, 196, 0, 0xffffffff, 0, 1 }
	};
	CHECK(device.set_window_viewport(Rect2i(0, 0, 1280, 720)) == OK);
	CHECK(device.begin_frame(0, RID(), false) == OK);
	CHECK(device.draw_triangles(quad, 6, projection, target) == OK);
	CHECK(device.end_frame(false) == OK);
	CHECK(device.read_frame(pixels.data(), pixels.size()) == OK);
	CHECK(pixels[110 * 1280 + 1100] == 0xffff0000);
	const uint32_t blue = pixels[185 * 1280 + 1160];
	CHECK((blue & 255) >= 247 && (blue & 0xffff00) == 0);
	// Offset direct viewports use local coordinates, with a clean letterbox outside.
	CHECK(device.set_window_viewport(Rect2i(100, 120, 400, 300)) == OK);
	CHECK(device.begin_frame(0xff00ff00) == OK && device.end_frame(false) == OK);
	CHECK(device.read_frame(pixels.data(), pixels.size()) == OK);
	CHECK(pixels[121 * 1280 + 101] == 0xff00ff00 && pixels[119 * 1280 + 101] == 0xff000000);
	const FixedFunctionVertex local_quad[] = {
		{ 10, 10, 0, 0xffff0000, 0, 0 }, { 12, 10, 0, 0xffff0000, 1, 0 }, { 12, 12, 0, 0xffff0000, 1, 1 },
		{ 10, 10, 0, 0xffff0000, 0, 0 }, { 12, 12, 0, 0xffff0000, 1, 1 }, { 10, 12, 0, 0xffff0000, 0, 1 }
	};
	CHECK(device.set_window_viewport(Rect2i(100, 120, 400, 300)) == OK);
	CHECK(device.begin_frame(0xff000000) == OK && device.draw_canvas_triangles(local_quad, 6, RID(), FixedFunctionGraphicsDevice::FFDrawParameters()) == OK);
	CHECK(device.end_frame(false) == OK && device.read_frame(pixels.data(), pixels.size()) == OK);
	CHECK(pixels[130 * 1280 + 110] == 0xffff0000 && pixels[130 * 1280 + 109] == 0xff000000);
	// An ordinary window pass restores its full extent after a direct subrectangle.
	CHECK(device.begin_frame(0xff0000ff) == OK && device.end_frame(false) == OK);
	CHECK(device.get_target_width() == 1280 && device.get_target_height() == 720);
	CHECK(device.read_frame(pixels.data(), pixels.size()) == OK && pixels.back() == 0xff0000ff);
	CHECK(device.resize(2048, 128) == OK && device.prepare_resources() == OK);
	CHECK(device.get_native_window_size() == Size2i(2048, 128));
	CHECK(device.resize(4096, 256) == OK && device.prepare_resources() == OK);
	CHECK(device.get_native_window_size() == Size2i(2048, 128));
	// Oversized windows retain proportional Stretch mapping in the canvas path.
	CHECK(device.begin_frame(0xff000000) == OK && device.draw_canvas_triangles(local_quad, 6, RID(), FixedFunctionGraphicsDevice::FFDrawParameters()) == OK);
	pixels.resize(4096 * 256);
	CHECK(device.end_frame(false) == OK && device.read_frame(pixels.data(), pixels.size()) == OK);
	CHECK(pixels[10 * 4096 + 10] == 0xffff0000 && pixels[10 * 4096 + 9] == 0xff000000 && pixels[10 * 4096 + 12] == 0xff000000);
	CHECK(device.texture_free(target) == OK && device.finalize() == OK);
	printf("PASS: D3D7 direct window exceeds texture caps, pixel-width lines, interleaved viewport sampling, offset clears, resize and runtime limit.\n");
	return true;
}

#undef CHECK
