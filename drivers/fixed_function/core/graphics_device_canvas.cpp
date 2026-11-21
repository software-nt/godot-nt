#include "drivers/fixed_function/core/graphics_device.h"

Error FixedFunctionGraphicsDevice::draw_canvas_triangles(const FixedFunctionVertex *const p_vertices, const uint32_t p_vertex_count, const RID p_texture, const FFDrawParameters &p_state) {
	Projection projection;
	projection.columns[0][0] = real_t(2) / get_target_width();
	projection.columns[1][1] = real_t(-2) / get_target_height();
	projection.columns[3][0] = -1;
	projection.columns[3][1] = 1;
	return draw_triangles(p_vertices, p_vertex_count, projection, p_texture, p_state);
}
