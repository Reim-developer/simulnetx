# Changelog

## Unreleased

Changed:

- License changed to Apache-2.0 only (previously MIT). Releases up to
  1.1.1 remain available under their original terms.

## 1.1.1

Bug fixes only. No public API changes; the 1.0.0 freeze in
docs/stability.md is unchanged.

Fixed:

- TCP: a duplicate data segment (retransmission of bytes already
  received, after its ACK was lost) now triggers an immediate ACK
  of the cumulative receive position. Previously no ACK was sent,
  and the sender's write completed with `timed_out` on a healthy
  link although the receiver held the data.
- TCP: the RTO retransmission budget now resets on every ACK that
  advances the send window, including an ACK that empties the
  window, and at handshake completion. Previously the retry count
  accumulated across flights; on a link whose RTT exceeds the
  initial RTO, a write could complete with `timed_out` while its
  ACK was still in flight.

Both defects are pinned by regression tests under
tests/regressions/ (cases 001 and 002), each failing on 1.1.0 and
passing on 1.1.1.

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
