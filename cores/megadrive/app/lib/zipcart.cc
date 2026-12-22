// SPDX-License-Identifier: GPL-3.0-or-later
// Load a Megadrive cartridge from a .zip (store or deflate). One ROM is
// chosen: .bin/.gen/.md/.smd, else the largest plausible payload.
#include "zipcart.h"
#include "puff.h"
#include "bmp.h"
#include <string.h>

enum { CART_MAX = 4 * 1024 * 1024 };

static uint16_t le16(const uint8_t *p) { return (uint16_t)(p[0] | (uint16_t)p[1] << 8); }
static uint32_t le32(const uint8_t *p) { return p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24; }

static void *zalloc(const LibApi *api, uint32_t n)
{
    return (api && api->mem && api->mem->malloc) ? api->mem->malloc(n) : 0;
}

static void zfree(const LibApi *api, void *p)
{
    if (p && api && api->mem && api->mem->free) {
        api->mem->free(p);
    }
}

static bool read_at(const LibApi *api, struct SvcFile *f, uint64_t off, void *buf, uint32_t n)
{
    return n == 0 || api->fs->read(f, off, buf, n);
}

static void lower_copy(char *dst, int dstn, const char *src, int n)
{
    int i = 0;
    for (; i < n && i < dstn - 1; i++) {
        char c = src[i];
        if (c >= 'A' && c <= 'Z') {
            c = (char)(c - 'A' + 'a');
        }
        dst[i] = c;
    }
    dst[i] = 0;
}

static bool has_ext(const char *name, const char *ext)
{
    int np = 0, ne = 0;
    while (name[np]) {
        np++;
    }
    while (ext[ne]) {
        ne++;
    }
    if (np < ne) {
        return false;
    }
    return memcmp(name + np - ne, ext, (size_t)ne) == 0;
}

static bool skip_name(const char *name)
{
    if (!name[0] || name[strlen(name) - 1] == '/') {
        return true;
    }
    if (strstr(name, "__macosx") || strstr(name, ".ds_store")) {
        return true;
    }
    if (has_ext(name, ".txt") || has_ext(name, ".nfo") || has_ext(name, ".jpg") || has_ext(name, ".png") ||
        has_ext(name, ".gif") || has_ext(name, ".cue") || has_ext(name, ".m3u")) {
        return true;
    }
    return false;
}

static bool cart_ext(const char *name)
{
    return has_ext(name, ".bin") || has_ext(name, ".gen") || has_ext(name, ".md") || has_ext(name, ".smd");
}

static int score_member(const char *name, uint32_t uncomp)
{
    if (skip_name(name) || uncomp == 0 || uncomp > CART_MAX + 512) {
        return -1;
    }
    int s = 1;
    if (cart_ext(name)) {
        s += 100;
    }
    if (uncomp >= 32768) {
        s += 10;
    }
    return s;
}

static int fail_why(char *why, int whylen, const char *m)
{
    int p = 0;
    if (why && whylen > 0) {
        str_add(why, whylen, &p, m);
    }
    return 0;
}

bool zip_extract_cart(const LibApi *api, struct SvcFile *f, uint64_t zsz, uint8_t **data, uint32_t *len, char *why, int whylen)
{
    *data = 0;
    *len = 0;
    if (!api || !api->fs || !f || zsz < 22 || zsz > (uint64_t)64 * 1024 * 1024) {
        fail_why(why, whylen, "The zip is missing or too large");
        return false;
    }
    uint32_t tailn = zsz > 65557ull ? 65557u : (uint32_t)zsz;
    uint8_t *tail = (uint8_t *)zalloc(api, tailn);
    if (!tail) {
        fail_why(why, whylen, "Not enough memory for the zip");
        return false;
    }
    if (!read_at(api, f, zsz - tailn, tail, tailn)) {
        zfree(api, tail);
        fail_why(why, whylen, "The zip read stopped short");
        return false;
    }
    int eocd = -1;
    for (int i = (int)tailn - 22; i >= 0; i--) {
        if (tail[i] == 'P' && tail[i + 1] == 'K' && tail[i + 2] == 5 && tail[i + 3] == 6) {
            eocd = i;
            break;
        }
    }
    if (eocd < 0) {
        zfree(api, tail);
        fail_why(why, whylen, "The zip has no directory");
        return false;
    }
    uint32_t nent = le16(tail + eocd + 10);
    uint32_t cdsz = le32(tail + eocd + 12);
    uint32_t cdoff = le32(tail + eocd + 16);
    zfree(api, tail);
    if (nent == 0 || cdsz == 0 || cdsz > 2u * 1024 * 1024 || (uint64_t)cdoff + cdsz > zsz) {
        fail_why(why, whylen, "The zip directory is empty or damaged");
        return false;
    }
    uint8_t *cd = (uint8_t *)zalloc(api, cdsz);
    if (!cd) {
        fail_why(why, whylen, "Not enough memory for the zip");
        return false;
    }
    if (!read_at(api, f, cdoff, cd, cdsz)) {
        zfree(api, cd);
        fail_why(why, whylen, "The zip read stopped short");
        return false;
    }

    int best_score = -1;
    uint32_t best_un = 0, best_comp = 0, best_loc = 0, best_method = 0;
    uint32_t off = 0;
    for (uint32_t i = 0; i < nent && off + 46 <= cdsz; i++) {
        if (cd[off] != 'P' || cd[off + 1] != 'K' || cd[off + 2] != 1 || cd[off + 3] != 2) {
            break;
        }
        uint16_t method = le16(cd + off + 10);
        uint32_t comp = le32(cd + off + 20);
        uint32_t uncomp = le32(cd + off + 24);
        uint16_t nlen = le16(cd + off + 28);
        uint16_t elen = le16(cd + off + 30);
        uint16_t clen = le16(cd + off + 32);
        uint32_t loc = le32(cd + off + 42);
        if (off + 46u + nlen > cdsz) {
            break;
        }
        char name[160];
        lower_copy(name, (int)sizeof(name), (const char *)(cd + off + 46), nlen);
        int sc = score_member(name, uncomp);
        if (sc > best_score || (sc == best_score && sc >= 0 && uncomp > best_un)) {
            if (method == 0 || method == 8) {
                best_score = sc;
                best_un = uncomp;
                best_comp = comp;
                best_loc = loc;
                best_method = method;
            }
        }
        off += 46u + nlen + elen + clen;
    }
    zfree(api, cd);
    if (best_score < 0) {
        fail_why(why, whylen, "The zip holds no cartridge");
        return false;
    }

    uint8_t lh[30];
    if (!read_at(api, f, best_loc, lh, 30) || lh[0] != 'P' || lh[1] != 'K' || lh[2] != 3 || lh[3] != 4) {
        fail_why(why, whylen, "The zip entry is damaged");
        return false;
    }
    uint16_t nlen = le16(lh + 26);
    uint16_t elen = le16(lh + 28);
    uint64_t data_off = (uint64_t)best_loc + 30 + nlen + elen;
    if (best_method == 0) {
        best_comp = best_un;
    }
    if (best_comp > CART_MAX + 512 || best_un > CART_MAX + 512 || data_off + best_comp > zsz) {
        fail_why(why, whylen, "The cartridge in the zip is larger than 4 MiB");
        return false;
    }

    uint8_t *src = (uint8_t *)zalloc(api, best_comp ? best_comp : 1);
    uint8_t *dst = (uint8_t *)zalloc(api, best_un ? best_un : 1);
    if (!src || !dst) {
        zfree(api, src);
        zfree(api, dst);
        fail_why(why, whylen, "Not enough memory for the zip");
        return false;
    }
    if (!read_at(api, f, data_off, src, best_comp)) {
        zfree(api, src);
        zfree(api, dst);
        fail_why(why, whylen, "The zip read stopped short");
        return false;
    }
    if (best_method == 0) {
        memcpy(dst, src, best_un);
        zfree(api, src);
        *data = dst;
        *len = best_un;
        return true;
    }
    unsigned long destlen = best_un;
    unsigned long sourcelen = best_comp;
    int err = puff(dst, &destlen, src, &sourcelen);
    zfree(api, src);
    if (err != 0 || destlen == 0) {
        zfree(api, dst);
        fail_why(why, whylen, "The zip could not be inflated");
        return false;
    }
    *data = dst;
    *len = (uint32_t)destlen;
    return true;
}
