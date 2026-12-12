
`timescale 1ns / 1ps

module vga_controller #(
    // Horizontal timing
    parameter integer H_VISIBLE = 640,
    parameter integer H_FRONT   = 16,
    parameter integer H_SYNC    = 96,
    parameter integer H_BACK    = 48,

    // Vertical timing
    parameter integer V_VISIBLE = 480,
    parameter integer V_FRONT   = 10,
    parameter integer V_SYNC    = 2,
    parameter integer V_BACK    = 33,

    // Counter widths
    parameter integer H_BITS = 10,
    parameter integer V_BITS = 10
)(
    input wire Pxl_clk,
    input wire Rst,

    // Pixel coordinates
    output reg [H_BITS-1:0] PX,
    output reg [V_BITS-1:0] PY,

    // Synchronization outputs
    output wire HS,
    output wire VS,
    output wire VDE
);

    // ------------------------------------------------
    // 1. Calculate total timing
    // ------------------------------------------------

    localparam integer H_TOTAL =
        H_VISIBLE + H_FRONT + H_SYNC + H_BACK;

    localparam integer V_TOTAL =
        V_VISIBLE + V_FRONT + V_SYNC + V_BACK;

    // ------------------------------------------------
    // 2. Terminal count detection
    // ------------------------------------------------

    wire H_TC = (PX == H_TOTAL - 1);
    wire V_TC = (PY == V_TOTAL - 1);

    // ------------------------------------------------
    // 3. Horizontal counter
    // ------------------------------------------------

    always @(posedge Pxl_clk) begin
        if (Rst)
            PX <= 0;
        else if (H_TC)
            PX <= 0;
        else
            PX <= PX + 1'b1;
    end

    // ------------------------------------------------
    // 4. Vertical counter
    // ------------------------------------------------

    always @(posedge Pxl_clk) begin
        if (Rst)
            PY <= 0;
        else if (H_TC) begin
            if (V_TC)
                PY <= 0;
            else
                PY <= PY + 1'b1;
        end
    end

    // ------------------------------------------------
    // 5. Horizontal sync (active low)
    // ------------------------------------------------

    assign HS = ~(
        (PX >= H_VISIBLE + H_FRONT) &&
        (PX < H_VISIBLE + H_FRONT + H_SYNC)
    );

    // ------------------------------------------------
    // 6. Vertical sync (active low)
    // ------------------------------------------------

    assign VS = ~(
        (PY >= V_VISIBLE + V_FRONT) &&
        (PY < V_VISIBLE + V_FRONT + V_SYNC)
    );

    // ------------------------------------------------
    // 7. Video display enable
    // ------------------------------------------------

    assign VDE =
        (PX < H_VISIBLE) &&
        (PY < V_VISIBLE);

endmodule
