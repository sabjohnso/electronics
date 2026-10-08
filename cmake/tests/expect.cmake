# Checks one expectation about a fixture's binary directory.
#
#   cmake -DFILE=<file> -DREGEX=<regex> -P expect.cmake   <file> matches <regex>
#   cmake -DPRESENT=<path> -DABSENT=<path> -P expect.cmake
#       <path> exists / does not exist; either may be empty

if(FILE)
  file(READ ${FILE} content)
  if(NOT content MATCHES "${REGEX}")
    message(FATAL_ERROR "${FILE} does not match ${REGEX}")
  endif()
endif()

if(PRESENT AND NOT EXISTS "${PRESENT}")
  message(FATAL_ERROR "${PRESENT} does not exist")
endif()

if(ABSENT AND EXISTS "${ABSENT}")
  message(FATAL_ERROR "${ABSENT} exists")
endif()
