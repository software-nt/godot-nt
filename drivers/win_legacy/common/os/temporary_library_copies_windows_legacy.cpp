#include "temporary_library_copies_windows_legacy.h"

#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"

Error TemporaryLibraryCopiesWindowsLegacy::create_copy(const String &p_path, String &r_copy) {
	const String prefix = "~gd" + String::num_uint64(OS::get_singleton()->get_process_id(), 16) + "-";
	String copy;
	do {
		copy = p_path.get_base_dir().path_join(prefix + String::num_uint64(_next_id++, 16) + "." + p_path.get_extension());
	} while (FileAccess::exists(copy) || DirAccess::dir_exists_absolute(copy));
	const Error error = DirAccess::copy_absolute(p_path, copy);
	if (error != OK) {
		if (FileAccess::exists(copy)) {
			discard_copy(copy);
		}
		ERR_FAIL_V_MSG(error, vformat("Could not create a temporary copy of dynamic library \"%s\".", p_path));
	}
	FileAccess::set_hidden_attribute(copy, true);
	r_copy = copy;
	return OK;
}

void TemporaryLibraryCopiesWindowsLegacy::retain_copy(void *const p_handle, const String &p_copy) {
	_copies.insert(p_handle, p_copy);
}

void TemporaryLibraryCopiesWindowsLegacy::discard_copy(const String &p_copy) {
	const Error error = DirAccess::remove_absolute(p_copy);
	if (error != OK) {
		WARN_PRINT(vformat("Could not remove temporary dynamic library \"%s\" (Error %d).", p_copy, error));
	}
}

void TemporaryLibraryCopiesWindowsLegacy::remove_copy(void *const p_handle) {
	const String *const copy = _copies.getptr(p_handle);
	if (copy != nullptr) {
		discard_copy(*copy);
		_copies.erase(p_handle);
	}
}
