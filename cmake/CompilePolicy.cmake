# The compiler settings every host-built target in this repository uses.
#
# apply_compile_policy(<target>)
#
# Requires C++20 and turns on warnings, treated as errors.

include_guard(GLOBAL)

function(apply_compile_policy target)
  target_compile_features(${target} PUBLIC cxx_std_20)
  target_compile_options(${target} PRIVATE -Wall -Wextra -Wpedantic -Werror)
endfunction()
