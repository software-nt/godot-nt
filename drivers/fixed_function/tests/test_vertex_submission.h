#pragma once

#include "drivers/fixed_function/core/graphics_device.h"

class TestFixedFunctionVertexSubmission {
public:
	static bool benchmark(FixedFunctionGraphicsDevice &p_device, const char *const p_path);
};
