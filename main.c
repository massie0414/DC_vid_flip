/*
    DC_vid_flip - KallistiOS vid_flip() sample for Dreamcast

    Draws an animated scene straight into the framebuffer (no PVR/3D) and
    uses the multi-buffered video mode with vid_flip() so that the frame
    being drawn is never the one being shown.

    Controls:
      A      : toggle vid_flip ON / OFF
               ON  = draw to the back buffer, then vid_flip(-1) to show it
               OFF = draw straight into the buffer that is on screen
                     (you will see flicker/tearing while it is redrawn)
      START  : exit
*/

#include <kos.h>
#include <stdbool.h>
#include <stdint.h>

#define SCREEN_W 640
#define SCREEN_H 480

#define BOX_SIZE    64
#define BOX_COUNT   6

typedef struct {
    int x, y;
    int dx, dy;
    uint16_t color;
} box_t;

static inline uint16_t rgb565(uint8_t r, uint8_t g, uint8_t b) {
    return (uint16_t)(((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3));
}

/* Fill a rectangle in the current drawing buffer (vram_s). */
static void fill_rect(int x, int y, int w, int h, uint16_t color) {
    int i, j;

    if(x < 0) { w += x; x = 0; }
    if(y < 0) { h += y; y = 0; }
    if(x + w > SCREEN_W) w = SCREEN_W - x;
    if(y + h > SCREEN_H) h = SCREEN_H - y;
    if(w <= 0 || h <= 0) return;

    for(j = 0; j < h; j++) {
        uint16_t *row = vram_s + (y + j) * SCREEN_W + x;
        for(i = 0; i < w; i++)
            row[i] = color;
    }
}

/*  Flycast workaround.
    Flycast only refreshes a framebuffer-direct screen (no PVR rendering)
    when it sees a write to the framebuffer that is being displayed.
    After vid_flip() the new front buffer was written *before* it became
    the displayed one, so Flycast would keep showing a black screen.
    Re-writing one pixel of the displayed buffer with its own value tells
    Flycast to refresh. On real hardware this is harmless. */
static void touch_display_buffer(void) {
    volatile uint16_t *disp =
        (volatile uint16_t *)(0xa5000000 | vid_get_start(-1));
    disp[0] = disp[0];
}

/* Draw text into the current drawing buffer (vram_s). */
#define draw_text(x, y, ...) \
    bfont_draw_str_fmt(vram_s + (y) * SCREEN_W + (x), SCREEN_W, true, __VA_ARGS__)

static void update_boxes(box_t *boxes) {
    int i;

    for(i = 0; i < BOX_COUNT; i++) {
        box_t *b = &boxes[i];

        b->x += b->dx;
        b->y += b->dy;

        if(b->x < 0)                   { b->x = 0;                    b->dx = -b->dx; }
        if(b->x > SCREEN_W - BOX_SIZE) { b->x = SCREEN_W - BOX_SIZE;  b->dx = -b->dx; }
        if(b->y < 80)                  { b->y = 80;                   b->dy = -b->dy; }
        if(b->y > SCREEN_H - BOX_SIZE) { b->y = SCREEN_H - BOX_SIZE;  b->dy = -b->dy; }
    }
}

static void draw_frame(const box_t *boxes, bool use_flip, uint32_t frame) {
    int i;

    /* Clear the buffer vram_s currently points at. */
    vid_clear(16, 16, 48);

    /* A scrolling stripe makes tearing easy to notice. */
    fill_rect(0, 80 + (int)(frame * 4 % (SCREEN_H - 80 - 8)), SCREEN_W, 8,
              rgb565(80, 80, 120));

    for(i = 0; i < BOX_COUNT; i++)
        fill_rect(boxes[i].x, boxes[i].y, BOX_SIZE, BOX_SIZE, boxes[i].color);

    draw_text(16, 8, "KallistiOS vid_flip() sample  frame:%lu",
              (unsigned long)frame);
    draw_text(16, 8 + BFONT_HEIGHT,
              "vid_flip: %s  FB %u/%u  [A] toggle  [START] exit",
              use_flip ? "ON " : "OFF",
              (unsigned)vid_mode->fb_curr, (unsigned)vid_mode->fb_count);
}

int main(int argc, char **argv) {
    box_t boxes[BOX_COUNT];
    bool use_flip = true;
    uint32_t prev_buttons = 0;
    uint32_t frame = 0;
    int i;

    (void)argc;
    (void)argv;

    /* 640x480 RGB565 with several framebuffers in VRAM. */
    vid_set_mode(DM_640x480 | DM_MULTIBUFFER, PM_RGB565);
    printf("vid_flip sample: %u framebuffers\n", (unsigned)vid_mode->fb_count);

    for(i = 0; i < BOX_COUNT; i++) {
        boxes[i].x = 40 + i * 90;
        boxes[i].y = 100 + i * 40;
        boxes[i].dx = (i % 2) ? 5 + i : -(4 + i);
        boxes[i].dy = (i % 3) ? 3 + i : -(3 + i);
        boxes[i].color = rgb565((uint8_t)(255 - i * 30),
                                (uint8_t)(60 + i * 35),
                                (uint8_t)(i * 45));
    }

    for(;;) {
        uint32_t buttons = 0, pressed;
        maple_device_t *cont = maple_enum_type(0, MAPLE_FUNC_CONTROLLER);

        if(cont) {
            cont_state_t *st = (cont_state_t *)maple_dev_status(cont);
            if(st)
                buttons = st->buttons;
        }

        pressed = buttons & ~prev_buttons;
        prev_buttons = buttons;

        if(pressed & CONT_START)
            break;

        if(pressed & CONT_A) {
            use_flip = !use_flip;
            printf("vid_flip %s\n", use_flip ? "ON" : "OFF");

            /* Back to double buffering: point vram_s at the buffer after
               the displayed one again (this is what vid_flip does too). */
            if(use_flip)
                vid_set_vram(vid_get_start((vid_mode->fb_curr + 1) %
                                           vid_mode->fb_count));
        }

        update_boxes(boxes);

        if(use_flip) {
            /* vram_s points at the back buffer (set by the last vid_flip). */
            draw_frame(boxes, use_flip, frame);

            /* Wait for vertical blank, then show the buffer we just drew.
               vid_flip(-1) displays the next framebuffer and moves
               vram_s / vram_l to the one after it. */
            vid_waitvbl();
            vid_flip(-1);

            touch_display_buffer();
        }
        else {
            /* Point vram_s at the buffer that is currently displayed and
               draw into it while it is being shown. */
            vid_set_vram(vid_get_start(-1));
            vid_waitvbl();
            draw_frame(boxes, use_flip, frame);
        }

        frame++;
    }

    printf("vid_flip sample: exit\n");
    return 0;
}
