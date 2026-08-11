/*
 * mkicon - turn a PNG into an AmigaOS Workbench icon (a .info file).
 *
 * A host build tool: reads a PNG, maps it to the 4-colour Workbench
 * palette, packs it into two planar bitplanes and writes a WBTOOL
 * DiskObject so the program shows up (and double-clicks to run) on
 * Workbench.  Output is big-endian m68k format regardless of host.
 *
 *   mkicon [--stack N] <image.png> <out.info>
 */
#include <png.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

/* DiskObject / Gadget / Image constants (workbench/workbench.h, intuition) */
#define WB_DISKMAGIC       0xE310
#define WB_DISKVERSION     1
#define WBTOOL             3
#define NO_ICON_POSITION   0x80000000
#define GFLG_GADGHCOMP     0x0000
#define GFLG_GADGIMAGE     0x0004
#define GTYP_BOOLGADGET    0x0001
#define ICON_DEPTH         2      /* two bitplanes = four colours */
#define DEFAULT_STACK      8192

/* The default 4-colour Workbench palette (pen 0 is the drawer background). */
static const uint8_t wb_pal[4][3] = {
    { 0xAA, 0xAA, 0xAA },   /* 0 grey  */
    { 0x00, 0x00, 0x00 },   /* 1 black */
    { 0xFF, 0xFF, 0xFF },   /* 2 white */
    { 0x66, 0x88, 0xBB },   /* 3 blue  */
};

static void put16(FILE *f, uint16_t v)
{
    fputc(v >> 8, f);
    fputc(v, f);
}

static void put32(FILE *f, uint32_t v)
{
    put16(f, v >> 16);
    put16(f, v);
}

/* nearest of the four palette pens for an RGBA pixel */
static int nearest_pen(uint8_t r, uint8_t g, uint8_t b, uint8_t a)
{
    int best = 0;
    long best_d = -1;
    int i;

    if (a < 128) {
        return 0;   /* transparent -> background pen */
    }
    for (i = 0; i < 4; i++) {
        long dr = r - wb_pal[i][0];
        long dg = g - wb_pal[i][1];
        long db = b - wb_pal[i][2];
        long d = dr * dr + dg * dg + db * db;

        if (best_d < 0 || d < best_d) {
            best_d = d;
            best = i;
        }
    }
    return best;
}

static uint8_t *read_png(const char *path, int *w, int *h)
{
    FILE *fp = fopen(path, "rb");
    png_structp png;
    png_infop info;
    png_bytep *rows;
    uint8_t *out;
    int y;

    if (!fp) {
        fprintf(stderr, "mkicon: cannot open %s\n", path);
        return NULL;
    }
    png = png_create_read_struct(PNG_LIBPNG_VER_STRING, NULL, NULL, NULL);
    info = png_create_info_struct(png);
    if (!png || !info || setjmp(png_jmpbuf(png))) {
        fprintf(stderr, "mkicon: %s is not a valid PNG\n", path);
        fclose(fp);
        return NULL;
    }
    png_init_io(png, fp);
    png_read_info(png, info);

    /* normalise everything to 8-bit RGBA */
    png_set_expand(png);
    png_set_strip_16(png);
    png_set_gray_to_rgb(png);
    png_set_filler(png, 0xFF, PNG_FILLER_AFTER);
    png_set_palette_to_rgb(png);
    png_read_update_info(png, info);

    *w = png_get_image_width(png, info);
    *h = png_get_image_height(png, info);
    out = malloc((size_t)*w * *h * 4);
    rows = malloc(sizeof(png_bytep) * *h);
    for (y = 0; y < *h; y++) {
        rows[y] = out + (size_t)y * *w * 4;
    }
    png_read_image(png, rows);
    png_read_end(png, NULL);

    free(rows);
    png_destroy_read_struct(&png, &info, NULL);
    fclose(fp);
    return out;
}

int main(int argc, char **argv)
{
    int stack = DEFAULT_STACK;
    const char *in, *out;
    uint8_t *rgba;
    int w, h, rowwords, plane, y, word;
    FILE *f;

    while (argc >= 2 && !strcmp(argv[1], "--stack")) {
        stack = atoi(argv[2]);
        argv += 2;
        argc -= 2;
    }
    if (argc != 3) {
        fprintf(stderr, "usage: mkicon [--stack N] <image.png> <out.info>\n");
        return 2;
    }
    in = argv[1];
    out = argv[2];

    rgba = read_png(in, &w, &h);
    if (!rgba) {
        return 1;
    }
    rowwords = (w + 15) / 16;

    f = fopen(out, "wb");
    if (!f) {
        fprintf(stderr, "mkicon: cannot write %s\n", out);
        free(rgba);
        return 1;
    }

    /* DiskObject */
    put16(f, WB_DISKMAGIC);
    put16(f, WB_DISKVERSION);
    /* embedded Gadget (44 bytes) */
    put32(f, 0);                                 /* NextGadget */
    put16(f, 0); put16(f, 0);                    /* Left/Top */
    put16(f, w); put16(f, h);                    /* Width/Height */
    put16(f, GFLG_GADGIMAGE | GFLG_GADGHCOMP);   /* Flags */
    put16(f, 0);                                 /* Activation */
    put16(f, GTYP_BOOLGADGET);                   /* GadgetType */
    put32(f, 1);                                 /* GadgetRender -> Image follows */
    put32(f, 0);                                 /* SelectRender (complement highlight) */
    put32(f, 0);                                 /* GadgetText */
    put32(f, 0);                                 /* MutualExclude */
    put32(f, 0);                                 /* SpecialInfo */
    put16(f, 0);                                 /* GadgetID */
    put32(f, 0);                                 /* UserData */
    fputc(WBTOOL, f);                            /* do_Type */
    fputc(0, f);                                 /* pad */
    put32(f, 0);                                 /* do_DefaultTool */
    put32(f, 0);                                 /* do_ToolTypes */
    put32(f, NO_ICON_POSITION);                  /* do_CurrentX */
    put32(f, NO_ICON_POSITION);                  /* do_CurrentY */
    put32(f, 0);                                 /* do_DrawerData */
    put32(f, 0);                                 /* do_ToolWindow */
    put32(f, stack);                             /* do_StackSize */

    /* Image header (GadgetRender was non-zero) */
    put16(f, 0); put16(f, 0);                    /* Left/Top */
    put16(f, w); put16(f, h);                    /* Width/Height */
    put16(f, ICON_DEPTH);                        /* Depth */
    put32(f, 1);                                 /* ImageData -> planes follow */
    fputc((1 << ICON_DEPTH) - 1, f);             /* PlanePick */
    fputc(0, f);                                 /* PlaneOnOff */
    put32(f, 0);                                 /* NextImage */

    /* planar bitmap: plane-major, word-aligned rows, MSB = leftmost pixel */
    for (plane = 0; plane < ICON_DEPTH; plane++) {
        for (y = 0; y < h; y++) {
            for (word = 0; word < rowwords; word++) {
                uint16_t bits = 0;
                int bit;

                for (bit = 0; bit < 16; bit++) {
                    int x = word * 16 + bit;
                    int pen;

                    if (x >= w) {
                        break;
                    }
                    pen = nearest_pen(rgba[(y * w + x) * 4 + 0],
                                      rgba[(y * w + x) * 4 + 1],
                                      rgba[(y * w + x) * 4 + 2],
                                      rgba[(y * w + x) * 4 + 3]);
                    if (pen & (1 << plane)) {
                        bits |= 1 << (15 - bit);
                    }
                }
                put16(f, bits);
            }
        }
    }

    fclose(f);
    free(rgba);
    return 0;
}
