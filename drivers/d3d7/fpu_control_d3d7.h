#pragma once

#include <float.h>

// The RGB runtime can change x87 precision/rounding despite DDSCL_FPUPRESERVE.
class D3D7FPUControl {
	unsigned int _control;

public:
	D3D7FPUControl() : _control(_control87(0, 0)) {}
	~D3D7FPUControl() { _control87(_control, _MCW_PC | _MCW_RC); }
};
