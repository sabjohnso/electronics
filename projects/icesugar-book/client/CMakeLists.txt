# book-run: sends a random ITCH stream to icesugar-book and checks each
# output with libs/book.  The messages and the book are in libs/itch and
# libs/book; this program makes the stream and does the serial I/O.
add_executable(book-run src/main.cpp)
target_link_libraries(book-run PRIVATE book itch)
apply_compile_policy(book-run)
