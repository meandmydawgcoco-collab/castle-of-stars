/* flac.h: reads a WAV or a FLAC file (8 to 24 bits, 1 or 2 channels) into 16 bit stereo, for a Windows without its media parts (the "N" editions). Written after the format's description, RFC 9639 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
typedef struct { const unsigned char *p; size_t n, at; } Bits;          /* at: in bits */
static unsigned long long fl_bits(Bits *b, int k) { unsigned long long v = 0; while (k > 0) { size_t i = b->at >> 3; int o = b->at & 7, t = 8 - o < k ? 8 - o : k; unsigned c = i < b->n ? b->p[i] : 0; v = v << t | (c >> (8 - o - t) & ((1u << t) - 1)); b->at += t; k -= t; } return v; }
static long long fl_sign(Bits *b, int k) { long long v = k ? (long long)fl_bits(b, k) : 0; return k && v >> (k - 1) & 1 ? v - (1ll << k) : v; }
static int fl_unary(Bits *b) { int n = 0; while (b->at >> 3 < b->n && !fl_bits(b, 1)) n++; return n; }
static int fl_rest(Bits *b, long long *s, int size, int order) {          /* what the prediction missed */
    int way = (int)fl_bits(b, 2), parts; if (way > 1) return 0; parts = (int)fl_bits(b, 4); int each = size >> parts, at = order, wide = way ? 5 : 4, none = way ? 31 : 15; if (each < order || (each << parts) != size) return 0;
    for (int q = 0; q < 1 << parts; q++) { int k = (int)fl_bits(b, wide), to = (q + 1) * each; if (k == none) { int w = (int)fl_bits(b, 5); while (at < to) s[at++] = fl_sign(b, w); }
        else while (at < to) { unsigned long long v = (unsigned long long)fl_unary(b) << k; v |= fl_bits(b, k); s[at++] = v & 1 ? -(long long)(v >> 1) - 1 : (long long)(v >> 1); } if (b->at >> 3 > b->n) return 0; }
    return 1; }
static int fl_sub(Bits *b, long long *s, int size, int wide) {
    fl_bits(b, 1); int kind = (int)fl_bits(b, 6), waste = fl_bits(b, 1) ? fl_unary(b) + 1 : 0; wide -= waste; if (wide < 1) return 0;
    if (kind == 0) { long long v = fl_sign(b, wide); for (int i = 0; i < size; i++) s[i] = v; }
    else if (kind == 1) for (int i = 0; i < size; i++) s[i] = fl_sign(b, wide);
    else if (kind >= 8 && kind <= 12) { int o = kind - 8; static const int C[5][4] = { { 0 }, { 1 }, { 2, -1 }, { 3, -3, 1 }, { 4, -6, 4, -1 } }; if (o > size) return 0; for (int i = 0; i < o; i++) s[i] = fl_sign(b, wide); if (!fl_rest(b, s, size, o)) return 0;
        for (int i = o; i < size; i++) for (int j = 0; j < o; j++) s[i] += C[o][j] * s[i - 1 - j]; }
    else if (kind >= 32) { int o = kind - 31, c[32]; if (o > size) return 0; for (int i = 0; i < o; i++) s[i] = fl_sign(b, wide); int prec = (int)fl_bits(b, 4) + 1, shift = (int)fl_sign(b, 5); if (prec == 16 || shift < 0) return 0; for (int i = 0; i < o; i++) c[i] = (int)fl_sign(b, prec); if (!fl_rest(b, s, size, o)) return 0;
        for (int i = o; i < size; i++) { long long v = 0; for (int j = 0; j < o; j++) v += c[j] * s[i - 1 - j]; s[i] += v >> shift; } }
    else return 0;
    if (waste) for (int i = 0; i < size; i++) s[i] <<= waste;
    return 1; }
/* -> the samples (to be freed), how many pairs, how many a second; 0: not a file it can read. At most so many pairs */
static short *flac_read(const wchar_t *name, long *pairs, unsigned *rate, long most) {
    FILE *h = _wfopen(name, L"rb"); if (!h) return 0; fseek(h, 0, SEEK_END); long len = ftell(h); fseek(h, 0, SEEK_SET); unsigned char *f = len > 42 && len < 1 << 28 ? malloc(len) : 0; if (!f || fread(f, 1, len, h) != (size_t)len || memcmp(f, "fLaC", 4)) { free(f); fclose(h); return 0; } fclose(h);
    Bits b = { f, len, 32 }; int last = 0, chans = 0, deep = 0; unsigned hz = 0; long n = 0, cap = 1 << 20; short *d = malloc(cap * 4); long long *s = malloc(sizeof *s * 65536 * 2);
    while (!last && b.at >> 3 < b.n) { last = (int)fl_bits(&b, 1); int type = (int)fl_bits(&b, 7); size_t size = (size_t)fl_bits(&b, 24), from = b.at; if (!type) { fl_bits(&b, 80); hz = (unsigned)fl_bits(&b, 20); chans = (int)fl_bits(&b, 3) + 1; deep = (int)fl_bits(&b, 5) + 1; } b.at = from + size * 8; }
    while (d && s && hz && chans <= 2 && deep >= 8 && deep <= 24 && (b.at >> 3) + 6 < b.n && n < most) {
        if (fl_bits(&b, 15) != 0x7FFC) break; fl_bits(&b, 1); int size = (int)fl_bits(&b, 4), r = (int)fl_bits(&b, 4), ch = (int)fl_bits(&b, 4), w = (int)fl_bits(&b, 3); fl_bits(&b, 1);
        unsigned lead = (unsigned)fl_bits(&b, 8); for (int more = lead >= 0xFE ? 6 : lead >= 0xFC ? 5 : lead >= 0xF8 ? 4 : lead >= 0xF0 ? 3 : lead >= 0xE0 ? 2 : lead >= 0xC0 ? 1 : 0; more; more--) fl_bits(&b, 8);
        size = size == 1 ? 192 : size >= 2 && size <= 5 ? 576 << (size - 2) : size == 6 ? (int)fl_bits(&b, 8) + 1 : size == 7 ? (int)fl_bits(&b, 16) + 1 : size >= 8 ? 256 << (size - 8) : 0; if (!size || size > 65536) break;
        if (r == 12) fl_bits(&b, 8); else if (r == 13 || r == 14) fl_bits(&b, 16); fl_bits(&b, 8); static const int W[8] = { 0, 8, 12, 0, 16, 20, 24, 32 }; int wide = w ? W[w] : deep; if (wide < 8 || wide > 24 || ch > 10 || (ch < 8 ? ch + 1 : 2) != chans) break;
        long long *x = s, *y = s + 65536; if (!fl_sub(&b, x, size, wide + (ch == 9)) || chans == 2 && !fl_sub(&b, y, size, wide + (ch == 8 || ch == 10))) break; b.at = (b.at + 7) / 8 * 8 + 16;
        if (n + size > cap) { while (n + size > cap) cap *= 2; short *e = realloc(d, cap * 4); if (!e) break; d = e; }
        for (int i = 0; i < size; i++) { long long l = x[i], q = chans == 2 ? y[i] : l; if (ch == 8) q = l - q; else if (ch == 9) l += q; else if (ch == 10) { long long m = l << 1 | (q & 1); l = (m + q) >> 1; q = (m - q) >> 1; } if (wide > 16) l >>= wide - 16, q >>= wide - 16; else l <<= 16 - wide, q <<= 16 - wide; d[n * 2] = (short)l; d[n * 2 + 1] = (short)q; n++; } }
    free(s); free(f); if (!n) { free(d); return 0; } *pairs = n; *rate = hz; return d; }
/* the same for a plain WAV file of 16 bits: the original tunes as the setup writes them */
static short *wav_read(const wchar_t *name, long *pairs, unsigned *rate, long most) {
    FILE *h = _wfopen(name, L"rb"); unsigned char b[12], m[16]; int chans = 0, deep = 0; unsigned hz = 0, len; short *d = 0; if (!h) return 0; if (fread(b, 1, 12, h) != 12 || memcmp(b, "RIFF", 4) || memcmp(b + 8, "WAVE", 4)) { fclose(h); return 0; }
    while (fread(b, 1, 8, h) == 8) { memcpy(&len, b + 4, 4); long at = ftell(h);
        if (!memcmp(b, "fmt ", 4) && len >= 16 && fread(m, 1, 16, h) == 16) { int kind = m[0] | m[1] << 8; chans = kind == 1 || kind == 0xFFFE ? m[2] | m[3] << 8 : 0; memcpy(&hz, m + 4, 4); deep = m[14] | m[15] << 8; }
        else if (!memcmp(b, "data", 4)) { if (deep != 16 || chans < 1 || chans > 2 || !hz) break; long n = len / 2 / chans; if (n > most) n = most; if (!(d = malloc((size_t)(n + 1) * 4))) break; n = (long)fread(d, 2 * chans, n, h); if (chans == 1) for (long i = n - 1; i >= 0; i--) d[i * 2] = d[i * 2 + 1] = d[i]; *pairs = n; *rate = hz; if (!n) free(d), d = 0; break; }
        fseek(h, at + len + (len & 1), SEEK_SET); }
    fclose(h); return d; }
