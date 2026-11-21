#pragma once

#include "core/error/error_list.h"
#include "core/math/vector2i.h"
#include "servers/display/display_server_enums.h"

#include <windows.h>

class RenderingContextDriverVulkanWindows;
class RenderingDevice;

// Own the single legacy window's Vulkan device and surface. The rendering
// implementation and Win32 surface driver are shared with modern Windows.
class VulkanContextWindowsNT {
	RenderingContextDriverVulkanWindows *_context = nullptr;
	RenderingDevice *_device = nullptr;
	Size2i _size;
	bool _window_created = false;
	bool _screen_created = false;

public:
	Error initialize(HWND p_window, const Size2i &p_size, DisplayServerEnums::VSyncMode p_vsync);
	void resize(const Size2i &p_size);
	void set_vsync_mode(DisplayServerEnums::VSyncMode p_mode);
	DisplayServerEnums::VSyncMode get_vsync_mode() const;
	~VulkanContextWindowsNT();
};
