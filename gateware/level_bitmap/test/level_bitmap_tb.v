// level_bitmap with 8192 levels on each side (LADDER_BITS 13), as in
// icesugar-book.  test_level_bitmap.cpp uses the same size.
module level_bitmap_tb (
    input  wire        clk,
    input  wire        start,
    input  wire [1:0]  op,
    input  wire        side,
    input  wire [12:0] index,
    input  wire        clear_all,
    output wire        idle,
    output wire        done,
    output wire        found,
    output wire [12:0] found_index
);
  level_bitmap #(.LADDER_BITS(13)) dut (
      .clk        (clk),
      .start      (start),
      .op         (op),
      .side       (side),
      .index      (index),
      .clear_all  (clear_all),
      .idle       (idle),
      .done       (done),
      .found      (found),
      .found_index(found_index)
  );
endmodule
