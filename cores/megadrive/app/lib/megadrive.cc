// SPDX-License-Identifier: GPL-3.0-or-later
// Made from the example core's file (cores/example/app/lib/example.cc). Owned by this core, yours to change; it is not part of the host contract.
// What this file fixes: a picture of W x H = 320 x 224 RGB565 pixels, rows of W x 2 bytes packed (the host's stride, the same numbers as app/desc.toml [video] w and h
// and the frame writer's COLS and LINES).
//
// The code of the Megadrive core (the library `megadrive` of app/sdk.toml, the hooks desc.toml names): the core hooks, two operations and one state.
//   megadrive.save     the picture on the screen as a BMP file shot_NNN.bmp in the core's folder
// The registers are named by the driver table the SDK generates from gateware.toml (DRV_<block>_<property>_ADDR), relative to the core window.
#include <stddef.h>
#include <stdint.h>
#include <string.h>
#include "libapi.h"
#include "libfmt.h"
#include "core_hooks.h"
#include "drvtab.h"
#include "bmp.h"
#include "boot.h"
#include "pad.h"
#include "zipcart.h"
#include <stdio.h>

namespace {

const LibApi *g_api;
bool g_loaded;

enum { W = 320, H = 224, ROW = W * 2, DDR_WINDOW = 0x01000000, CART_MAX = 4 * 1024 * 1024, CHUNK = 4096, SMD_BLK = 16384 };
uint8_t g_file[BMP565_HEADER + ROW * H];
char g_frames[16];

uint32_t reg(uint32_t addr) { return addr - DRV_ident_ADDR; }

uint32_t rd32(uint32_t addr)
{
    uint32_t v = 0;
    for (int i = 3; i >= 0; i--) {
        v = (v << 8) | g_api->io->rd(reg(addr) + (uint32_t)i);
    }
    return v;
}

int fail(OpOut &o, const char *why)
{
    int p = 0;
    str_add(o.msg, o.msglen, &p, why);
    return OPE_FAILED;
}

bool ext_is(const char *path, const char *ext)
{
    int np = 0, ne = 0;
    while (path[np]) np++;
    while (ext[ne]) ne++;
    if (np < ne) return false;
    for (int i = 0; i < ne; i++) {
        char a = path[np - ne + i], b = ext[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a - 'A' + 'a');
        if (a != b) return false;
    }
    return true;
}

void swap16(uint8_t *p, uint32_t n)
{
    for (uint32_t i = 0; i + 1 < n; i += 2) {
        uint8_t t = p[i];
        p[i] = p[i + 1];
        p[i + 1] = t;
    }
}

bool looks_sega(const uint8_t *p)
{
    return p[0] == 'S' && p[1] == 'E' && p[2] == 'G' && p[3] == 'A';
}

void pad_cart(uint32_t off)
{
    static uint8_t ff[CHUNK];
    memset(ff, 0xFF, CHUNK);
    while (off < CART_MAX) {
        uint32_t n = CART_MAX - off;
        if (n > CHUNK) n = CHUNK;
        g_api->io->ddr_write(off, ff, n);
        off += n;
    }
}

void detect_layout(const uint8_t *probe, uint32_t pn, uint32_t sz, uint32_t *skip, bool *smd, bool *swapped)
{
    *skip = 0;
    *smd = false;
    *swapped = false;
    if ((sz & 0x3FFFu) == 0x200u) {
        *skip = 512;
        if (pn > 9 && probe[8] == 0xAA && probe[9] == 0xBB) {
            *smd = true;
        }
    }
    if (!*smd && *skip + 0x104u <= pn && looks_sega(probe + *skip + 0x100)) {
        *swapped = false;
    } else if (!*smd && *skip + 0x104u <= pn && probe[*skip + 0x100] == 'E' && probe[*skip + 0x101] == 'S' &&
               probe[*skip + 0x102] == 'A' && probe[*skip + 0x103] == 'G') {
        *swapped = true;
    } else if (!*smd && *skip != 0 && ((sz - *skip) % (2u * SMD_BLK)) == 0) {
        *smd = true;
    }
}

uint32_t write_cart_mem(const uint8_t *rom, uint32_t sz, uint32_t skip, bool smd, bool swapped)
{
    uint32_t dst = 0;
    if (smd) {
        static uint8_t even[SMD_BLK], odd[SMD_BLK], mix[2 * SMD_BLK];
        uint32_t src = skip;
        while (src < sz && dst < CART_MAX) {
            uint32_t ne = sz - src;
            if (ne > SMD_BLK) ne = SMD_BLK;
            memset(even, 0xFF, SMD_BLK);
            memcpy(even, rom + src, ne);
            src += ne;
            uint32_t no = 0;
            memset(odd, 0xFF, SMD_BLK);
            if (src < sz) {
                no = sz - src;
                if (no > SMD_BLK) no = SMD_BLK;
                memcpy(odd, rom + src, no);
                src += no;
            }
            for (uint32_t i = 0; i < SMD_BLK; i++) {
                mix[2 * i] = even[i];
                mix[2 * i + 1] = odd[i];
            }
            if (swapped) swap16(mix, 2 * SMD_BLK);
            uint32_t n = 2 * SMD_BLK;
            if (dst + n > CART_MAX) n = CART_MAX - dst;
            g_api->io->ddr_write(dst, mix, n);
            dst += n;
        }
        return dst;
    }
    static uint8_t chunk[CHUNK];
    uint32_t src = skip;
    while (src < sz && dst < CART_MAX) {
        uint32_t n = sz - src;
        if (n > CHUNK) n = CHUNK;
        if (dst + n > CART_MAX) n = CART_MAX - dst;
        memcpy(chunk, rom + src, n);
        if (swapped) swap16(chunk, n);
        g_api->io->ddr_write(dst, chunk, n);
        src += n;
        dst += n;
    }
    return dst;
}

int finish_load(CoreCtx *c, OpOut &o, const char *path, uint32_t dst)
{
    pad_cart(dst);
    g_loaded = true;
    if (c) c->program_loaded = true;
    g_api->io->wr(reg(DRV_pad_cart_go_ADDR), 1);
    if (c && boot_finish(c, o.msg, o.msglen)) {
        return OPE_FAILED;
    }
    int q = 0;
    str_add(o.msg, o.msglen, &q, "Loaded ");
    str_add(o.msg, o.msglen, &q, path);
    return OPE_OK;
}

int load_rom(CoreCtx *c, const OpArgs &a, OpOut &o)
{
    if (!g_api->io || !g_api->fs) {
        return fail(o, "No register window or file service");
    }
    const char *path = a.s(0);
    bool zip = path && ext_is(path, ".zip");
    if (!path || (!zip && !ext_is(path, ".bin") && !ext_is(path, ".gen") && !ext_is(path, ".md"))) {
        return fail(o, "A cartridge is a .bin, a .gen, a .md, or a .zip");
    }
    uint64_t sz = 0;
    bool isdir = false;
    if (!g_api->fs->stat(path, &sz, &isdir) || isdir || sz == 0) {
        return fail(o, "The file is missing or empty");
    }
    if (!zip && sz > (uint64_t)CART_MAX + 512) {
        return fail(o, "The file is missing, empty, or larger than 4 MiB");
    }
    struct SvcFile *f = g_api->fs->open(path, false);
    if (!f) {
        return fail(o, "The medium refused the file");
    }
    if (zip) {
        uint8_t *rom = 0;
        uint32_t rlen = 0;
        char why[80];
        why[0] = 0;
        bool ok = zip_extract_cart(g_api, f, sz, &rom, &rlen, why, (int)sizeof why);
        g_api->fs->close(f);
        if (!ok || !rom || rlen == 0) {
            return fail(o, why[0] ? why : "The zip holds no cartridge");
        }
        uint32_t skip = 0;
        bool smd = false, swapped = false;
        uint32_t pn = rlen > 0x220u ? 0x220u : rlen;
        detect_layout(rom, pn, rlen, &skip, &smd, &swapped);
        if (rlen <= skip || rlen - skip > CART_MAX) {
            if (g_api->mem && g_api->mem->free) g_api->mem->free(rom);
            return fail(o, "The cartridge in the zip is larger than 4 MiB");
        }
        g_api->io->wr(reg(DRV_pad_cart_go_ADDR), 0);
        uint32_t dst = write_cart_mem(rom, rlen, skip, smd, swapped);
        if (g_api->mem && g_api->mem->free) g_api->mem->free(rom);
        return finish_load(c, o, path, dst);
    }
    uint8_t probe[0x220];
    uint32_t pn = (uint32_t)sz;
    if (pn > sizeof(probe)) pn = sizeof(probe);
    if (!g_api->fs->read(f, 0, probe, pn)) {
        g_api->fs->close(f);
        return fail(o, "The read stopped short");
    }
    uint32_t skip = 0;
    bool smd = false;
    bool swapped = false;
    detect_layout(probe, pn, (uint32_t)sz, &skip, &smd, &swapped);
    uint32_t payload = (uint32_t)sz - skip;
    if (payload == 0 || payload > CART_MAX) {
        g_api->fs->close(f);
        return fail(o, "The file is missing, empty, or larger than 4 MiB");
    }
    g_api->io->wr(reg(DRV_pad_cart_go_ADDR), 0);
    uint32_t dst = 0;
    if (smd) {
        static uint8_t even[SMD_BLK], odd[SMD_BLK], mix[2 * SMD_BLK];
        uint32_t src = skip;
        while (src < (uint32_t)sz && dst < CART_MAX) {
            uint32_t ne = (uint32_t)sz - src;
            if (ne > SMD_BLK) ne = SMD_BLK;
            memset(even, 0xFF, SMD_BLK);
            if (!g_api->fs->read(f, src, even, ne)) {
                g_api->fs->close(f);
                return fail(o, "The read stopped short");
            }
            src += ne;
            uint32_t no = 0;
            memset(odd, 0xFF, SMD_BLK);
            if (src < (uint32_t)sz) {
                no = (uint32_t)sz - src;
                if (no > SMD_BLK) no = SMD_BLK;
                if (!g_api->fs->read(f, src, odd, no)) {
                    g_api->fs->close(f);
                    return fail(o, "The read stopped short");
                }
                src += no;
            }
            for (uint32_t i = 0; i < SMD_BLK; i++) {
                mix[2 * i] = even[i];
                mix[2 * i + 1] = odd[i];
            }
            if (swapped) swap16(mix, 2 * SMD_BLK);
            uint32_t n = 2 * SMD_BLK;
            if (dst + n > CART_MAX) n = CART_MAX - dst;
            g_api->io->ddr_write(dst, mix, n);
            dst += n;
        }
    } else {
        static uint8_t chunk[CHUNK];
        uint32_t src = skip;
        while (src < (uint32_t)sz && dst < CART_MAX) {
            uint32_t n = (uint32_t)sz - src;
            if (n > CHUNK) n = CHUNK;
            if (dst + n > CART_MAX) n = CART_MAX - dst;
            if (!g_api->fs->read(f, src, chunk, n)) {
                g_api->fs->close(f);
                return fail(o, "The read stopped short");
            }
            if (swapped) swap16(chunk, n);
            g_api->io->ddr_write(dst, chunk, n);
            src += n;
            dst += n;
        }
    }
    g_api->fs->close(f);
    return finish_load(c, o, path, dst);
}

// USB reports live in pad.cc; this poll always commits pad.p1 so a missed
// media.poll or a high-byte-only latch cannot leave gen_io at 0.
int pad_tick(CoreCtx *c, const OpArgs &, OpOut &)
{
    pad_pace(c);
    uint32_t b = 0;
    uint8_t d = 0;
    uint16_t w = 0;
    if (pad_state(0, &b, &d)) {
        if (d & 1) {
            w |= 0x0001;
        }
        if (d & 2) {
            w |= 0x0002;
        }
        if (d & 4) {
            w |= 0x0004;
        }
        if (d & 8) {
            w |= 0x0008;
        }
        if (b & (1u << 2)) {
            w |= 0x0010;                    // Xbox X -> Genesis A
        }
        if (b & (1u << 0)) {
            w |= 0x0020;                    // Xbox A -> Genesis B
        }
        if (b & (1u << 1)) {
            w |= 0x0040;                    // Xbox B -> Genesis C
        }
        if (b & (1u << 7)) {
            w |= 0x0080;                    // Xbox Start
        }
    }
    if (g_api && g_api->io) {
        const uint32_t a = reg(DRV_pad_p1_ADDR);
        g_api->io->wr(a, (uint8_t)w);
        g_api->io->wr(a + 1u, (uint8_t)(w >> 8));
    }
    static uint16_t last = 0xFFFF;
    if (w != last) {
        printf("[megadrive] pad1 %04X raw %08X dpad %X\n", (unsigned)w, (unsigned)b, d);
        last = w;
    }
    return OPE_OK;
}

int save(CoreCtx *, const OpArgs &, OpOut &o)
{
    if (!g_api->io || !g_api->ctx || !g_api->fs) {
        return fail(o, "No register window or file service");
    }
    const uint8_t latest = g_api->io->rd(reg(DRV_video_fb_latest_ADDR));
    if (!(latest & 0x80)) {
        return fail(o, "No complete frame yet");
    }
    const uint32_t base = rd32(DRV_video_fb_base_ADDR), stride = rd32(DRV_video_fb_stride_ADDR);
    if (base < DDR_WINDOW) {
        return fail(o, "The frame buffer lies below the DDR2 window");
    }
    const uint32_t off = base - DDR_WINDOW + (latest & 3u) * stride;
    const uint32_t size = bmp565_header(g_file, W, H);
    for (int y = 0; y < H; y++) {
        g_api->io->ddr_read(off + (uint32_t)y * ROW, g_file + BMP565_HEADER + (H - 1 - y) * ROW, ROW);
    }
    char dir[200], path[240];
    if (!g_api->ctx->core_folder(nullptr, dir, sizeof dir)) {
        return fail(o, "Not started from a .cor: no core folder");
    }
    for (uint32_t n = 0; n < 1000; n++) {
        int p = 0;
        str_add(path, sizeof path, &p, dir);
        str_add(path, sizeof path, &p, "/shot_");
        str_num(path, sizeof path, &p, n, 3);
        str_add(path, sizeof path, &p, ".bmp");
        uint64_t sz;
        bool isdir;
        if (g_api->fs->stat(path, &sz, &isdir)) {
            continue;
        }
        if (!g_api->fs->save(path, g_file, size)) {
            return fail(o, "The medium refused the file");
        }
        int q = 0;
        str_add(o.msg, o.msglen, &q, "Saved ");
        str_add(o.msg, o.msglen, &q, path);
        return OPE_OK;
    }
    return fail(o, "shot_000.bmp to shot_999.bmp exist already");
}

const char *frames(CoreCtx *)
{
    int p = 0;
    str_num(g_frames, sizeof g_frames, &p, g_api && g_api->io ? rd32(DRV_machine_frames_ADDR) : 0, 1);
    return g_frames;
}

const ArgSpec load_args[] = { ARG_PATH("path") };
const LibOpDecl ops[] = {
    { "megadrive.load", load_args, 1, load_rom },
    { "megadrive.save", nullptr, 0, save },
    { "megadrive.pad", nullptr, 0, pad_tick },
};
const LibStateDecl states[] = {
    { "megadrive.frames", frames },
};

// The host's power-up hold is C64_MODE (core_reset_req). That line is ORed into
// md_rst_n, so the VDP stays in reset until release writes unreset. cart_go is
// extra: the cache is live and the 68000 may run only after a cartridge is in.
int hook_init(char *, int)
{
    if (g_api && g_api->io) {
        g_api->io->mode_reset(true);
        g_api->io->wr(reg(DRV_pad_cart_go_ADDR), 0);
    }
    return 0;
}
int hook_release(char *, int)
{
    if (g_loaded && g_api && g_api->io) {
        g_api->io->wr(reg(DRV_pad_cart_go_ADDR), 1);
        g_api->io->mode_reset(false);
        g_api->io->stop(false);
    }
    return 0;
}
const CoreHooks hooks = { offsetof(CoreHooks, start), hook_init, hook_release, 0, 0, 0, 0 };
const LibExportDecl exports[] = { { "corehooks", 1, &hooks, (uint32_t)offsetof(CoreHooks, start) } };

}  // namespace

extern "C" int megadrive_register(const LibApi *api, LibRecord *out)
{
    if (api->abi_major != U2A_ABI_MAJOR) {
        return 1;
    }
    g_api = api;
    out->ops = ops;
    out->nops = 3;
    out->states = states;
    out->nstates = 1;
    out->poll.op = "megadrive.pad";
    out->poll.period_ms = 8;
    out->poll.when_frozen = true;
    out->export_list = exports;
    out->nexport_list = 1;
    return 0;
}
