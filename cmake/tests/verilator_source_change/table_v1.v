// The first version: no lookup table.
module lookup (
    input  wire [3:0] index,
    output wire [7:0] value
);
  assign value = {4'd0, index};
endmodule
