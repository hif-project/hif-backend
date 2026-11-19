// Fixture for hif-backend#108.
//
// A shift by a constant came back as `({24'b0, s} >>> 32'b1)[7:0]`: verilog2hif
// widens the shifted operand to the 32 bits of the count and narrows the result
// back, and a part-select of a parenthesised expression is not Verilog. Every
// shape that reached that printer path is here - an operand of an addition,
// of a negation, of a conditional, an element of a concatenation, and a shift
// by a count that is not a constant, and two shifts and an unsigned operand
// in one sum, whose narrowing lands on the sum.
//
// The assertions are on the emitted text and on the output reparsing. Values
// are not compared, because signed ports are still printed without `signed`
// (#81), which would fail these for that defect.
module shift_part_select(
    input [7:0] a,
    input signed [7:0] s,
    input [2:0] n,
    input signed [3:0] t,
    input [3:0] u,
    output [7:0] sum,
    output signed [7:0] negated,
    output [7:0] chosen,
    output [7:0] joined,
    output [3:0] counted,
    output [7:0] many,
    output [15:0] wide_joined
);
    assign sum     = a + (s >>> 1);
    assign negated = -(s >>> 1);
    assign chosen  = n[0] ? (s >>> 1) : (a >> 1);
    assign joined  = {(t >>> 1), u};
    assign counted = (t >>> {n, u}) + u;
    assign many    = (s >>> n) + (t >>> 1) + u;
    assign wide_joined = {(a << 2), u};
endmodule
