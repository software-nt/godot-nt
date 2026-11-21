#pragma once

#include "core/error/error_list.h"
#include "core/math/vector2i.h"

class FixedFunctionGraphicsDevice;

class FixedFunctionMacOS {
#ifdef OPENGL1_ENABLED
	class Context;
#endif // OPENGL1_ENABLED
	class Compositor;

#ifdef OPENGL1_ENABLED
	Context *_context = nullptr;
#endif // OPENGL1_ENABLED
	FixedFunctionGraphicsDevice *_device = nullptr;

public:
#ifdef OPENGL1_ENABLED
	Error install(void *const p_view, const Size2i &p_size, const bool p_vsync);
#endif // OPENGL1_ENABLED
	void resize(const Size2i &p_size);
#ifdef OPENGL1_ENABLED
	void set_use_vsync(const bool p_enabled);
	bool is_using_vsync() const;
	int64_t get_context_handle() const;
#endif // OPENGL1_ENABLED

	~FixedFunctionMacOS();
};
