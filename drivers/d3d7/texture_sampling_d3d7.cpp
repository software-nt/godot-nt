#include "drivers/d3d7/graphics_device_d3d7.h"

Error FixedFunctionGraphicsDeviceD3D7::_set_texture_transform(const Vector2 &p_scale, const Vector2 &p_offset, const uint32_t p_stage) {
	const bool enabled = p_scale != Vector2(1, 1) || p_offset != Vector2();
	if (enabled) {
		// Two-component texture coordinates take translation from the third row.
		D3DMATRIX transform = { float(p_scale.x), 0, 0, 0, 0, float(p_scale.y), 0, 0,
			float(p_offset.x), float(p_offset.y), 1, 0, 0, 0, 0, 1 };
		const Error error = _check_result(_device->SetTransform(D3DTRANSFORMSTATETYPE(D3DTRANSFORMSTATE_TEXTURE0 + p_stage), &transform));
		if (error != OK) {
			return error;
		}
	}
	if (enabled || p_stage || _texture_transform_enabled) {
		const Error error = _check_result(_device->SetTextureStageState(p_stage, D3DTSS_TEXTURETRANSFORMFLAGS, enabled ? D3DTTFF_COUNT2 : D3DTTFF_DISABLE));
		if (error != OK) {
			return error;
		}
	}
	if (!p_stage) {
		_texture_transform_enabled = enabled;
	}
	return OK;
}

Error FixedFunctionGraphicsDeviceD3D7::_finish_render_target(D3D7Texture &p_texture) {
	// Extend edge texels through the unused allocation. Isolate each source strip
	// before stretching: some blitters filter neighbors outside the source rectangle.
	const Size2i size = p_texture.render_size;
	for (int axis = 0; axis < 2; axis++) {
		const bool column = axis == 0;
		if (size[axis] == p_texture.native_size[axis]) {
			continue;
		}
		IDirectDrawSurface7 *&strip = column ? _padding_column : _padding_row;
		uint32_t &extent = column ? _padding_height : _padding_width;
		const uint32_t length = column ? size.y : p_texture.native_size.x;
		if (strip == nullptr || extent < length) {
			if (strip != nullptr) {
				strip->Release();
				strip = nullptr;
			}
			DDSURFACEDESC2 description = {};
			description.dwSize = sizeof(description);
			description.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
			description.dwWidth = column ? 1 : length;
			description.dwHeight = column ? length : 1;
			description.ddpfPixelFormat = _render_target_format;
			description.ddsCaps.dwCaps = DDSCAPS_OFFSCREENPLAIN | (_hardware_rasterizer ? DDSCAPS_VIDEOMEMORY : DDSCAPS_SYSTEMMEMORY);
			const Error error = _check_result(_ddraw->CreateSurface(&description, &strip, nullptr));
			if (error != OK) {
				return error;
			}
			extent = length;
		}
		RECT source = column ? RECT{ size.x - 1, 0, size.x, size.y } : RECT{ 0, size.y - 1, p_texture.native_size.x, size.y };
		RECT isolated = column ? RECT{ 0, 0, 1, size.y } : RECT{ 0, 0, p_texture.native_size.x, 1 };
		Error error = _check_result(strip->Blt(&isolated, p_texture.native, &source, DDBLT_WAIT, nullptr));
		if (error != OK) {
			return error;
		}
		RECT destination = column ? RECT{ size.x, 0, p_texture.native_size.x, size.y } : RECT{ 0, size.y, p_texture.native_size.x, p_texture.native_size.y };
		error = _check_result(p_texture.native->Blt(&destination, strip, &isolated, DDBLT_WAIT, nullptr));
		if (error != OK) {
			return error;
		}
	}
	return OK;
}

Error FixedFunctionGraphicsDeviceD3D7::_prepare_texture_sampling(D3D7Texture *const p_texture, const uint8_t p_flags, IDirectDrawSurface7 *&r_surface, Vector2 &r_scale) {
	r_surface = p_texture != nullptr ? p_texture->native : nullptr;
	r_scale = Vector2(1, 1);
	if (p_texture == nullptr || !p_texture->render_target || p_texture->render_size == p_texture->native_size) {
		return OK;
	}
	if (!(p_flags & (SAMPLER_REPEAT_U | SAMPLER_REPEAT_V))) {
		r_scale = Vector2(real_t(p_texture->render_size.x) / p_texture->native_size.x, real_t(p_texture->render_size.y) / p_texture->native_size.y);
		return OK;
	}
	// Hardware wrapping must repeat the content, not its POT padding. Only these
	// draws need a scaled sampling copy; rendering and readback stay pixel-aligned.
	if (p_texture->repeat == nullptr) {
		DDSURFACEDESC2 description = {};
		description.dwSize = sizeof(description);
		description.dwFlags = DDSD_CAPS | DDSD_WIDTH | DDSD_HEIGHT | DDSD_PIXELFORMAT;
		description.dwWidth = p_texture->native_size.x;
		description.dwHeight = p_texture->native_size.y;
		description.ddpfPixelFormat = _render_target_format;
		description.ddsCaps.dwCaps = DDSCAPS_TEXTURE | (_hardware_rasterizer ? DDSCAPS_VIDEOMEMORY : DDSCAPS_SYSTEMMEMORY);
		const Error error = _check_result(_ddraw->CreateSurface(&description, &p_texture->repeat, nullptr));
		if (error != OK) {
			return error;
		}
	}
	if (!p_texture->repeat_ready) {
		RECT source = { 0, 0, p_texture->render_size.x, p_texture->render_size.y };
		const Error error = _check_result(p_texture->repeat->Blt(nullptr, p_texture->native, &source, DDBLT_WAIT, nullptr));
		if (error != OK) {
			return error;
		}
		p_texture->repeat_ready = true;
	}
	r_surface = p_texture->repeat;
	return OK;
}
