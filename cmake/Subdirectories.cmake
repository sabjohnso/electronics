# add_each_subdirectory(<parent>)
#
# Adds every immediate subdirectory of <parent> that contains a
# CMakeLists.txt.  A new library or project therefore joins the build
# without any edit to the CMakeLists.txt that lists it.
function(add_each_subdirectory parent)
  file(GLOB children LIST_DIRECTORIES true CONFIGURE_DEPENDS
    ${CMAKE_CURRENT_SOURCE_DIR}/${parent}/*)
  foreach(child IN LISTS children)
    if(EXISTS ${child}/CMakeLists.txt)
      add_subdirectory(${child})
    endif()
  endforeach()
endfunction()
