/* Readable C version of the hand-written routine func_800203F0 (RNC ProPack, method 2, by Rob Northen).
 * For reading only: the game uses the assembly in src/matched/func_800203F0.c. tools/rnc_check.py runs the
 * original machine code in an emulator and checks that this version gives the same output.
 * `src` points just after the "RNC\2" tag: unpacked size (4), packed size (4), two CRCs (4), 2 more bytes, then data. */
typedef unsigned char u8;
typedef struct { const u8 *src; unsigned buf; } Bits;

static unsigned bit(Bits *s) {              /* bits come from the top; bytes are mixed into the same stream */
    unsigned b;
    s->buf <<= 1;
    b = (s->buf >> 8) & 1;
    s->buf &= 0xFF;
    if (s->buf == 0) {                      /* the bit just read was the end marker: fetch the next byte */
        s->buf = *s->src++ * 2 + b;
        b = (s->buf >> 8) & 1;
        s->buf &= 0x1FF;
    }
    return b;
}

int rnc2_unpack(const u8 *src, u8 *dst) {
    u8 *start = dst;
    Bits s;
    s.src = src + 14;
    s.buf = 0x80;                           /* only the end marker: the first read fetches a byte */
    bit(&s);                                /* two flag bits (locked, keyed) are skipped */
    bit(&s);
    for (;;) {
        unsigned len, hi = 0, off;
        const u8 *from;
        if (!bit(&s)) {                     /* 0: one plain byte */
            *dst++ = *s.src++;
            continue;
        }
        if (!bit(&s)) {                     /* 10x..: length 4-8, or a run of plain bytes */
            len = 4 + bit(&s);
            if (bit(&s)) {
                len = (len - 1) * 2 + bit(&s);
                if (len == 9) {
                    unsigned n = bit(&s) << 3;
                    n |= bit(&s) << 2;
                    n |= bit(&s) << 1;
                    n |= bit(&s);
                    for (n = (n + 3) * 4; n != 0; n--)
                        *dst++ = *s.src++;
                    continue;
                }
            }
        } else if (!bit(&s)) {              /* 110: length 2, distance fits one byte */
            len = 2;
            goto copy;
        } else if (!bit(&s)) {              /* 1110: length 3 */
            len = 3;
        } else {                            /* 1111: length in the next byte, 0 = end of block */
            len = *s.src++;
            if (len == 0) {
                if (bit(&s))
                    continue;
                return dst - start;
            }
            len += 8;
        }
        if (bit(&s)) {                      /* top part of the distance */
            hi = bit(&s);
            if (bit(&s)) {
                hi = (hi * 2 + bit(&s)) | 4;
                if (!bit(&s))
                    hi = hi * 2 + bit(&s);
            } else if (hi == 0) {
                hi = 2 + bit(&s);
            }
        }
    copy:
        off = hi << 8 | *s.src++;
        for (from = dst - off - 1; len != 0; len--)
            *dst++ = *from++;
    }
}
