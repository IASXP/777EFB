#include "staticDrawing.h"
#include <math.h>
#include <stdlib.h>
#include <time.h>
#include <string.h>
#include <stdio.h>




static void draw_png(cairo_t *cr, const char *path, double x, double y, double max_w, double max_h)
{
    cairo_surface_t *img = cairo_image_surface_create_from_png(path);
    if (cairo_surface_status(img) != CAIRO_STATUS_SUCCESS) {
        cairo_surface_destroy(img);
        return;
    }

    double w = cairo_image_surface_get_width(img);
    double h = cairo_image_surface_get_height(img);
    double s = fmin(max_w / w, max_h / h);

    cairo_save(cr);
    cairo_translate(cr, x, y);
    cairo_scale(cr, s, s);
    cairo_set_source_surface(cr, img, 0, 0);
    cairo_paint(cr);
    cairo_restore(cr);

    cairo_surface_destroy(img);
}


static void rounded_rect(cairo_t *cr, double x, double y, double w, double h, double r)
{
    // Clamp radius to sane range
    if (r > w * 0.5) r = w * 0.5;
    if (r > h * 0.5) r = h * 0.5;

    cairo_new_sub_path(cr);
    cairo_arc(cr, x + w - r, y + r,       r, -M_PI_2, 0);
    cairo_arc(cr, x + w - r, y + h - r,   r, 0, M_PI_2);
    cairo_arc(cr, x + r,     y + h - r,   r, M_PI_2, M_PI);
    cairo_arc(cr, x + r,     y + r,       r, M_PI, 3 * M_PI_2);
    cairo_close_path(cr);
}

static void draw_app_square(cairo_t *cr, double x, double y, double size)
{
    // iOS-style “app icon” corner radius ≈ 20–23% of size
    double r = size * 0.22;

    rounded_rect(cr, x, y, size, size, r);

    // style: thin stroke, no fill (change if you want)
    cairo_set_line_width(cr, 6.0);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_stroke(cr);
}

static inline void set_hex(cairo_t *cr, unsigned hex, double a)
{
    double r = ((hex >> 16) & 0xFF) / 255.0;
    double g = ((hex >> 8)  & 0xFF) / 255.0;
    double b = ( hex        & 0xFF) / 255.0;
    cairo_set_source_rgba(cr, r, g, b, a);
}

static void fill_round(cairo_t *cr, double x, double y, double w, double h, double r, unsigned hex, double a)
{
    rounded_rect(cr, x, y, w, h, r);
    set_hex(cr, hex, a);
    cairo_fill(cr);
}

static void stroke_round(cairo_t *cr, double x, double y, double w, double h, double r, double lw, unsigned hex, double a)
{
    rounded_rect(cr, x, y, w, h, r);
    cairo_set_line_width(cr, lw);
    set_hex(cr, hex, a);
    cairo_stroke(cr);
}

static void fill_vert_grad_round(cairo_t *cr, double x, double y, double w, double h, double r,
                                 unsigned top_hex, unsigned bot_hex, double a)
{
    rounded_rect(cr, x, y, w, h, r);
    cairo_pattern_t *g = cairo_pattern_create_linear(0, y, 0, y+h);
    double rt=((top_hex>>16)&0xFF)/255.0, gt=((top_hex>>8)&0xFF)/255.0, bt=(top_hex&0xFF)/255.0;
    double rb=((bot_hex>>16)&0xFF)/255.0, gb=((bot_hex>>8)&0xFF)/255.0, bb=(bot_hex&0xFF)/255.0;
    cairo_pattern_add_color_stop_rgba(g, 0.0, rt, gt, bt, a);
    cairo_pattern_add_color_stop_rgba(g, 1.0, rb, gb, bb, a);
    cairo_set_source(cr, g);
    cairo_fill(cr);
    cairo_pattern_destroy(g);
}

static void centered_baseline(cairo_t *cr, double box_x, double box_y, double box_w, double box_h,
                              double *cx, double *cy)
{
    cairo_font_extents_t fe; cairo_font_extents(cr, &fe);
    *cx = box_x + box_w/2.0;
    *cy = box_y + (box_h - fe.height)/2.0 + fe.ascent;
}


static void progress_bar(cairo_t *cr, double x, double y, double w, double h, double pct,
                         unsigned track_hex, unsigned fill_hex)
{
    fill_round(cr, x, y, w, h, h/2.0, track_hex, 1.0);
    double fw = fmax(0.0, fmin(1.0, pct)) * w;
    if (fw > 0.0) fill_round(cr, x, y, fw, h, h/2.0, fill_hex, 1.0);
}

static void led_dot(cairo_t *cr, double cx, double cy, double r, unsigned hex)
{
    cairo_arc(cr, cx, cy, r, 0, 2*M_PI);
    set_hex(cr, hex, 1.0);
    cairo_fill(cr);
}



static void draw_text(cairo_t *cr, const char *text, double x, double y, int align)
{
    cairo_text_extents_t extents;
    cairo_text_extents(cr, text, &extents);
    
    switch (align)
    {
        case 0: cairo_move_to(cr, x, y); break;
        case 1: cairo_move_to(cr, x - extents.width / 2, y); break;
        case 2: cairo_move_to(cr, x - extents.width, y); break;
        default: break;
    }
    cairo_show_text(cr, text);
}

static void pill_label(cairo_t *cr, double x, double y, double w, double h,
                       unsigned bg, unsigned fg, const char *text, double fs)
{
    fill_round(cr, x, y, w, h, h*0.5, bg, 1.0);
    cairo_select_font_face(cr, "BoeingEICAS", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, fs);
    set_hex(cr, fg, 1.0);
    double cx, cy; centered_baseline(cr, x, y, w, h, &cx, &cy);
    draw_text(cr, text, cx, cy, 1);
}


static void draw_label_in_box(cairo_t *cr, const char *text,
                              double box_x, double box_y, double box_w, double box_h,
                              double font_size)
{
    // Set your font (same family you already use)
    cairo_select_font_face(cr, "BoeingEICAS", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_NORMAL);
    cairo_set_font_size(cr, font_size);

    // Vertical center: place the baseline so the *visual* text centers in the box
    cairo_font_extents_t fe;
    cairo_font_extents(cr, &fe);
    double baseline_y = box_y + (box_h - fe.height) / 2.0 + fe.ascent;

    // Horizontal center via your draw_text align=1 (center)
    draw_text(cr, text, box_x + box_w / 2.0, baseline_y, 1);
}

static void draw_app_square_with_label(cairo_t *cr, double x, double y, double size, const char *label)
{
    double r = size * 0.22;
    double stroke_w = fmax(4.0, size * 0.006);

    // White fill + black stroke
    rounded_rect(cr, x, y, size, size, r);
    cairo_set_source_rgb(cr, 1, 1, 1);
    cairo_fill_preserve(cr);
    cairo_set_line_width(cr, stroke_w);
    cairo_set_source_rgb(cr, 0, 0, 0);
    cairo_stroke(cr);

    // Label (scaled to fit nicely)
    cairo_set_source_rgb(cr, 0, 0, 0);
    draw_label_in_box(cr, label, x, y, size, size, size * 0.24);
}

void draw_bg(cairo_t *cr, double x, double y)
{
    (void)x; (void)y;

    const double W = 1365.0;
    const double H = 1045.0;

    /* Background vertical gradient */
    cairo_pattern_t *bg = cairo_pattern_create_linear(0, 0, 0, H);
    cairo_pattern_add_color_stop_rgb(bg, 0.00, 0.06, 0.19, 0.44);  /* ~#10306F */
    cairo_pattern_add_color_stop_rgb(bg, 1.00, 0.10, 0.36, 0.70);  /* ~#1A5BAF */
    cairo_set_source(cr, bg);
    cairo_paint(cr);
    cairo_pattern_destroy(bg);

    /* Top status bar */
    double sb_h = 56;
    fill_vert_grad_round(cr, 24, 16, W-48, sb_h, 18, 0x1F4E9C, 0x1A5BAF, 0.35);

    cairo_select_font_face(cr, "BoeingEICAS", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 28);
    set_hex(cr, 0xFFFFFF, 0.95);
    draw_text(cr, "9:41z", W/2.0, 16 + sb_h/2.0 + 10, 1);

    /* Right-side indicators */
    pill_label(cr, W-48-230, 16+10, 70, 28, 0x1C65F2, 0xFFFFFF, "69FPS", 16);
    fill_round(cr, W-48-150, 16+10, 28, 28, 14, 0x2596FF, 1.0);
    fill_round(cr, W-48-112, 16+10, 28, 28, 14, 0xFFA31A, 1.0);
    fill_round(cr, W-48-74,  16+10, 28, 28, 14, 0x19C37D, 1.0);
    stroke_round(cr, W-48-74+6, 16+10+6, 28-12, 28-12, 6, 2.5, 0x0F2C4C, 0.9);
    fill_round(cr,   W-48-74+9, 16+10+9, 28-18, 28-18, 4, 0x19C37D, 1.0);

    /* Main paddings */
    double padX = 48, padY = 96;

    /* Left column — Aircraft card */
    double ac_x = padX, ac_y = padY+24, ac_w = 360, ac_h = 220;
    fill_round(cr, ac_x, ac_y, ac_w, ac_h, 26, 0x181133, 0.85);
    set_hex(cr, 0xFFFFFF, 1.0);
    cairo_set_font_size(cr, 26);
    draw_text(cr, "BOEING 777-300ER", ac_x+24, ac_y+44, 0);
    cairo_set_font_size(cr, 18);
    draw_text(cr, "MSN:", ac_x+24, ac_y+88, 0);
    draw_text(cr, "42334", ac_x+ac_w-24, ac_y+88, 2);
    draw_text(cr, "ver:", ac_x+24, ac_y+128, 0);
    draw_text(cr, "0.69", ac_x+ac_w-24, ac_y+128, 2);
    set_hex(cr, 0xFFFFFF, 0.7); cairo_set_line_width(cr, 6);
    cairo_move_to(cr, ac_x+24, ac_y+ac_h-56); cairo_line_to(cr, ac_x+ac_w-24, ac_y+ac_h-56); cairo_stroke(cr);
    set_hex(cr, 0xFFFFFF, 0.9); cairo_set_font_size(cr, 18);
    draw_text(cr, "BOEING", ac_x+24, ac_y+ac_h-22, 0);

    /* Left column — Weather card */
    double wx_x = padX, wx_y = ac_y + ac_h + 28, wx_w = 360, wx_h = 260;
    fill_vert_grad_round(cr, wx_x, wx_y, wx_w, wx_h, 36, 0x59C7E8, 0x2E8FCA, 1.0);
    set_hex(cr, 0xFFFFFF, 1.0);
    cairo_set_font_size(cr, 44); draw_text(cr, "12:41", wx_x+24, wx_y+64, 0);
    cairo_set_font_size(cr, 16); draw_text(cr, "Local Time", wx_x+24+96, wx_y+64-22, 0);
    cairo_set_font_size(cr, 28); draw_text(cr, "St Petersburg", wx_x+24, wx_y+120, 0);
    draw_text(cr, "27°", wx_x+wx_w-24, wx_y+120, 2);
    cairo_set_font_size(cr, 24); draw_text(cr, "Dry", wx_x+24, wx_y+160, 0);
    cairo_set_font_size(cr, 22); draw_text(cr, "QNH1015", wx_x+24, wx_y+200, 0);
    draw_text(cr, "270/15", wx_x+24, wx_y+232, 0);

    /* Top right route strip */
    double rt_x = padX + ac_w + 40, rt_y = padY+24, rt_w = W - rt_x - padX, rt_h = 120;
    fill_round(cr, rt_x, rt_y, rt_w, rt_h, 32, 0x6EB4FF, 0.95);
    set_hex(cr, 0x0E2550, 1.0);
    cairo_set_font_size(cr, 40); draw_text(cr, "ULLI-OMDB", rt_x+26, rt_y+58, 0);
    pill_label(cr, rt_x + rt_w - 130, rt_y + 18, 110, 40, 0x2E2F36, 0xFFFFFF, "EK176", 20);
    set_hex(cr, 0x0E2550, 0.9); cairo_set_font_size(cr, 22);
    draw_text(cr, "A6-ECX", rt_x + rt_w - 120, rt_y + 88, 0);
    cairo_set_font_size(cr, 22);
    draw_text(cr, "Flying Over Kazakhstan", rt_x+26, rt_y+92, 0);
    progress_bar(cr, rt_x+26, rt_y+rt_h-18, rt_w-52, 10, 0.62, 0x2C60B8, 0x28E35C);

    /* Right big control panel */
    double pnl_x = rt_x, pnl_y = rt_y + rt_h + 28, pnl_w = rt_w, pnl_h = H - pnl_y - 120;
    fill_round(cr, pnl_x, pnl_y, pnl_w, pnl_h, 36, 0x081A35, 0.85);

    double gpad = 24, tile = 98, gap = 22;

    // Row 1: GPU label + bar
    fill_round(cr, pnl_x+gpad, pnl_y+gpad, 80, 48, 14, 0x121826, 1.0);
    set_hex(cr, 0xFFFFFF, 1.0); cairo_set_font_size(cr, 22);
    draw_text(cr, "GPU", pnl_x+gpad+40, pnl_y+gpad+32, 1);
    progress_bar(cr, pnl_x+gpad, pnl_y+gpad+58, 120, 10, 1.0, 0x1F2C46, 0x28E35C);

    // Row 1 buttons
    double bx = pnl_x+gpad+160, by = pnl_y+gpad;
    fill_round(cr, bx, by, tile, tile, 18, 0x2A2F3A, 1.0);
    pill_label(cr, bx+14, by+tile-34, tile-28, 26, 0x19C37D, 0x0B1F1A, "PUSH", 16);

    bx += tile + gap;
    fill_round(cr, bx, by, tile, tile, 18, 0x2A2F3A, 1.0);
    set_hex(cr, 0x28E35C, 1.0); cairo_set_font_size(cr, 22);
    draw_text(cr, "DOOR", bx+tile/2.0, by+tile/2.0+8, 1);
    led_dot(cr, bx+tile-14, by+14, 7.5, 0xFF3B30);

    bx += tile + gap;
    fill_round(cr, bx, by, tile, tile, 18, 0x6FA6FF, 1.0);
    set_hex(cr, 0x0E2550, 1.0); cairo_set_font_size(cr, 20);
    draw_text(cr, "AVITAB", bx+tile/2.0, by+tile/2.0+6, 1);

    // Row 2: ASU label + bar and 3 empty tiles
    double r2y = by + tile + 28;
    fill_round(cr, pnl_x+gpad, r2y, 80, 48, 14, 0x121826, 1.0);
    set_hex(cr, 0xFFFFFF, 1.0); cairo_set_font_size(cr, 22);
    draw_text(cr, "ASU", pnl_x+gpad+40, r2y+32, 1);
    progress_bar(cr, pnl_x+gpad, r2y+58, 120, 10, 1.0, 0x1F2C46, 0x28E35C);

    bx = pnl_x+gpad+160; by = r2y;
    for (int i=0;i<3;i++) { fill_round(cr, bx, by, tile, tile, 18, 0x6FA6FF, 1.0); bx += tile + gap; }

    /* Bottom-left small gear */
    double gx = padX-6, gy = H-72;
    fill_round(cr, gx, gy, 44, 44, 12, 0x0C2A58, 0.7);
    cairo_save(cr);
    cairo_translate(cr, gx+22, gy+22);
    set_hex(cr, 0xFFFFFF, 0.9); cairo_set_line_width(cr, 3);
    for (int i=0;i<8;i++) { cairo_move_to(cr, 0, 0); cairo_line_to(cr, 14, 0); cairo_rotate(cr, M_PI/4.0); cairo_stroke(cr); }
    cairo_arc(cr, 0, 0, 6, 0, 2*M_PI); cairo_stroke(cr);
    cairo_restore(cr);

    /* Bottom-right logo */
    cairo_select_font_face(cr, "BoeingEICAS", CAIRO_FONT_SLANT_NORMAL, CAIRO_FONT_WEIGHT_BOLD);
    cairo_set_font_size(cr, 40); set_hex(cr, 0x4AA0FF, 0.35); draw_text(cr, "STRATOSPHERE", W-420, H-58, 0);
    cairo_set_font_size(cr, 44); set_hex(cr, 0x5C6BFF, 0.65); draw_text(cr, "STUDIOS",      W-420, H-18, 0);
    cairo_set_font_size(cr, 44); set_hex(cr, 0x00E27B, 0.90); draw_text(cr, "777",          W-180, H-18, 0);
}

void draw_blue_bg(cairo_t *cr, double x, double y)
{
    draw_png(cr,"/Users/irfansiddiqui/Documents/777EFB/ref/vii/Reference Prototype Design Images/backgroundstratobase.png", 0, 0, 1365, 1045);

}