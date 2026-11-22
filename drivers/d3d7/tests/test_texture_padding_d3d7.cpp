#include "test_graphics_device_d3d7.h"

#include "drivers/d3d7/graphics_device_d3d7.h"

#include <stdio.h>

#define CHECK(m_condition)                                              \
	do {                                                                \
		if (!(m_condition)) {                                           \
			printf("Padding FAIL at %d: %s\n", __LINE__, #m_condition); \
			return false;                                               \
		}                                                               \
	} while (false)

bool TestFixedFunctionGraphicsDeviceD3D7::_test_padded_targets(const HWND p_window, const bool p_force_rgb) {
	FixedFunctionGraphicsDeviceD3D7 device(D3D7ResolutionPolicy::D3D7_OVERSIZE_RESTRICTED, p_force_rgb);
	CHECK(device.initialize(p_window, 64, 64, false) == OK);
	// Exercise POT and square-only allocation on hardware as well as RGB.
	device._capabilities.texture_power_of_two = true;
	device._capabilities.texture_square_only = true;
	const int color_tolerance = device._rgb_device ? 16 : 3;
	printf("Padded target color format: %u bits\n", unsigned(device._render_target_format.dwRGBBitCount));
	RID target, copy, checker;
	CHECK(device.texture_create_render_target(13, 7, target) == OK);
	CHECK(device.texture_create_render_target(13, 7, copy) == OK);
	const FixedFunctionGraphicsDeviceD3D7::D3D7Texture *texture = device._texture_owner.getptr(target);
	CHECK(texture->native_size == Size2i(16, 16) && texture->render_size == Size2i(13, 7));
	Ref<Image> image = memnew(Image);
	image->create(8, 8, false, Image::FORMAT_RGBA8);
	image->lock();
	for (int y = 0; y < 8; y++) {
		for (int x = 0; x < 8; x++) {
			image->set_pixel(x, y, (x + y) % 2 ? Color(1, 1, 1) : Color(0, 0, 0));
		}
	}
	image->unlock();
	CHECK(device.texture_create(image, checker) == OK);
	FixedFunctionVertex quad[] = {
		{ -1, 1, 0, 0xffffffff, 0, 0 }, { 1, 1, 0, 0xffffffff, 13.0f / 8, 0 }, { 1, -1, 0, 0xffffffff, 13.0f / 8, 7.0f / 8 },
		{ -1, 1, 0, 0xffffffff, 0, 0 }, { 1, -1, 0, 0xffffffff, 13.0f / 8, 7.0f / 8 }, { -1, -1, 0, 0xffffffff, 0, 7.0f / 8 }
	};
	FixedFunctionGraphicsDevice::FFDrawParameters state;
	state.sampler_flags = FixedFunctionGraphicsDevice::SAMPLER_FILTER_LINEAR | FixedFunctionGraphicsDevice::SAMPLER_REPEAT_U | FixedFunctionGraphicsDevice::SAMPLER_REPEAT_V;
	CHECK(device.begin_frame(0xff00ff00, target) == OK);
	CHECK(device.draw_triangles(quad, 6, CameraMatrix(), checker, state) == OK);
	CHECK(device.end_frame(false) == OK);
	std::vector<uint32_t> pixels(13 * 7);
	CHECK(device.texture_read_render_target(target, pixels.data(), pixels.size()) == OK);
	int maximum_error = 0;
	for (int y = 0; y < 7; y++) {
		for (int x = 0; x < 13; x++) {
			const int value = pixels[y * 13 + x] & 255;
			maximum_error = MAX(maximum_error, (x + y) % 2 ? 255 - value : value);
		}
	}
	printf("Padded checker maximum channel error: %d/255\n", maximum_error);
	CHECK(maximum_error <= (device._rgb_device ? 8 : 2));
	for (int i = 0; i < 6; i++) {
		quad[i].u *= 8.0f / 13;
		quad[i].v *= 8.0f / 7;
	}
	state.sampler_flags = FixedFunctionGraphicsDevice::SAMPLER_FILTER_LINEAR;
	CHECK(device.begin_frame(0xffff00ff, copy) == OK);
	CHECK(device.draw_triangles(quad, 6, CameraMatrix(), target, state) == OK);
	CHECK(device.end_frame(false) == OK);
	CHECK(device.texture_read_render_target(copy, pixels.data(), pixels.size()) == OK);
	maximum_error = 0;
	for (int y = 0; y < 7; y++) {
		for (int x = 0; x < 13; x++) {
			const int value = pixels[y * 13 + x] & 255;
			maximum_error = MAX(maximum_error, (x + y) % 2 ? 255 - value : value);
		}
	}
	printf("Filtered padded copy maximum channel error: %d/255\n", maximum_error);
	// Older RGB devices can accumulate color quantization across two filtered
	// draws. Preserve the alternating pattern while allowing that native error.
	CHECK(maximum_error <= color_tolerance);
	// Canvas pretransformed vertices must apply the same padded UV map.
	FixedFunctionVertex canvas_quad[6];
	for (int i = 0; i < 6; i++) {
		canvas_quad[i] = quad[i];
		canvas_quad[i].x = (quad[i].x + 1) * 6.5f;
		canvas_quad[i].y = (1 - quad[i].y) * 3.5f;
	}
	CHECK(device.begin_frame(0xffff00ff, copy) == OK);
	CHECK(device.draw_canvas_triangles(canvas_quad, 6, target, state) == OK);
	CHECK(device.end_frame(false) == OK && device.texture_read_render_target(copy, pixels.data(), pixels.size()) == OK);
	for (int i = 0; i < 13 * 7; i++) {
		const int value = pixels[i] & 255;
		CHECK((i % 13 + i / 13) % 2 ? value >= (255 - color_tolerance) : value <= color_tolerance);
	}
	// Retained geometry and native lighting share the same padded sampling map.
	PoolVector<FixedFunctionVertex> vertices;
	vertices.resize(6);
	{
		PoolVector<FixedFunctionVertex>::Write write = vertices.write();
		for (int i = 0; i < 6; i++) {
			write[i] = quad[i];
		}
	}
	RID geometry;
	CHECK(device.geometry_create(vertices, PoolVector<uint32_t>(), geometry) == OK);
	const bool depth = device.get_capabilities().depth_buffer;
	state.depth_test_enabled = state.depth_write_enabled = depth;
	CHECK(device.begin_frame(0xffff00ff, copy, true, depth) == OK);
	CHECK(device.draw_geometry(geometry, CameraMatrix(), target, state) == OK);
	if (depth) {
		FixedFunctionVertex farther[6];
		for (int i = 0; i < 6; i++) {
			farther[i] = quad[i];
			farther[i].z = 0.5f;
			farther[i].color = 0xffff0000;
		}
		CHECK(device.draw_triangles(farther, 6, CameraMatrix(), RID(), state) == OK);
	}
	state.depth_test_enabled = state.depth_write_enabled = false;
	CHECK(device.end_frame(false) == OK);
	CHECK(device.texture_read_render_target(copy, pixels.data(), pixels.size()) == OK);
	for (int i = 0; i < 13 * 7; i++) {
		const int value = pixels[i] & 255;
		CHECK((i % 13 + i / 13) % 2 ? value >= (255 - color_tolerance) : value <= color_tolerance);
	}
	CHECK(device.geometry_free(geometry) == OK);
	if (device.get_max_streamed_vertex_lights()) {
		FixedFunctionGraphicsDevice::FFPixelLighting lighting = {};
		lighting.ambient = Color(1, 1, 1);
		FixedFunctionLightingVertex lit_vertices[6] = {};
		for (int i = 0; i < 6; i++) {
			lit_vertices[i].x = quad[i].x;
			lit_vertices[i].y = quad[i].y;
			lit_vertices[i].nz = 1;
			lit_vertices[i].u = quad[i].u;
			lit_vertices[i].v = quad[i].v;
		}
		CHECK(device.begin_frame(0xffff00ff, copy) == OK);
		CHECK(device.draw_vertex_lit_triangles(lit_vertices, 6, CameraMatrix(), lighting, Color(1, 1, 1), target, state) == OK);
		CHECK(device.end_frame(false) == OK);
		CHECK(device.texture_read_render_target(copy, pixels.data(), pixels.size()) == OK);
		for (int i = 0; i < 13 * 7; i++) {
			const int value = pixels[i] & 255;
			CHECK((i % 13 + i / 13) % 2 ? value >= (255 - color_tolerance) : value <= color_tolerance);
		}
	}
	CHECK(texture->repeat == nullptr);
	// Solid edge texels also verify clamped sampling beyond the logical rectangle.
	CHECK(device.begin_frame(0xff0000ff, target) == OK);
	CHECK(device.end_frame(false) == OK);
	for (int i = 0; i < 6; i++) {
		quad[i].u = quad[i].u * 3 - 1;
		quad[i].v = quad[i].v * 3 - 1;
	}
	for (int repeat = 0; repeat < 2; repeat++) {
		state.sampler_flags = FixedFunctionGraphicsDevice::SAMPLER_FILTER_LINEAR;
		if (repeat) {
			state.sampler_flags |= FixedFunctionGraphicsDevice::SAMPLER_REPEAT_U | FixedFunctionGraphicsDevice::SAMPLER_REPEAT_V;
		}
		CHECK(device.begin_frame(0xffff00ff, copy) == OK);
		CHECK(device.draw_triangles(quad, 6, CameraMatrix(), target, state) == OK);
		CHECK(device.end_frame(false) == OK);
		CHECK(device.texture_read_render_target(copy, pixels.data(), pixels.size()) == OK);
		for (const uint32_t pixel : pixels) {
			if ((pixel & 0xffff00) != 0 || int(pixel & 255) < 255 - color_tolerance) {
				printf("Padding sample repeat=%d pixel=%08x\n", repeat, pixel);
			}
			CHECK((pixel & 0xffff00) == 0 && int(pixel & 255) >= 255 - color_tolerance);
		}
	}
	CHECK(texture->repeat != nullptr && texture->repeat_ready);
	// Repeating an asymmetric image must wrap its content, not the padded area.
	state.clip_enabled = true;
	state.clip_rect = Rect2i(0, 0, 6, 7);
	for (int i = 0; i < 6; i++) {
		quad[i].color = 0xffff0000;
	}
	CHECK(device.begin_frame(0xff0000ff, target) == OK);
	CHECK(device.draw_triangles(quad, 6, CameraMatrix(), RID(), state) == OK);
	CHECK(device.end_frame(false) == OK && !texture->repeat_ready);
	state.clip_enabled = false;
	state.sampler_flags = FixedFunctionGraphicsDevice::SAMPLER_REPEAT_U;
	for (int i = 0; i < 6; i++) {
		quad[i].color = 0xffffffff;
		quad[i].u = quad[i].x + 1;
		quad[i].v = (1 - quad[i].y) * 0.5f;
	}
	CHECK(device.begin_frame(0xff000000) == OK);
	CHECK(device.draw_triangles(quad, 6, CameraMatrix(), target, state) == OK);
	CHECK(device.end_frame(false) == OK);
	pixels.resize(64 * 64);
	CHECK(device.read_frame(pixels.data(), pixels.size()) == OK);
	for (int x = 8; x < 64; x += 16) {
		const uint32_t pixel = pixels[32 * 64 + x];
		if (x % 32 == 8) {
			CHECK(int((pixel >> 16) & 255) >= 255 - color_tolerance && (pixel & 255) == 0);
		} else {
			CHECK(int(pixel & 255) >= 255 - color_tolerance && (pixel & 0xff0000) == 0);
		}
	}
	IDirectDrawSurface7 *const repeat_view = texture->repeat;
	CHECK(device.begin_frame(0xff00ff00, target) == OK);
	CHECK(device.end_frame(false) == OK && !texture->repeat_ready);
	CHECK(device.begin_frame(0xff000000) == OK);
	CHECK(device.draw_triangles(quad, 6, CameraMatrix(), target, state) == OK);
	CHECK(device.end_frame(false) == OK);
	CHECK(device.read_frame(pixels.data(), pixels.size()) == OK);
	CHECK((pixels[32 * 64 + 32] & 0xff00ff) == 0 && int((pixels[32 * 64 + 32] >> 8) & 255) >= 255 - color_tolerance);
	CHECK(texture->repeat == repeat_view && texture->repeat_ready);

	FixedFunctionGraphicsDevice::FFTextureInfo info;
	CHECK(device.texture_get_info(target, info) == OK && info.bytes == uint64_t(16 * 16) * device._render_target_format.dwRGBBitCount / 4);
	CHECK(device.resize(65, 64) == OK && device.prepare_resources() == OK);
	texture = device._texture_owner.getptr(target);
	CHECK(texture->repeat == nullptr && !texture->rendered && !texture->repeat_ready);
	CHECK(texture->render_size == Size2i(13, 7));
	CHECK(device.texture_free(checker) == OK && device.texture_free(copy) == OK && device.texture_free(target) == OK);
	CHECK(device.finalize() == OK);
	printf("PASS: D3D7 pixel-aligned POT/square targets, filtered viewport copies, clamped padding, lazy repeat views and reset cleanup.\n");
	return true;
}

#undef CHECK
