# Checks that the heat transfer demo computes the same temperature field whatever the number of ranks, and whatever the
# adaptations (growing and shrinking the number of ranks) on the way. Run with cmake -P, from the test registered in
# this folder's CMakeLists.txt.
#
# The demo is run once with 1 rank, as the reference, and once for each number of ranks in RANK_COUNTS. Every rank
# count must write the same output files, and each one's temperature field must match the reference's exactly. The
# runs use the same binary on the same machine, so the comparison is exact. The rank ownership field (RankId), which
# does depend on the number of ranks, is left out of the comparison.
#
# Variables to pass with -D (lists separated with | instead of ;, so that add_test passes them on as a single argument):
#   DEMO              path to the demo executable
#   MPIEXEC           mpiexec executable
#   NUMPROC_FLAG      mpiexec flag for the number of ranks (e.g. -n)
#   PREFLAGS          |-separated mpiexec flags placed before the executable (may be empty)
#   POSTFLAGS         |-separated mpiexec flags placed after the executable (may be empty)
#   DEMO_ARGS         |-separated arguments for the demo, except --output_folder
#   RANK_COUNTS       |-separated numbers of ranks to compare with the 1-rank reference
#   OUTPUT_DIR        folder for the output of every run, emptied first and kept afterwards for inspection

foreach (variable IN ITEMS DEMO MPIEXEC NUMPROC_FLAG DEMO_ARGS RANK_COUNTS OUTPUT_DIR)
    if (NOT DEFINED ${variable} OR "${${variable}}" STREQUAL "")
        message(FATAL_ERROR "${variable} is not set")
    endif ()
endforeach ()

foreach (variable IN ITEMS PREFLAGS POSTFLAGS DEMO_ARGS RANK_COUNTS)
    string(REPLACE "|" ";" ${variable} "${${variable}}")
endforeach ()

file(REMOVE_RECURSE "${OUTPUT_DIR}")

function(run_demo num_ranks)
    set(run_dir "${OUTPUT_DIR}/${num_ranks}_ranks")
    execute_process(
            COMMAND ${MPIEXEC} ${NUMPROC_FLAG} ${num_ranks} ${PREFLAGS} ${DEMO} ${POSTFLAGS} ${DEMO_ARGS}
            --output_folder=${run_dir}
            RESULT_VARIABLE result
            OUTPUT_VARIABLE output
            ERROR_VARIABLE output
    )
    if (NOT result EQUAL 0)
        message(FATAL_ERROR "The demo failed with ${num_ranks} ranks (exit code: ${result}). Output:\n${output}")
    endif ()
endfunction()

# Everything before the RankId field: the header (including the grid dimensions) and the temperature field
function(read_temperature_field file output_variable)
    file(READ "${file}" content)
    string(FIND "${content}" "SCALARS RankId" rank_id_position)
    if (rank_id_position EQUAL -1)
        message(FATAL_ERROR "No RankId field in ${file}: has the output format changed?")
    endif ()
    string(SUBSTRING "${content}" 0 ${rank_id_position} temperature_field)
    set(${output_variable} "${temperature_field}" PARENT_SCOPE)
endfunction()

run_demo(1)
set(reference_dir "${OUTPUT_DIR}/1_ranks")
file(GLOB reference_files RELATIVE "${reference_dir}" "${reference_dir}/*.vtk")
list(SORT reference_files)
list(LENGTH reference_files num_files)
if (num_files EQUAL 0)
    message(FATAL_ERROR "The demo wrote no output files in ${reference_dir}")
endif ()

foreach (num_ranks IN LISTS RANK_COUNTS)
    run_demo(${num_ranks})
    set(run_dir "${OUTPUT_DIR}/${num_ranks}_ranks")

    file(GLOB run_files RELATIVE "${run_dir}" "${run_dir}/*.vtk")
    list(SORT run_files)
    if (NOT run_files STREQUAL reference_files)
        message(FATAL_ERROR "With ${num_ranks} ranks, the demo wrote other files than with 1 rank.\n"
                "1 rank: ${reference_files}\n${num_ranks} ranks: ${run_files}")
    endif ()

    foreach (file_name IN LISTS reference_files)
        read_temperature_field("${reference_dir}/${file_name}" expected)
        read_temperature_field("${run_dir}/${file_name}" actual)
        if (NOT actual STREQUAL expected)
            message(FATAL_ERROR "With ${num_ranks} ranks, the temperature field in ${file_name} differs from the one "
                    "with 1 rank. Compare ${run_dir}/${file_name} with ${reference_dir}/${file_name}")
        endif ()
    endforeach ()

    message(STATUS "${num_ranks} ranks: the ${num_files} temperature fields match the ones with 1 rank")
endforeach ()
