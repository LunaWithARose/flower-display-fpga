`timescale 1ns / 1ps

module vga_wrapper(
    input wire clk,
    input wire [0:0] btn,

    // Native BRAM Port B interface
    output wire        bram_clk,
    output wire        bram_en,
    output wire [31:0] bram_addr,
    input  wire [31:0] bram_data,

    // HDMI outputs
    output wire hdmi_clk_n,
    output wire hdmi_clk_p,
    output wire [2:0] hdmi_tx_n,
    output wire [2:0] hdmi_tx_p
);

    // ------------------------------------------------
    // 1. Reset and clocks
    // ------------------------------------------------

    wire rst = btn[0];

    wire clk_25MHz;
    wire clk_125MHz;
    wire locked;

    wire video_rst = rst | ~locked;

    // ------------------------------------------------
    // 2. VGA timing signals
    // ------------------------------------------------

    wire hsync;
    wire vsync;
    wire vde;

    wire [9:0] x_pix;
    wire [9:0] y_pix;

    // ------------------------------------------------
    // 3. RGB signals
    // ------------------------------------------------

    wire [3:0] red_in;
    wire [3:0] green_in;
    wire [3:0] blue_in;

    wire hsync_rendered;
    wire vsync_rendered;
    wire vde_rendered;

    // ------------------------------------------------
    // 4. BRAM address
    // ------------------------------------------------

    wire [11:0] cell_addr;

    // Convert 32-bit word index to byte address.
    assign bram_addr = {18'b0, cell_addr, 2'b00};

    assign bram_clk = clk_25MHz;
    assign bram_en  = 1'b1;

    // ------------------------------------------------
    // 5. Clock Wizard
    // ------------------------------------------------

    clk_wiz_0 clk_wiz (
        .clk_out1(clk_25MHz),
        .clk_out2(clk_125MHz),
        .reset(rst),
        .locked(locked),
        .clk_in1(clk)
    );

    // ------------------------------------------------
    // 6. VGA timing generator
    // ------------------------------------------------

    vga_controller #(
        .H_VISIBLE(640),
        .H_FRONT(16),
        .H_SYNC(96),
        .H_BACK(48),

        .V_VISIBLE(480),
        .V_FRONT(10),
        .V_SYNC(2),
        .V_BACK(33),

        .H_BITS(10),
        .V_BITS(10)
    ) vga (
        .Pxl_clk(clk_25MHz),
        .Rst(video_rst),

        .PX(x_pix),
        .PY(y_pix),

        .HS(hsync),
        .VS(vsync),
        .VDE(vde)
    );

    // ------------------------------------------------
    // 7. Text renderer
    // ------------------------------------------------

    text_renderer #(
        .H_RES(640),
        .V_RES(480),
        .COLS(80),
        .ROWS(30)
    ) renderer (
        .pix_clk(clk_25MHz),
        .rst(video_rst),

        .pixel_x(x_pix),
        .pixel_y(y_pix),

        .hsync_in(hsync),
        .vsync_in(vsync),
        .vde_in(vde),

        .cell_addr(cell_addr),
        .cell_data(bram_data),

        .red(red_in),
        .green(green_in),
        .blue(blue_in),

        .hsync_out(hsync_rendered),
        .vsync_out(vsync_rendered),
        .vde_out(vde_rendered)
    );

    // ------------------------------------------------
    // 8. HDMI transmitter
    // ------------------------------------------------

    hdmi_tx_0 vga_to_hdmi (
        .pix_clk(clk_25MHz),
        .pix_clkx5(clk_125MHz),
        .pix_clk_locked(locked),
        .rst(video_rst),

        .red(red_in),
        .green(green_in),
        .blue(blue_in),

        .hsync(hsync_rendered),
        .vsync(vsync_rendered),
        .vde(vde_rendered),

        .aux0_din(4'b0),
        .aux1_din(4'b0),
        .aux2_din(4'b0),
        .ade(1'b0),

        .TMDS_CLK_P(hdmi_clk_p),
        .TMDS_CLK_N(hdmi_clk_n),

        .TMDS_DATA_P(hdmi_tx_p),
        .TMDS_DATA_N(hdmi_tx_n)
    );

endmodule