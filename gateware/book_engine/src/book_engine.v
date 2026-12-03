// The order book of one instrument, as book::Book in libs/book: the
// commands of itch_parser in, the outputs of the book out.  order_table
// holds the live orders, and price_ladder holds the levels and the best
// levels.  Their memories are outside (<table_*>, <ladder_*>); each gives a
// word one clock cycle after its address.
//
// The engine takes a command when <command_ready> is high.  For each
// command, it gives the errors and then the new top of the book, if the
// top changed, one output at a time: <event_valid> stays high until a clock
// edge with <event_ready> high takes the output.  An error has
// <event_error> high, <error_code> (book::ErrorCode) and <error_reference>.
// A top has the best bid and ask prices and sizes, with 0 for an empty
// side.
//
// An SPRAM block does not start with zeros, so after power-on the engine
// first writes zeros to all the words of both memories, one word of each in
// each clock cycle.  <command_ready> stays low until then.  The command
// RESET (the start of messages) makes the engine a new, empty book in the
// same way, and gives the empty top if the book was not empty.
//
// The ladder index of a price is (price / TICK) - base.  The first price
// that the engine accepts sets the base: 2^(LADDER_BITS - 1) ticks below
// that price, or 0.  A sequential divider takes 32 clock cycles for
// price / TICK.
module book_engine #(
    parameter integer SLOT_BITS = 12,
    parameter integer LADDER_BITS = 13,
    parameter integer CAPACITY = 3072,
    parameter integer TICK = 100
) (
    input  wire                   clk,
    input  wire                   command_valid,
    input  wire [2:0]             command_op,
    input  wire [63:0]            order_reference,
    input  wire [63:0]            new_reference,
    input  wire                   sell,
    input  wire [31:0]            shares,
    input  wire [31:0]            price,
    output wire                   command_ready,
    output reg                    event_valid = 1'b0,
    input  wire                   event_ready,
    output reg                    event_error = 1'b0,
    output reg  [2:0]             error_code = 3'd0,
    output reg  [63:0]            error_reference = 64'd0,
    output reg  [31:0]            bid_price = 32'd0,
    output reg  [31:0]            bid_size = 32'd0,
    output reg  [31:0]            ask_price = 32'd0,
    output reg  [31:0]            ask_size = 32'd0,
    output wire [SLOT_BITS+1:0]   table_address,
    output wire                   table_write,
    output wire [31:0]            table_data,
    input  wire [31:0]            table_read,
    output wire [LADDER_BITS:0]   ladder_address,
    output wire                   ladder_write,
    output wire [31:0]            ladder_data,
    input  wire [31:0]            ladder_read
);
  localparam [2:0] ADD = 3'd0, REDUCE = 3'd1, DELETE = 3'd2, REPLACE = 3'd3,
                   RESET = 3'd4;
  localparam [1:0] FIND = 2'd0, INSERT = 2'd1, UPDATE = 2'd2, REMOVE = 2'd3;
  localparam [2:0] PRICE_OUT_OF_RANGE = 3'd1, BOOK_FULL = 3'd2,
                   UNKNOWN_ORDER = 3'd3, DUPLICATE_ORDER = 3'd4;
  localparam integer LADDER = 1 << LADDER_BITS;
  localparam integer HALF = LADDER / 2;
  localparam [31:0] TICK_VALUE = TICK;
  localparam [31:0] HALF_VALUE = HALF;
  localparam [31:0] LADDER_VALUE = LADDER;
  localparam [31:0] CAPACITY_VALUE = CAPACITY;

  localparam integer TABLE_BITS = SLOT_BITS + 2;
  localparam integer LEVEL_BITS = LADDER_BITS + 1;
  localparam integer CLEAR_BITS = TABLE_BITS > LEVEL_BITS ? TABLE_BITS : LEVEL_BITS;
  localparam [CLEAR_BITS-1:0] LAST_WORD = {CLEAR_BITS{1'b1}};

  localparam [3:0] IDLE = 4'd0, TABLE_WAIT = 4'd1, AFTER_FIND = 4'd2,
                   CHECK_FULL = 4'd3, DIVIDE = 4'd4, CHECK_RANGE = 4'd5,
                   AFTER_INSERT = 4'd6, AFTER_REMOVE = 4'd7,
                   AFTER_UPDATE = 4'd8, LADDER_WAIT = 4'd9, ERROR = 4'd10,
                   FINISH = 4'd11, TOP = 4'd12, CLEAR = 4'd13;

  reg [3:0]  state = CLEAR;
  reg [CLEAR_BITS-1:0] clear_address = 0;

  // The memory ports of order_table and price_ladder; the clear takes the
  // ports first.
  wire                  clearing = state == CLEAR;
  wire [TABLE_BITS-1:0] orders_address;
  wire                  orders_write;
  wire [31:0]           orders_data;
  wire [LEVEL_BITS-1:0] levels_address;
  wire                  levels_write;
  wire [31:0]           levels_data;

  assign table_address  = clearing ? clear_address[TABLE_BITS-1:0] : orders_address;
  assign table_write    = clearing || orders_write;
  assign table_data     = clearing ? 32'd0 : orders_data;
  assign ladder_address = clearing ? clear_address[LEVEL_BITS-1:0] : levels_address;
  assign ladder_write   = clearing || levels_write;
  assign ladder_data    = clearing ? 32'd0 : levels_data;
  reg [3:0]  after_table = IDLE;   // the state after the table operation
  reg [2:0]  operation = ADD;      // the command
  reg        adding = 1'b0;        // the add of ADD, or of REPLACE
  reg [63:0] key = 64'd0;          // the order of the current step
  reg [63:0] added_reference = 64'd0;
  reg        added_sell = 1'b0;
  reg [31:0] amount = 32'd0;       // the shares of the command
  reg [31:0] added_price = 32'd0;

  reg [31:0] count = 32'd0;        // the live orders
  reg        base_valid = 1'b0;
  reg [31:0] base = 32'd0;         // the ticks of ladder index 0

  reg [31:0] quotient = 32'd0;
  reg [7:0]  remainder = 8'd0;
  reg [5:0]  bit_count = 6'd0;

  // The top before the command.
  reg                   before_bid_valid = 1'b0;
  reg [LADDER_BITS-1:0] before_bid_index = 0;
  reg [31:0]            before_bid_size = 32'd0;
  reg                   before_ask_valid = 1'b0;
  reg [LADDER_BITS-1:0] before_ask_index = 0;
  reg [31:0]            before_ask_size = 32'd0;

  // order_table
  reg                   table_start = 1'b0;
  reg [1:0]             table_op = FIND;
  reg [31:0]            table_shares = 32'd0;
  reg [LADDER_BITS-1:0] table_index = 0;
  wire                  table_done;
  wire                  found;
  wire                  found_sell;
  wire [12:0]           found_index_wide;
  wire [31:0]           found_shares;
  wire [LADDER_BITS-1:0] found_index = found_index_wide[LADDER_BITS-1:0];
  wire [31:0]           table_index_wide = {{(32 - LADDER_BITS){1'b0}}, table_index};

  // price_ladder
  reg                   ladder_start = 1'b0;
  reg                   ladder_clear = 1'b0;
  reg                   ladder_subtract = 1'b0;
  reg                   ladder_sell = 1'b0;
  reg [LADDER_BITS-1:0] ladder_index = 0;
  reg [31:0]            ladder_shares = 32'd0;
  wire                  ladder_done;
  wire                  bid_valid;
  wire [LADDER_BITS-1:0] bid_index;
  wire [31:0]           bid_level;
  wire                  ask_valid;
  wire [LADDER_BITS-1:0] ask_index;
  wire [31:0]           ask_level;

  // The ladder index of the added price, from the divider.
  wire [31:0] new_base = quotient > HALF_VALUE ? quotient - HALF_VALUE : 32'd0;
  wire [31:0] base_now = base_valid ? base : new_base;
  wire [31:0] offset = quotient - base_now;
  wire        on_ladder = remainder == 8'd0 && quotient >= base_now &&
                          offset < LADDER_VALUE;

  wire top_changed =
      bid_valid != before_bid_valid || ask_valid != before_ask_valid ||
      (bid_valid && (bid_index != before_bid_index || bid_level != before_bid_size)) ||
      (ask_valid && (ask_index != before_ask_index || ask_level != before_ask_size));

  assign command_ready = state == IDLE;

  order_table #(.SLOT_BITS(SLOT_BITS)) orders (
      .clk         (clk),
      .start       (table_start),
      .op          (table_op),
      .key         (key),
      .sell_in     (added_sell),
      .index_in    (table_index_wide[12:0]),
      .shares_in   (table_shares),
      .done        (table_done),
      .found       (found),
      .sell        (found_sell),
      .index       (found_index_wide),
      .shares      (found_shares),
      .address     (orders_address),
      .write_enable(orders_write),
      .write_data  (orders_data),
      .read_data   (table_read)
  );

  price_ladder #(.LADDER_BITS(LADDER_BITS)) levels (
      .clk         (clk),
      .start       (ladder_start),
      .clear       (ladder_clear),
      .subtract    (ladder_subtract),
      .sell        (ladder_sell),
      .level_index (ladder_index),
      .shares      (ladder_shares),
      .done        (ladder_done),
      .bid_valid   (bid_valid),
      .bid_index   (bid_index),
      .bid_size    (bid_level),
      .ask_valid   (ask_valid),
      .ask_index   (ask_index),
      .ask_size    (ask_level),
      .address     (levels_address),
      .write_enable(levels_write),
      .write_data  (levels_data),
      .read_data   (ladder_read)
  );

  always @(posedge clk) begin
    table_start  <= 1'b0;
    ladder_start <= 1'b0;
    ladder_clear <= 1'b0;
    if (event_valid && event_ready) event_valid <= 1'b0;
    case (state)
      CLEAR: begin
        clear_address <= clear_address + 1'b1;
        if (clear_address == LAST_WORD) state <= FINISH;
      end
      IDLE: if (command_valid) take_command();
      TABLE_WAIT: if (table_done) state <= after_table;
      AFTER_FIND: after_find();
      CHECK_FULL: begin
        if (count >= CAPACITY_VALUE) report(BOOK_FULL, added_reference);
        else start_divide();
      end
      DIVIDE: divide_step();
      CHECK_RANGE: begin
        if (!on_ladder) begin
          report(PRICE_OUT_OF_RANGE, added_reference);
        end else begin
          base_valid <= 1'b1;
          base       <= base_now;
          if (amount == 32'd0) begin
            state <= FINISH;
          end else begin
            key         <= added_reference;
            table_index <= offset[LADDER_BITS-1:0];
            table_shares <= amount;
            start_table(INSERT, AFTER_INSERT);
          end
        end
      end
      AFTER_INSERT: begin
        count <= count + 32'd1;
        start_ladder(1'b0, added_sell, table_index, amount);
      end
      AFTER_REMOVE: begin
        count <= count - 32'd1;
        start_ladder(1'b1, found_sell, found_index, found_shares);
      end
      AFTER_UPDATE: start_ladder(1'b1, found_sell, found_index, amount);
      LADDER_WAIT: begin
        if (ladder_done) begin
          if (operation == REPLACE && !adding) begin
            // The original order left; now the new order comes.
            adding      <= 1'b1;
            added_sell  <= found_sell;
            key         <= added_reference;
            start_table(FIND, AFTER_FIND);
          end else begin
            state <= FINISH;
          end
        end
      end
      ERROR: if (!event_valid) state <= FINISH;
      FINISH: begin
        if (top_changed) begin
          event_valid <= 1'b1;
          event_error <= 1'b0;
          bid_price   <= bid_valid ? price_of(bid_index) : 32'd0;
          bid_size    <= bid_valid ? bid_level : 32'd0;
          ask_price   <= ask_valid ? price_of(ask_index) : 32'd0;
          ask_size    <= ask_valid ? ask_level : 32'd0;
          state       <= TOP;
        end else begin
          state <= IDLE;
        end
      end
      default: if (!event_valid) state <= IDLE;  // TOP
    endcase
  end

  task take_command;
    begin
      operation        <= command_op;
      adding           <= command_op == ADD;
      added_reference  <= command_op == REPLACE ? new_reference : order_reference;
      added_sell       <= sell;
      amount           <= shares;
      added_price      <= price;
      key              <= order_reference;
      before_bid_valid <= bid_valid;
      before_bid_index <= bid_index;
      before_bid_size  <= bid_level;
      before_ask_valid <= ask_valid;
      before_ask_index <= ask_index;
      before_ask_size  <= ask_level;
      if (command_op == RESET) start_clear();
      else start_table(FIND, AFTER_FIND);
    end
  endtask

  // A new, empty book: no orders, no base, no best levels, and zeros in
  // both memories.
  task start_clear;
    begin
      count         <= 32'd0;
      base_valid    <= 1'b0;
      ladder_clear  <= 1'b1;
      clear_address <= 0;
      state         <= CLEAR;
    end
  endtask

  // After the probe for <key>: the add, or the change of a live order.
  task after_find;
    begin
      if (adding) begin
        if (found) report(DUPLICATE_ORDER, key);
        else state <= CHECK_FULL;
      end else if (!found) begin
        report(UNKNOWN_ORDER, key);
      end else if (operation == REDUCE && amount < found_shares) begin
        table_shares <= found_shares - amount;
        start_table(UPDATE, AFTER_UPDATE);
      end else begin
        start_table(REMOVE, AFTER_REMOVE);
      end
    end
  endtask

  task start_table(input [1:0] op, input [3:0] next);
    begin
      table_op    <= op;
      table_start <= 1'b1;
      after_table <= next;
      state       <= TABLE_WAIT;
    end
  endtask

  task start_ladder(input subtract, input side, input [LADDER_BITS-1:0] at,
                    input [31:0] size);
    begin
      ladder_subtract <= subtract;
      ladder_sell     <= side;
      ladder_index    <= at;
      ladder_shares   <= size;
      ladder_start    <= 1'b1;
      state           <= LADDER_WAIT;
    end
  endtask

  task report(input [2:0] code, input [63:0] reference_of_error);
    begin
      event_valid     <= 1'b1;
      event_error     <= 1'b1;
      error_code      <= code;
      error_reference <= reference_of_error;
      state           <= ERROR;
    end
  endtask

  task start_divide;
    begin
      quotient  <= added_price;
      remainder <= 8'd0;
      bit_count <= 6'd0;
      state     <= DIVIDE;
    end
  endtask

  // One step of the restoring division of <quotient> by TICK: the bits of
  // the dividend leave <quotient> at the top, and the bits of the quotient
  // come in at the bottom.
  task divide_step;
    reg [8:0] trial;
    reg [8:0] difference;
    begin
      trial      = {remainder, quotient[31]};
      difference = trial - TICK_VALUE[8:0];
      if (trial >= TICK_VALUE[8:0]) begin
        remainder <= difference[7:0];
        quotient  <= {quotient[30:0], 1'b1};
      end else begin
        remainder <= trial[7:0];
        quotient  <= {quotient[30:0], 1'b0};
      end
      bit_count <= bit_count + 6'd1;
      if (bit_count == 6'd31) state <= CHECK_RANGE;
    end
  endtask

  function automatic [31:0] price_of(input [LADDER_BITS-1:0] at);
    price_of = (base + {{(32 - LADDER_BITS){1'b0}}, at}) * TICK_VALUE;
  endfunction
endmodule
