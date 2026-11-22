#ifndef TEST_PIXEL_PRECISION_H
#define TEST_PIXEL_PRECISION_H

// Native software/16-bit probes need a quantization budget. Restore the normal
// test thresholds when leaving their scope; hardware probes retain strict checks.
class TestFixedFunctionPixelPrecision {
	static int _native_tolerance;
	int _previous;

public:
	explicit TestFixedFunctionPixelPrecision(const int p_tolerance) : _previous(_native_tolerance) { _native_tolerance = p_tolerance; }
	~TestFixedFunctionPixelPrecision() { _native_tolerance = _previous; }
	static int get(const int p_default) {
		if (p_default > _native_tolerance) {
			return p_default;
		}
		return _native_tolerance;
	}
};

#endif // TEST_PIXEL_PRECISION_H
