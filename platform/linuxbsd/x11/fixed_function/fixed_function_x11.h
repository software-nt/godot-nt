#pragma once

#include "core/error/error_list.h"
#include "core/math/vector2i.h"

#ifdef SOWRAP_ENABLED
#include "x11/dynwrappers/xlib-so_wrap.h"
#else
#include <X11/Xutil.h>
#endif // SOWRAP_ENABLED

#ifdef OPENGL1_ENABLED
class FixedFunctionGLXContext;
#endif // OPENGL1_ENABLED
class FixedFunctionGraphicsDevice;

class FixedFunctionX11 {
	class Compositor;

#ifdef OPENGL1_ENABLED
	FixedFunctionGLXContext *_context = nullptr;
#endif // OPENGL1_ENABLED
	FixedFunctionGraphicsDevice *_device = nullptr;
	Compositor *_compositor = nullptr;
	::Window _window = None;

public:
#ifdef OPENGL1_ENABLED
	explicit FixedFunctionX11(Display *const p_display);
#endif // OPENGL1_ENABLED
	~FixedFunctionX11();

#ifdef OPENGL1_ENABLED
	Error choose_visual(XVisualInfo &r_visual);
	Error install(const ::Window p_window, const Size2i &p_size, const bool p_vsync);
#endif // OPENGL1_ENABLED
	void resize(const Size2i &p_size);
#ifdef OPENGL1_ENABLED
	void set_use_vsync(const bool p_enabled);
	bool is_using_vsync() const;
	int64_t get_context_handle() const;
	VisualID get_visual_id() const;
#endif // OPENGL1_ENABLED
};
