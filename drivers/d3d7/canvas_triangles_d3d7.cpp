#include "drivers/d3d7/graphics_device_d3d7.h"

#include "drivers/d3d7/fpu_control_d3d7.h"

Error FixedFunctionGraphicsDeviceD3D7::draw_canvas_triangles(const FixedFunctionVertex *const p_vertices, const uint32_t p_vertex_count, const RID p_texture, const FFDrawParameters &p_state) {
	if (!_rgb_device) {
		return FixedFunctionGraphicsDevice::draw_canvas_triangles(p_vertices, p_vertex_count, p_texture, p_state);
	}
	const D3D7FPUControl fpu_control;
	Rect2i viewport;
	Error error = _prepare_draw(p_vertices, p_vertex_count, p_texture, p_state, viewport);
	if (error != OK || !viewport.size.x || !viewport.size.y) {
		return error;
	}
	if (_canvas_vertices.size() < int(p_vertex_count)) {
		error = _canvas_vertices.resize(p_vertex_count);
		if (error != OK) {
			return error;
		}
	}
	// RGB's native transform/scan conversion mishandles shared-edge ties. Native
	// pixel positions plus a 1/256-pixel X bias avoid them and retain integer coverage.
	const double edge_bias = 1.0 / 256;
	const Size2i native = _get_native_target_size();
	const Point2i origin = _render_target.is_valid() ? Point2i() : _native_window_viewport.position;
	const double scale_x = double(native.x) / get_target_width();
	const double scale_y = double(native.y) / get_target_height();
	// Pretransformed vertices carry their final texture coordinates too.
	error = _set_texture_transform(Vector2(1, 1));
	if (error != OK) {
		return error;
	}
	D3D7CanvasVertex *const vertices = _canvas_vertices.ptrw();
	for (uint32_t i = 0; i < p_vertex_count; i++) {
		const FixedFunctionVertex &source = p_vertices[i];
		D3D7CanvasVertex &vertex = vertices[i];
		vertex.x = float(double(source.x) * scale_x + origin.x - 0.5 + edge_bias);
		vertex.y = float(double(source.y) * scale_y + origin.y - 0.5);
		vertex.z = 0.5f;
		vertex.rhw = 1;
		vertex.color = source.color;
		vertex.u = float(source.u * _texture_uv_scale.x);
		vertex.v = float(source.v * _texture_uv_scale.y);
	}
	return _check_result(_device->DrawPrimitive(D3DPT_TRIANGLELIST, D3DFVF_XYZRHW | D3DFVF_DIFFUSE | D3DFVF_TEX1, vertices, p_vertex_count, 0));
}
