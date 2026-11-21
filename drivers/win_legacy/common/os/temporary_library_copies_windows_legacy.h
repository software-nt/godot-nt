#pragma once

#include "core/error/error_list.h"
#include "core/os/mutex.h"
#include "core/string/ustring.h"
#include "core/templates/hash_map.h"

// Hold `get_mutex()` across the native load/unload and its copy bookkeeping.
// Copies stay beside the original DLL so sibling dependencies keep working.
// This class is needed to support loading GDExtensions on old Windows.
// Note that GDExtensions need to match the C runtime type: MSVCRT vs UCRT.
class TemporaryLibraryCopiesWindowsLegacy {
	HashMap<void *, String> _copies;
	uint64_t _next_id = 0;
	Mutex _mutex;

public:
	Mutex &get_mutex() { return _mutex; }
	Error create_copy(const String &p_path, String &r_copy);
	void retain_copy(void *const p_handle, const String &p_copy);
	void remove_copy(void *const p_handle);
	static void discard_copy(const String &p_copy);
};
