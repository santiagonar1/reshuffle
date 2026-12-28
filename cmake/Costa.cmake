# COSTA (https://github.com/eth-cscs/COSTA), needed only for the COSTA benchmark (RESHUFFLE_TEST_COSTA).
#
# Where COSTA comes from, in order:
#   1. An installed COSTA of exactly RESHUFFLE_COSTA_VERSION, found via its costaConfig.cmake (e.g., pass
#      -DCMAKE_PREFIX_PATH=/path/to/costa/installation). No network access needed.
#   2. Its sources in a local folder given with -DFETCHCONTENT_SOURCE_DIR_COSTA=/path/to/COSTA-<version>. No network
#      access needed; COSTA is built as part of this project.
#   3. Otherwise, the release archive is downloaded from GitHub, checked against its SHA256, and built as part of this
#      project.
# Pass -DFETCHCONTENT_FULLY_DISCONNECTED=ON to make sure nothing is downloaded (configure fails instead), or
# -DFETCHCONTENT_TRY_FIND_PACKAGE_MODE=NEVER to ignore installed versions. See docs/costa.md.
include(FetchContent)

set(RESHUFFLE_COSTA_VERSION 2.3.3)

# ScaLAPACK backend used when COSTA is built as part of this project. Ignored for an installed COSTA
set(COSTA_SCALAPACK "CUSTOM" CACHE STRING "ScaLAPACK backend for COSTA (MKL, CRAY_LIBSCI, NVPL, CUSTOM)")

FetchContent_Declare(
        costa
        URL https://github.com/eth-cscs/COSTA/archive/refs/tags/v${RESHUFFLE_COSTA_VERSION}.tar.gz
        URL_HASH SHA256=e007ec640c988fb04f5659228f7cc7733bb3c4621cd1fa65f8671420b6807852
        # Only build what our targets use, and keep COSTA's install rules out of reshuffle's install
        EXCLUDE_FROM_ALL
        # Try an installed COSTA first. EXACT, as COSTA's version file would otherwise accept any 2.x newer than this
        FIND_PACKAGE_ARGS ${RESHUFFLE_COSTA_VERSION} EXACT CONFIG
)
FetchContent_MakeAvailable(costa)

# Without network access (FETCHCONTENT_FULLY_DISCONNECTED), FetchContent only warns when COSTA is neither installed nor
# available as local sources, and continues without it. Stop here with a clear message instead
if (NOT costa_FOUND AND NOT TARGET costa::costa)
    message(FATAL_ERROR
            "COSTA ${RESHUFFLE_COSTA_VERSION} is required for RESHUFFLE_TEST_COSTA, but it was not found and could not "
            "be downloaded. Either install COSTA ${RESHUFFLE_COSTA_VERSION} and pass "
            "-DCMAKE_PREFIX_PATH=/path/to/costa/installation, or pass "
            "-DFETCHCONTENT_SOURCE_DIR_COSTA=/path/to/COSTA-${RESHUFFLE_COSTA_VERSION} with its sources. "
            "See docs/costa.md.")
endif ()

if (costa_FOUND)
    message(STATUS "COSTA: using installed version ${costa_VERSION} from ${costa_DIR}")
else ()
    message(STATUS "COSTA: building version ${RESHUFFLE_COSTA_VERSION} from ${costa_SOURCE_DIR}")
endif ()
