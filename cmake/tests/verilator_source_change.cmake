# Builds the fixture verilator_source_change, changes its Verilog source to
# a version for which Verilator generates more files, and builds it again.
# The second build must succeed without a manual reconfiguration.
#
#   cmake -DSOURCE_DIR=<fixture> -DBINARY_DIR=<dir> -DGENERATOR=<generator>
#         -DMODULE_PATH=<cmake-dir> -P verilator_source_change.cmake

file(REMOVE_RECURSE ${BINARY_DIR})
file(COPY ${SOURCE_DIR}/ DESTINATION ${BINARY_DIR}/source)
set(source ${BINARY_DIR}/source)
set(build ${BINARY_DIR}/build)

function(run)
  set(command ${ARGV})
  execute_process(COMMAND ${command} RESULT_VARIABLE result)
  if(NOT result EQUAL 0)
    list(JOIN command " " shown)
    message(FATAL_ERROR "failed: ${shown}")
  endif()
endfunction()

file(COPY_FILE ${source}/table_v1.v ${source}/table.v)
run(${CMAKE_COMMAND} -S ${source} -B ${build} -G ${GENERATOR}
    -DCMAKE_MODULE_PATH=${MODULE_PATH})
run(${CMAKE_COMMAND} --build ${build})

file(COPY_FILE ${source}/table_v2.v ${source}/table.v)
run(${CMAKE_COMMAND} --build ${build})
