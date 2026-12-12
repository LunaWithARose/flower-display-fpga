`timescale 1ns / 1ps
//////////////////////////////////////////////////////////////////////////////////
// Company: 
// Engineer: 
// 
// Create Date: 11/26/2026 08:47:07 PM
// Design Name: 
// Module Name: char_rom
// Project Name: 
// Target Devices: 
// Tool Versions: 
// Description: 
// 
// Dependencies: 
// 
// Revision:
// Revision 0.01 - File Created
// Additional Comments:
// 
//////////////////////////////////////////////////////////////////////////////////


`timescale 1ns / 1ps

// 128-character, 8x16 ASCII character ROM.
// Each character occupies 16 consecutive bytes in font8x16.mem.
// Bit 7 of row_data is the leftmost pixel; bit 0 is the rightmost.
//
// Load font8x16.mem into the Vivado project and ensure it is included
// in the synthesis/simulation sources. The $readmemh path may need to
// be adjusted to match your project structure.

module char_rom (
    input  wire [6:0] char_code,
    input  wire [3:0] row,
    output reg  [7:0] row_data
);

    reg [7:0] font_mem [0:2047];
    wire [10:0] address;

    assign address = {char_code, row};

    initial begin
        $readmemh("font8x16.mem", font_mem);
    end

    always @(*) begin
        row_data = font_mem[address];
    end

endmodule
