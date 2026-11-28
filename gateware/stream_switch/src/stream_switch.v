// Gives one bus to one of two byte sources, for example ili9341 first and
// a second source later.  While <select> is low, the sink sees the first
// source, and only the first source gets <ready>.  While <select> is high,
// the same is true of the second source.
module stream_switch (
    input  wire       select,
    input  wire       first_valid,
    input  wire       first_dc,
    input  wire [7:0] first_data,
    output wire       first_ready,
    input  wire       second_valid,
    input  wire       second_dc,
    input  wire [7:0] second_data,
    output wire       second_ready,
    output wire       valid,
    output wire       dc,
    output wire [7:0] data,
    input  wire       ready
);
  assign valid        = select ? second_valid : first_valid;
  assign dc           = select ? second_dc : first_dc;
  assign data         = select ? second_data : first_data;
  assign first_ready  = ready && !select;
  assign second_ready = ready && select;
endmodule
