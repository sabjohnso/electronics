// The CEK (Control, Environment, Kontinuation) machine of libs/cek in
// gateware.  libs/cek/src/cek/image.hpp gives the word format of the image,
// and libs/cek/src/cek/machine.hpp gives the heap layout, the transitions
// and the count of steps; this module does the same transitions, with the
// same heap cells, in the same order of checks.
//
// A <start> pulse while the machine is idle evaluates the image from
// address 0, with at most <fuel> transitions.  At the end, <done> is high
// for one clock cycle, and <result> and <value> hold the outcome, coded as
// cek::Result.  <busy> is high from the start to the end.
//
// Both memories are outside this module.  Each gives the word at an
// address one clock cycle after the address: <image_data> after
// <image_addr>, and <heap_rdata> after <heap_addr>.  The heap writes
// <heap_wdata> at <heap_addr> at a rising edge with <heap_we> high.  The
// heap has HEAP_CELLS cells of 4 words.
module cek #(
    parameter integer HEAP_CELLS = 4096,
    parameter integer HEAP_ADDR_WIDTH = $clog2(HEAP_CELLS * 4)
) (
    input  wire                       clk,
    input  wire                       start,
    input  wire [31:0]                fuel,
    input  wire [13:0]                image_size,
    output reg  [12:0]                image_addr = 13'd0,
    input  wire [15:0]                image_data,
    output reg  [HEAP_ADDR_WIDTH-1:0] heap_addr = 0,
    output reg                        heap_we = 1'b0,
    output reg  [15:0]                heap_wdata = 16'd0,
    input  wire [15:0]                heap_rdata,
    output reg                        busy = 1'b0,
    output reg                        done = 1'b0,
    output reg  [2:0]                 result = 3'd0,
    output reg  [15:0]                value = 16'd0
);
  // The forms of the image (bits 15-13 of a node word).
  localparam [2:0] VARIABLE = 3'd0, LAMBDA = 3'd1, APPLICATION = 3'd2,
                   LITERAL = 3'd3, ADD = 3'd4, SUB = 3'd5, IF_ZERO = 3'd6;

  // The kinds of continuation frames.
  localparam [15:0] ARGUMENT = 16'd1, FUNCTION = 16'd2, LEFT = 16'd3,
                    RIGHT = 16'd4, BRANCH = 16'd5;

  // cek::Result.
  localparam [2:0] INTEGER = 3'd0, CLOSURE = 3'd1, UNBOUND = 3'd2,
                   NOT_A_FUNCTION = 3'd3, NOT_AN_INTEGER = 3'd4,
                   HEAP_FULL = 3'd5, OUT_OF_FUEL = 3'd6, BAD_TERM = 3'd7;

  localparam [4:0]
      IDLE         = 5'd0,   // wait for start
      STEP         = 5'd1,   // count a transition, and begin it
      EVAL_WAIT    = 5'd2,   // read the control node
      EVAL         = 5'd3,
      LITERAL_WAIT = 5'd4,   // read the value of a literal
      LITERAL_READ = 5'd5,
      LOOK_UP      = 5'd6,   // walk the environment
      LINK_WAIT    = 5'd7,
      LINK_READ    = 5'd8,
      VALUE_WAIT   = 5'd9,   // read the two words of a value
      VALUE_READ   = 5'd10,
      FRAME_WAIT   = 5'd11,  // read the four words of a frame
      FRAME_READ   = 5'd12,
      DISPATCH     = 5'd13,  // give the value to the frame
      WRITE        = 5'd14,  // write the four words of a cell
      NODE_FETCH   = 5'd15,  // evaluate the part at the payload of <node>
      NODE_WAIT    = 5'd16,
      NODE_READ    = 5'd17,
      OTHER_FETCH  = 5'd18,  // evaluate the other branch of <node>
      OTHER_WAIT   = 5'd19,
      OTHER_READ   = 5'd20,
      OPERATOR_FETCH = 5'd21,  // add or subtract, from the form of <node>
      OPERATOR_WAIT  = 5'd22,
      OPERATOR_READ  = 5'd23;

  reg [4:0]  state = IDLE;
  reg [31:0] steps = 32'd0;

  // The machine state.
  reg        evaluating = 1'b1;
  reg [15:0] control = 16'd0;
  reg [15:0] environment = 16'd0;
  reg [15:0] continuation = 16'd0;
  reg [15:0] value_first = 16'd0;   // 0, or 0x8000 | lambda node
  reg [15:0] value_second = 16'd0;  // the integer, or the environment
  reg [15:0] next_cell = 16'd1;     // cell 0 is the empty pointer

  // The work of one transition.
  reg [15:0] frame_kind = 16'd0;
  reg [15:0] frame_x = 16'd0;
  reg [15:0] frame_y = 16'd0;
  reg [1:0]  word_index = 2'd0;
  reg [12:0] index = 13'd0;
  reg [15:0] cursor = 16'd0;
  reg [15:0] node = 16'd0;
  reg [15:0] node_environment = 16'd0;
  reg [15:0] cell_words [0:3];
  reg [15:0] write_cell = 16'd0;
  reg [4:0]  after_write = IDLE;

  wire [15:0] image_end = {2'b00, image_size};
  wire        heap_has_room = {16'd0, next_cell} < HEAP_CELLS;
  wire        value_is_integer = !value_first[15];

  // The heap address of word <word> of cell <pointer>.
  function automatic [HEAP_ADDR_WIDTH-1:0] cell_word(input [15:0] pointer,
                                                     input [1:0] word);
    cell_word = {pointer[HEAP_ADDR_WIDTH-3:0], word};
  endfunction

  always @(posedge clk) begin
    done    <= 1'b0;
    heap_we <= 1'b0;
    case (state)
      IDLE: begin
        if (start) begin
          busy         <= 1'b1;
          steps        <= 32'd0;
          evaluating   <= 1'b1;
          control      <= 16'd0;
          environment  <= 16'd0;
          continuation <= 16'd0;
          next_cell    <= 16'd1;
          state        <= STEP;
        end
      end

      STEP: begin
        if (steps == fuel) begin
          finish(OUT_OF_FUEL, 16'd0);
        end else begin
          steps <= steps + 32'd1;
          if (evaluating) begin
            fetch(control, EVAL_WAIT);
          end else if (continuation == 16'd0) begin
            if (value_is_integer) finish(INTEGER, value_second);
            else finish(CLOSURE, 16'd0);
          end else begin
            word_index <= 2'd0;
            heap_addr  <= cell_word(continuation, 2'd0);
            state      <= FRAME_WAIT;
          end
        end
      end

      // Evaluate the control node.
      EVAL_WAIT: state <= EVAL;
      EVAL: begin
        case (image_data[15:13])
          VARIABLE: begin
            index  <= image_data[12:0];
            cursor <= environment;
            state  <= LOOK_UP;
          end
          LAMBDA: give({1'b1, control[14:0]}, environment);
          LITERAL: fetch(control + 16'd1, LITERAL_WAIT);
          APPLICATION: descend(ARGUMENT, 16'd1);
          ADD, SUB: descend(LEFT, 16'd1);
          IF_ZERO: descend(BRANCH, 16'd2);
          default: finish(BAD_TERM, 16'd0);
        endcase
      end
      LITERAL_WAIT: state <= LITERAL_READ;
      LITERAL_READ: give(16'd0, image_data);

      // Follow <index> links from <cursor>, then read the value.
      LOOK_UP: begin
        if (cursor == 16'd0) begin
          finish(UNBOUND, 16'd0);
        end else if (index == 13'd0) begin
          word_index <= 2'd0;
          heap_addr  <= cell_word(cursor, 2'd0);
          state      <= VALUE_WAIT;
        end else begin
          heap_addr <= cell_word(cursor, 2'd2);
          state     <= LINK_WAIT;
        end
      end
      LINK_WAIT: state <= LINK_READ;
      LINK_READ: begin
        cursor <= heap_rdata;
        index  <= index - 13'd1;
        state  <= LOOK_UP;
      end
      VALUE_WAIT: state <= VALUE_READ;
      VALUE_READ: begin
        if (word_index == 2'd0) begin
          value_first <= heap_rdata;
          word_index  <= 2'd1;
          heap_addr   <= cell_word(cursor, 2'd1);
          state       <= VALUE_WAIT;
        end else begin
          give(value_first, heap_rdata);
        end
      end

      // Read the frame of the continuation, and pop it.
      FRAME_WAIT: state <= FRAME_READ;
      FRAME_READ: begin
        case (word_index)
          2'd0: frame_kind <= heap_rdata;
          2'd1: frame_x <= heap_rdata;
          2'd2: frame_y <= heap_rdata;
          default: continuation <= heap_rdata;
        endcase
        if (word_index == 2'd3) begin
          state <= DISPATCH;
        end else begin
          word_index <= word_index + 2'd1;
          heap_addr  <= cell_word(continuation, word_index + 2'd1);
          state      <= FRAME_WAIT;
        end
      end

      DISPATCH: begin
        node             <= frame_x;
        node_environment <= frame_y;
        case (frame_kind)
          // The function has its value: evaluate the argument.
          ARGUMENT: begin
            if (!heap_has_room) finish(HEAP_FULL, 16'd0);
            else push(FUNCTION, value_first, value_second, NODE_FETCH);
          end
          // The argument has its value: enter the body of the function.
          FUNCTION: begin
            if (!frame_x[15]) begin
              finish(NOT_A_FUNCTION, 16'd0);
            end else if (!heap_has_room) begin
              finish(HEAP_FULL, 16'd0);
            end else begin
              write(value_first, value_second, frame_y, 16'd0, STEP);
              environment <= next_cell;
              control     <= {1'b0, frame_x[14:0]} + 16'd1;
              evaluating  <= 1'b1;
            end
          end
          // The left operand has its value: evaluate the right one.
          LEFT: begin
            if (!value_is_integer) finish(NOT_AN_INTEGER, 16'd0);
            else if (!heap_has_room) finish(HEAP_FULL, 16'd0);
            else push(RIGHT, frame_x, value_second, NODE_FETCH);
          end
          // Both operands have their values.
          RIGHT: begin
            if (!value_is_integer) finish(NOT_AN_INTEGER, 16'd0);
            else state <= OPERATOR_FETCH;
          end
          // The condition has its value: evaluate one branch.  Only the
          // machine writes frames, so no other kind occurs.
          default: begin
            if (!value_is_integer) finish(NOT_AN_INTEGER, 16'd0);
            else if (value_second == 16'd0) state <= NODE_FETCH;
            else state <= OTHER_FETCH;
          end
        endcase
      end

      WRITE: begin
        heap_we    <= 1'b1;
        heap_addr  <= cell_word(write_cell, word_index);
        heap_wdata <= cell_words[word_index];
        word_index <= word_index + 2'd1;
        if (word_index == 2'd3) state <= after_write;
      end

      // Evaluate the part at the payload address of <node>.
      NODE_FETCH: fetch(node, NODE_WAIT);
      NODE_WAIT: state <= NODE_READ;
      NODE_READ: enter({3'd0, image_data[12:0]});

      // Evaluate the other branch of the if_zero <node>.
      OTHER_FETCH: fetch(node + 16'd1, OTHER_WAIT);
      OTHER_WAIT: state <= OTHER_READ;
      OTHER_READ: enter(image_data);

      // Add or subtract <frame_y> and the value, as the form of <node> says.
      OPERATOR_FETCH: fetch(node, OPERATOR_WAIT);
      OPERATOR_WAIT: state <= OPERATOR_READ;
      OPERATOR_READ: begin
        value_first  <= 16'd0;
        value_second <= image_data[15:13] == ADD ? frame_y + value_second
                                                 : frame_y - value_second;
        state        <= STEP;
      end

      default: state <= IDLE;
    endcase
  end

  // Reads the image word at <address>, or stops with bad_term when the
  // address is outside the image.
  task fetch(input [15:0] address, input [4:0] wait_state);
    if (address < image_end) begin
      image_addr <= address[12:0];
      state      <= wait_state;
    end else begin
      finish(BAD_TERM, 16'd0);
    end
  endtask

  // The control node has the value (<first>, <second>).
  task give(input [15:0] first, input [15:0] second);
    value_first  <= first;
    value_second <= second;
    evaluating   <= 1'b0;
    state        <= STEP;
  endtask

  // Evaluates the node at <address> in <node_environment>.
  task enter(input [15:0] address);
    control     <= address;
    environment <= node_environment;
    evaluating  <= 1'b1;
    state       <= STEP;
  endtask

  // Pushes a frame for the control node, and evaluates its first part at
  // <offset>.
  task descend(input [15:0] kind, input [15:0] offset);
    if (!heap_has_room) begin
      finish(HEAP_FULL, 16'd0);
    end else begin
      push(kind, control, environment, STEP);
      control <= control + offset;
    end
  endtask

  // Writes the frame [kind, x, y, continuation] to the next cell, and makes
  // it the continuation.  The caller checks that the heap has room.
  task push(input [15:0] kind, input [15:0] x, input [15:0] y,
            input [4:0] then_state);
    write(kind, x, y, continuation, then_state);
    continuation <= next_cell;
  endtask

  // Writes four words to the next cell, then goes to <then_state>.
  task write(input [15:0] a, input [15:0] b, input [15:0] c, input [15:0] d,
             input [4:0] then_state);
    cell_words[0] <= a;
    cell_words[1] <= b;
    cell_words[2] <= c;
    cell_words[3] <= d;
    write_cell    <= next_cell;
    next_cell     <= next_cell + 16'd1;
    word_index    <= 2'd0;
    after_write   <= then_state;
    state         <= WRITE;
  endtask

  task finish(input [2:0] outcome, input [15:0] number);
    result <= outcome;
    value  <= number;
    done   <= 1'b1;
    busy   <= 1'b0;
    state  <= IDLE;
  endtask
endmodule
