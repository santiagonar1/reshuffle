# Sets RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS, used by every test that runs under mpiexec (the MPI tests and the heat
# transfer demo test). Kept in a module because demos/ is configured before tests/, and both need it.
include_guard(GLOBAL)

# mpiexec flags that allow starting more ranks than there are cores, e.g., the 6-rank test on a 4-core CI runner. Only
# Open MPI needs them (it refuses to oversubscribe by default); MPICH-based implementations oversubscribe by default.
# Open MPI is detected at compile time, from the OPEN_MPI macro its mpi.h defines (parsing `mpiexec --version` is not
# reliable: some packaged builds print an error instead of the version).
# Override with -DRESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS="<flags>" (a ;-separated list), or set it empty for no flags
if (NOT DEFINED RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS)
    include(CheckCXXSourceCompiles)
    include(CMakePushCheckState)
    cmake_push_check_state(RESET)
    set(CMAKE_REQUIRED_LIBRARIES MPI::MPI_CXX)
    set(CMAKE_REQUIRED_QUIET ON)
    check_cxx_source_compiles([[
        #include <mpi.h>
        #ifndef OPEN_MPI
        #error "not Open MPI"
        #endif
        int main() { return 0; }
    ]] RESHUFFLE_MPI_IS_OPEN_MPI)
    cmake_pop_check_state()
    if (RESHUFFLE_MPI_IS_OPEN_MPI)
        message(STATUS "mpiexec: Open MPI detected (from mpi.h)")
        set(reshuffle_oversubscribe_default "--map-by;:OVERSUBSCRIBE")
    else ()
        message(STATUS "mpiexec: not Open MPI (from mpi.h)")
        set(reshuffle_oversubscribe_default "")
    endif ()
    set(RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS "${reshuffle_oversubscribe_default}" CACHE STRING
            "mpiexec flags that allow more ranks than cores (default: detected for Open MPI)")
endif ()
message(STATUS "mpiexec: oversubscribe flags: '${RESHUFFLE_MPIEXEC_OVERSUBSCRIBE_FLAGS}'")
