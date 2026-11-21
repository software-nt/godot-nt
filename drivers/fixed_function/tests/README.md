# Godot 4.x Fixed Function tests

Build with `tests=yes` and run `--test --test-case="*FixedFunction*" --no-skip` to include the opt-in renderer checks. Shared checks exercise CPU rendering and resource contracts; native backend probes require a graphical Windows session and usable graphics support. Only compiled backends are tested. See the [Windows test project](../windows/tests/project/) for engine integration checks.
