
`timescale 1ns / 1ps

module text_renderer #(
    parameter integer H_RES = 640,
    parameter integer V_RES = 480,
    parameter integer COLS  = 80,
    parameter integer ROWS  = 30
)(
    input wire pix_clk,
    input wire rst,

    // VGA pixel coordinates and timing
    input wire [9:0] pixel_x,
    input wire [9:0] pixel_y,

    input wire hsync_in,
    input wire vsync_in,
    input wire vde_in,

    // BRAM interface
    output wire [11:0] cell_addr,
    input wire [31:0] cell_data,

    // RGB output
    output wire [3:0] red,
    output wire [3:0] green,
    output wire [3:0] blue,

    // Delayed video timing
    output wire hsync_out,
    output wire vsync_out,
    output wire vde_out
);

    // ------------------------------------------------
    // 1. Character coordinates
    // ------------------------------------------------
    wire [6:0] column = pixel_x[9:3];
    wire [4:0] text_row = pixel_y[8:4];
    
    wire [2:0] glyph_x = pixel_x[2:0];
    wire [3:0] glyph_y = pixel_y[3:0];
    
    wire in_bounds =
        (pixel_x < 640) &&
        (pixel_y < 480) &&
        (column < 80) &&
        (text_row < 30);

    wire [11:0] calculated_addr =
    text_row * 12'd80 + column;

    assign cell_addr =
        in_bounds ? calculated_addr : 12'd0;
    // ------------------------------------------------
    // 2. Pipeline pixel coordinates and video timing
    // ------------------------------------------------

    reg [2:0] glyph_x_d;
    reg [3:0] glyph_y_d;

    reg hsync_d;
    reg vsync_d;
    reg vde_d;
    reg in_bounds_d;

    always @(posedge pix_clk) begin
        if (rst) begin
            glyph_x_d   <= 3'd0;
            glyph_y_d   <= 4'd0;

            hsync_d     <= 1'b1;
            vsync_d     <= 1'b1;
            vde_d       <= 1'b0;
            in_bounds_d <= 1'b0;
        end
        else begin
            glyph_x_d   <= glyph_x;
            glyph_y_d   <= glyph_y;

            hsync_d     <= hsync_in;
            vsync_d     <= vsync_in;
            vde_d       <= vde_in;
            in_bounds_d <= in_bounds;
        end
    end

    // ------------------------------------------------
    // 3. Extract character and colors from BRAM
    // ------------------------------------------------

    wire [7:0] character_code = cell_data[7:0];

    wire [11:0] foreground = cell_data[19:8];
    wire [11:0] background = cell_data[31:20];

    // ------------------------------------------------
    // 4. Character font ROM
    // ------------------------------------------------

    wire [7:0] font_row;

    char_rom font (
        .char_code(character_code[6:0]),
        .row(glyph_y_d),
        .row_data(font_row)
    );

    // Font bit 7 is the leftmost pixel
    wire glyph_pixel = font_row[7 - glyph_x_d];

    // ------------------------------------------------
    // 5. Select foreground or background color
    // ------------------------------------------------

    wire [11:0] selected_color =
        glyph_pixel ? foreground : background;

    assign red =
        (vde_d && in_bounds_d) ? selected_color[11:8] : 4'h0;

    assign green =
        (vde_d && in_bounds_d) ? selected_color[7:4] : 4'h0;

    assign blue =
        (vde_d && in_bounds_d) ? selected_color[3:0] : 4'h0;

    // ------------------------------------------------
    // 6. Delayed synchronization outputs
    // ------------------------------------------------

    assign hsync_out = hsync_d;
    assign vsync_out = vsync_d;
    assign vde_out   = vde_d;

endmodule

