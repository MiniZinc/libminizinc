#!/usr/bin/env bash
# Configure, build and install the compiler into $ROOT/minizinc, against the
# vendor deps already in $ROOT/vendor.
#
# Env: ROOT, CMAKE_GENERATOR, BUILD_REF, EXPECT_DEPS, CMAKE_OSX_ARCHITECTURES,
#      CMAKE_WRAPPER, CMAKE_FIND_ROOT_PATH
set -eux
set -o pipefail # or the tee below would mask a cmake failure

: "${ROOT:?ROOT must be set}"

# Only depend on the shared libraries the binaries use (the manylinux linker
# does not do this by default).
LINKER_FLAGS=""
if [ "$(uname -s)" = Linux ] && [ -z "${CMAKE_WRAPPER:-}" ]; then
	LINKER_FLAGS="-Wl,--as-needed"
fi

# wasm sets CMAKE_WRAPPER=emcmake, whose toolchain confines find_package to the
# emscripten sysroot -- hence CMAKE_FIND_ROOT_PATH=/ to reach vendor/. Empty is
# CMake's own default, so both are inert elsewhere.
${CMAKE_WRAPPER:-} cmake -S "$ROOT" -B "$ROOT/build" -G "${CMAKE_GENERATOR:-Ninja}" \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_EXE_LINKER_FLAGS="$LINKER_FLAGS" \
  -DCMAKE_SHARED_LINKER_FLAGS="$LINKER_FLAGS" \
  -DBUILD_REF="${BUILD_REF:-0}" \
  -DGecode_ROOT="$ROOT/vendor/gecode" \
  -DOsiCBC_ROOT="$ROOT/vendor/cbc" \
  -DCMAKE_FIND_ROOT_PATH="${CMAKE_FIND_ROOT_PATH:-}" \
  -DCMAKE_INSTALL_PREFIX="$ROOT/minizinc" \
  -DCMAKE_OSX_ARCHITECTURES="${CMAKE_OSX_ARCHITECTURES:-arm64}" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET="13.3" 2>&1 | tee "$ROOT/configure.log"
  # Deployment target stated, not inherited: otherwise the binaries take the
  # runner image's own macOS version as their floor. 13.3 is the first release
  # whose libc++ has std::to_chars for floating point (shortest float printing).

# CMake reports a missing optional backend as a status message, so a build that
# silently lost one still succeeds and publishes -- musl shipped without CBC that
# way. Assert instead that everything fetched reached the configuration summary,
# which only prints a line once the target exists. Not a blanket "nothing was
# missing": BISON, FLEX, Geas, chuffed and atlantis are absent by design.
for dep in ${EXPECT_DEPS:-}; do
	case "$dep" in
	gecode) label="Gecode" ;;
	cbc) label="OSICBC" ;;
	chuffed) label="CHUFFED" ;;
	# Matches the linked-in line only; a plugin build prints "HiGHS: (PLUGIN)".
	highs) label="HiGHS" ;;
	# Fail closed, so a new fetched dep cannot skip the check by omission.
	*)
		echo "ERROR: no CMake summary label known for fetched dependency '$dep'" >&2
		exit 1
		;;
	esac
	if ! grep -qE "^	${label} " "$ROOT/configure.log"; then
		echo "ERROR: '$dep' was fetched for this platform, but CMake did not build it in" >&2
		exit 1
	fi
done

cmake --build "$ROOT/build" --parallel --target install
