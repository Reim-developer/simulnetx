# Changelog

## 1.1.0

Packaging only. No public API, behavior, trace format or error
contract changes; the 1.0.0 freeze in docs/stability.md is
unchanged.

- The exported CMake target now propagates the C++20 requirement
  (`INTERFACE_COMPILE_FEATURES cxx_std_20`). Previously a
  `find_package` consumer that did not set C++20 itself failed to
  compile the public headers.
- `SIMULNETX_BUILD_TESTS` and `SIMULNETX_BUILD_EXAMPLES` default
  to ON only for top-level builds. Subproject consumers
  (FetchContent, `add_subdirectory`) build only the library
  unless they opt in.
- Added the `simulnetx::simulnetx` alias target, so subproject
  consumers link the same target name as `find_package`
  consumers.
- Added a `consumer_smoke` CTest and CI job: installs to a
  scratch prefix and builds a `find_package` consumer with no
  consumer-side C++ standard, pinning the packaging contract.
- README: added a Consuming section (installed package and
  FetchContent routes).

## 1.0.0

Initial stable release. The frozen surface, single-thread model,
determinism guarantees and known limits are specified in
docs/stability.md; the error contract is specified in
docs/errors.md.
