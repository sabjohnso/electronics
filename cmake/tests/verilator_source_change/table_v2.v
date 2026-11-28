// The second version: a lookup table, for which Verilator generates one
// more C++ file (a constant pool) than for the first version.
module lookup (
    input  wire [3:0] index,
    output reg  [7:0] value
);
  always @* begin
    case (index)
      4'd0:    value = 8'h3a;
      4'd1:    value = 8'h91;
      4'd2:    value = 8'h07;
      4'd3:    value = 8'hc4;
      4'd4:    value = 8'h5e;
      4'd5:    value = 8'h12;
      4'd6:    value = 8'hab;
      4'd7:    value = 8'h60;
      4'd8:    value = 8'hf3;
      4'd9:    value = 8'h2d;
      4'd10:   value = 8'h88;
      4'd11:   value = 8'h4b;
      4'd12:   value = 8'hd9;
      4'd13:   value = 8'h01;
      4'd14:   value = 8'h77;
      default: value = 8'he2;
    endcase
  end
endmodule
