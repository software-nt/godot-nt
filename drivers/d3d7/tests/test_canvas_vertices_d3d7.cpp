#include "drivers/d3d7/tests/test_graphics_device_d3d7.h"

#include "drivers/d3d7/graphics_device_d3d7.h"

#include <float.h>
#include <stdio.h>
#include <string.h>
#include <algorithm>

#define CHECK(m_condition)                                                      \
	do {                                                                        \
		if (!(m_condition)) {                                                   \
			printf("Canvas vertices FAIL at %d: %s\n", __LINE__, #m_condition); \
			return false;                                                       \
		}                                                                       \
	} while (false)

bool TestFixedFunctionGraphicsDeviceD3D7::_test_canvas_vertices(const HWND p_window, const bool p_force_rgb, const bool p_benchmark) {
	FixedFunctionGraphicsDeviceD3D7 device(D3D7ResolutionPolicy::D3D7_OVERSIZE_RESTRICTED, p_force_rgb);
	CHECK(device.initialize(p_window, 128, 96, false) == OK);
	PoolVector<uint8_t> bytes;
	bytes.resize(8 * 8 * 4);
	{
		const PoolVector<uint8_t>::Write write = bytes.write();
		memset(write.ptr(), 255, bytes.size());
	}
	Ref<Image> image;
	image.instance();
	image->create(8, 8, false, Image::FORMAT_RGBA8, bytes);
	RID texture;
	CHECK(device.texture_create(image, texture) == OK);
	// The reflected TILE_FIT cell that exposed RGB's double-blended diagonal.
	const FixedFunctionVertex quad[] = {
		{ 25.714284896850585f, 3, 0, 0xbfbfff80, 0.25f, 0.25f },
		{ 21.857143402099609f, 3, 0, 0xbfbfff80, 0.75f, 0.25f },
		{ 21.857143402099609f, 24, 0, 0xbfbfff80, 0.75f, 0.75f },
		{ 25.714284896850585f, 3, 0, 0xbfbfff80, 0.25f, 0.25f },
		{ 21.857143402099609f, 24, 0, 0xbfbfff80, 0.75f, 0.75f },
		{ 25.714284896850585f, 24, 0, 0xbfbfff80, 0.25f, 0.75f }
	};
	FixedFunctionGraphicsDevice::FFDrawParameters state;
	state.blend_mode = FixedFunctionGraphicsDevice::BLEND_MODE_MIX;
	state.clip_enabled = true;
	state.clip_rect = Rect2i(8, 4, 108, 80);
	std::vector<uint32_t> pixels(128 * 96);
	for (int reverse = 0; reverse < 2; reverse++) {
		for (int first = 0; first < 3; first++) {
			for (int second = 0; second < 3; second++) {
				FixedFunctionVertex vertices[6];
				for (int i = 0; i < 3; i++) {
					vertices[i] = quad[(i + first) % 3];
					vertices[i + 3] = quad[3 + (i + second) % 3];
				}
				if (reverse) {
					SWAP(vertices[1], vertices[2]);
					SWAP(vertices[4], vertices[5]);
				}
				FixedFunctionVertex original[6];
				memcpy(original, vertices, sizeof(vertices));
				CHECK(device.begin_frame(CLEAR_COLOR) == OK);
				const unsigned control = _control87(0, 0) & (_MCW_PC | _MCW_RC);
				CHECK(device.draw_canvas_triangles(vertices, 6, texture, state) == OK);
				CHECK((_control87(0, 0) & (_MCW_PC | _MCW_RC)) == control);
				CHECK(memcmp(original, vertices, sizeof(vertices)) == 0);
				CHECK(device.end_frame(false) == OK && device.read_frame(pixels.data(), pixels.size()) == OK);
				const uint32_t actual[] = { pixels[20 * 128 + 22], pixels[3 * 128 + 23], pixels[20 * 128 + 7] };
				const uint32_t expected[] = { 0xff95c86c, CLEAR_COLOR, CLEAR_COLOR };
				for (int sample = 0; sample < 3; sample++) {
					for (int shift = 0; shift < 24; shift += 8) {
						const int delta = int((actual[sample] >> shift) & 255) - int((expected[sample] >> shift) & 255);
						if (delta < -8 || delta > 8) {
							printf("Canvas sample %d actual=%08x expected=%08x\n", sample, actual[sample], expected[sample]);
						}
						CHECK(delta >= -8 && delta <= 8); // Includes 16-bit window quantization.
					}
				}
			}
		}
	}
	const FixedFunctionVertex crossing[] = {
		{ -32, -32, 0, 0xbfbfff80, 0, 0 }, { 160, -32, 0, 0xbfbfff80, 1, 0 }, { 160, 128, 0, 0xbfbfff80, 1, 1 },
		{ -32, -32, 0, 0xbfbfff80, 0, 0 }, { 160, 128, 0, 0xbfbfff80, 1, 1 }, { -32, 128, 0, 0xbfbfff80, 0, 1 }
	};
	CHECK(device.begin_frame(CLEAR_COLOR) == OK && device.draw_canvas_triangles(crossing, 6, texture, state) == OK);
	CHECK(device.end_frame(false) == OK && device.read_frame(pixels.data(), pixels.size()) == OK);
	for (int y = 0; y < 96; y++) {
		for (int x = 0; x < 128; x++) {
			const uint32_t actual = pixels[y * 128 + x];
			const uint32_t expected = state.clip_rect.has_point(Point2i(x, y)) ? 0xff95c86c : CLEAR_COLOR;
			for (int shift = 0; shift < 24; shift += 8) {
				const int delta = int((actual >> shift) & 255) - int((expected >> shift) & 255);
				if (delta < -8 || delta > 8) {
					printf("Canvas clip (%d,%d) actual=%08x expected=%08x\n", x, y, actual, expected);
				}
				CHECK(delta >= -8 && delta <= 8);
			}
		}
	}
	if (p_benchmark) {
		CHECK(device.resize(256, 192) == OK && device.prepare_resources() == OK);
		std::vector<FixedFunctionVertex> vertices;
		for (int y = 0; y < 8; y++) {
			for (int x = 0; x < 16; x++) {
				const float left = float(x * 16), top = float(y * 16);
				const FixedFunctionVertex cell[] = {
					{ left, top, 0, 0xbfbfff80, 0, 0 }, { left + 16, top, 0, 0xbfbfff80, 1, 0 }, { left + 16, top + 16, 0, 0xbfbfff80, 1, 1 },
					{ left, top, 0, 0xbfbfff80, 0, 0 }, { left + 16, top + 16, 0, 0xbfbfff80, 1, 1 }, { left, top + 16, 0, 0xbfbfff80, 0, 1 }
				};
				vertices.insert(vertices.end(), cell, cell + 6);
			}
		}
		state.clip_enabled = false;
		CameraMatrix projection;
		projection.matrix[0][0] = real_t(2) / 256;
		projection.matrix[1][1] = real_t(-2) / 192;
		projection.matrix[3][0] = -1;
		projection.matrix[3][1] = 1;
		LARGE_INTEGER frequency;
		QueryPerformanceFrequency(&frequency);
		double timings[2][5] = {};
		for (int round = 0; round < 5; round++) {
			for (int path = 0; path < 2; path++) {
				LARGE_INTEGER begin, end;
				QueryPerformanceCounter(&begin);
				for (int frame = 0; frame < 100; frame++) {
					CHECK(device.begin_frame(CLEAR_COLOR) == OK);
					const Error error = path ? device.draw_canvas_triangles(vertices.data(), vertices.size(), texture, state) : device.draw_triangles(vertices.data(), vertices.size(), projection, texture, state);
					CHECK(error == OK && device.end_frame(false) == OK);
				}
				QueryPerformanceCounter(&end);
				timings[path][round] = double(end.QuadPart - begin.QuadPart) * 1000 / frequency.QuadPart / 100;
			}
		}
		std::sort(timings[0], timings[0] + 5);
		std::sort(timings[1], timings[1] + 5);
		printf("Canvas benchmark (%s, 128 textured quads): projected=%.4f ms canvas=%.4f ms (median of five 100-frame runs, no presentation).\n", device._rgb_device ? "RGB" : "hardware", timings[0][2], timings[1][2]);
	}
	CHECK(device.texture_free(texture) == OK && device.finalize() == OK);
	CHECK(device._canvas_vertices.size() == 0);
	printf("PASS: native canvas shared-edge coverage across both windings/all cyclic orders, clipping, immutable sources and scratch cleanup.\n");
	return true;
}

#undef CHECK
