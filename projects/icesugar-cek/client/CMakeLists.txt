# cek-run: sends a term to icesugar-cek and prints the reply.  The parser,
# the image format and the protocol are in libs/cek; this program only
# does the serial I/O.
add_executable(cek-run src/main.cpp)
target_link_libraries(cek-run PRIVATE cek)
apply_compile_policy(cek-run)
