#include "weapi.h"
#include "qrcodegen.h"

#include <stdint.h>
#include <string.h>

// ---- Standard AES-128 S-Box & Rcon ----
static const uint8_t SBOX[256] = {
    0x63,0x7c,0x77,0x7b,0xf2,0x6b,0x6f,0xc5,0x30,0x01,0x67,0x2b,0xfe,0xd7,0xab,0x76,
    0xca,0x82,0xc9,0x7d,0xfa,0x59,0x47,0xf0,0xad,0xd4,0xa2,0xaf,0x9c,0xa4,0x72,0xc0,
    0xb7,0xfd,0x93,0x26,0x36,0x3f,0xf7,0xcc,0x34,0xa5,0xe5,0xf1,0x71,0xd8,0x31,0x15,
    0x04,0xc7,0x23,0xc3,0x18,0x96,0x05,0x9a,0x07,0x12,0x80,0xe2,0xeb,0x27,0xb2,0x75,
    0x09,0x83,0x2c,0x1a,0x1b,0x6e,0x5a,0xa0,0x52,0x3b,0xd6,0xb3,0x29,0xe3,0x2f,0x84,
    0x53,0xd1,0x00,0xed,0x20,0xfc,0xb1,0x5b,0x6a,0xcb,0xbe,0x39,0x4a,0x4c,0x58,0xcf,
    0xd0,0xef,0xaa,0xfb,0x43,0x4d,0x33,0x85,0x45,0xf9,0x02,0x7f,0x50,0x3c,0x9f,0xa8,
    0x51,0xa3,0x40,0x8f,0x92,0x9d,0x38,0xf5,0xbc,0xb6,0xda,0x21,0x10,0xff,0xf3,0xd2,
    0xcd,0x0c,0x13,0xec,0x5f,0x97,0x44,0x17,0xc4,0xa7,0x7e,0x3d,0x64,0x5d,0x19,0x73,
    0x60,0x81,0x4f,0xdc,0x22,0x2a,0x90,0x88,0x46,0xee,0xb8,0x14,0xde,0x5e,0x0b,0xdb,
    0xe0,0x32,0x3a,0x0a,0x49,0x06,0x24,0x5c,0xc2,0xd3,0xac,0x62,0x91,0x95,0xe4,0x79,
    0xe7,0xc8,0x37,0x6d,0x8d,0xd5,0x4e,0xa9,0x6c,0x56,0xf4,0xea,0x65,0x7a,0xae,0x08,
    0xba,0x78,0x25,0x2e,0x1c,0xa6,0xb4,0xc6,0xe8,0xdd,0x74,0x1f,0x4b,0xbd,0x8b,0x8a,
    0x70,0x3e,0xb5,0x66,0x48,0x03,0xf6,0x0e,0x61,0x35,0x57,0xb9,0x86,0xc1,0x1d,0x9e,
    0xe1,0xf8,0x98,0x11,0x69,0xd9,0x8e,0x94,0x9b,0x1e,0x87,0xe9,0xce,0x55,0x28,0xdf,
    0x8c,0xa1,0x89,0x0d,0xbf,0xe6,0x42,0x68,0x41,0x99,0x2d,0x0f,0xb0,0x54,0xbb,0x16
};

static const uint8_t RCON[10] = {0x01,0x02,0x04,0x08,0x10,0x20,0x40,0x80,0x1b,0x36};

static uint8_t xtime(uint8_t x) {
    return (uint8_t)((x << 1) ^ ((x & 0x80) ? 0x1b : 0));
}

static void aes128_key_expand(const uint8_t key[16], uint8_t rk[176]) {
    memcpy(rk, key, 16);
    for (int i = 4; i < 44; i++) {
        uint8_t tmp[4];
        memcpy(tmp, rk + (i - 1) * 4, 4);
        if (i % 4 == 0) {
            uint8_t t = tmp[0];
            tmp[0] = (uint8_t)(SBOX[tmp[1]] ^ RCON[i / 4 - 1]);
            tmp[1] = SBOX[tmp[2]];
            tmp[2] = SBOX[tmp[3]];
            tmp[3] = SBOX[t];
        }
        for (int j = 0; j < 4; j++) {
            rk[i * 4 + j] = (uint8_t)(rk[(i - 4) * 4 + j] ^ tmp[j]);
        }
    }
}

static void aes128_enc_block(const uint8_t rk[176], uint8_t s[16]) {
    for (int i = 0; i < 16; i++) s[i] ^= rk[i];
    for (int r = 1; r <= 10; r++) {
        for (int i = 0; i < 16; i++) s[i] = SBOX[s[i]];
        // ShiftRows (column-major)
        uint8_t t;
        t = s[1];  s[1] = s[5];   s[5] = s[9];   s[9] = s[13]; s[13] = t;
        t = s[2];  s[2] = s[10];  s[10] = t;
        t = s[6];  s[6] = s[14];  s[14] = t;
        t = s[15]; s[15] = s[11]; s[11] = s[7];  s[7] = s[3];  s[3] = t;
        // MixColumns
        if (r < 10) {
            for (int c = 0; c < 4; c++) {
                uint8_t *col = s + c * 4;
                uint8_t a = col[0], b = col[1], cc = col[2], d = col[3];
                uint8_t e = (uint8_t)(a ^ b ^ cc ^ d);
                col[0] ^= (uint8_t)(e ^ xtime((uint8_t)(a ^ b)));
                col[1] ^= (uint8_t)(e ^ xtime((uint8_t)(b ^ cc)));
                col[2] ^= (uint8_t)(e ^ xtime((uint8_t)(cc ^ d)));
                col[3] ^= (uint8_t)(e ^ xtime((uint8_t)(d ^ a)));
            }
        }
        const uint8_t *k = rk + r * 16;
        for (int i = 0; i < 16; i++) s[i] ^= k[i];
    }
}

static size_t aes128_cbc_pkcs7(
    const uint8_t *in, size_t in_len,
    const uint8_t key[16], const uint8_t iv[16],
    uint8_t *out, size_t out_cap
) {
    size_t pad = 16 - (in_len % 16);
    size_t total = in_len + pad;
    if (total > out_cap) return 0;
    uint8_t rk[176];
    aes128_key_expand(key, rk);
    uint8_t prev[16];
    memcpy(prev, iv, 16);
    for (size_t off = 0; off < total; off += 16) {
        uint8_t blk[16];
        for (size_t i = 0; i < 16; i++) {
            uint8_t b = (off + i < in_len) ? in[off + i] : (uint8_t)pad;
            blk[i] = (uint8_t)(b ^ prev[i]);
        }
        aes128_enc_block(rk, blk);
        memcpy(out + off, blk, 16);
        memcpy(prev, blk, 16);
    }
    return total;
}

static const char B64[] = "ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789+/";

static size_t b64_encode(const uint8_t *in, size_t len, uint8_t *out, size_t cap) {
    size_t need = ((len + 2) / 3) * 4;
    if (need > cap) return 0;
    size_t j = 0;
    for (size_t i = 0; i < len; i += 3) {
        uint32_t v = ((uint32_t)in[i]) << 16;
        if (i + 1 < len) v |= ((uint32_t)in[i + 1]) << 8;
        if (i + 2 < len) v |= (uint32_t)in[i + 2];
        out[j++] = (uint8_t)B64[(v >> 18) & 63];
        out[j++] = (uint8_t)B64[(v >> 12) & 63];
        out[j++] = (i + 1 < len) ? (uint8_t)B64[(v >> 6) & 63] : '=';
        out[j++] = (i + 2 < len) ? (uint8_t)B64[v & 63] : '=';
    }
    return j;
}

// ---- Big-integer modular exponentiation for NetEase 1024-bit RSA (big-endian bytes) ----
// Fixed modulus N (128 bytes, without leading 0x00 byte)
static const uint8_t NCM_MOD[128] = {
    0xe0,0xb5,0x09,0xf6,0x25,0x9d,0xf8,0x64,0x2d,0xbc,0x35,0x66,0x29,0x01,0x47,0x7d,
    0xf2,0x26,0x77,0xec,0x15,0x2b,0x5f,0xf6,0x8a,0xce,0x61,0x5b,0xb7,0xb7,0x25,0x15,
    0x2b,0x3a,0xb1,0x7a,0x87,0x6a,0xea,0x8a,0x5a,0xa7,0x6d,0x2e,0x41,0x76,0x29,0xec,
    0x4e,0xe3,0x41,0xf5,0x61,0x35,0xfc,0xcf,0x69,0x52,0x80,0x10,0x4e,0x03,0x12,0xec,
    0xbd,0xa9,0x25,0x57,0xc9,0x38,0x70,0x11,0x4a,0xf6,0xc9,0xd0,0x5c,0x4f,0x7f,0x0c,
    0x36,0x85,0xb7,0xa4,0x6b,0xee,0x25,0x59,0x32,0x57,0x5c,0xce,0x10,0xb4,0x24,0xd8,
    0x13,0xcf,0xe4,0x87,0x5d,0x3e,0x82,0x04,0x7b,0x97,0xdd,0xef,0x52,0x74,0x1d,0x54,
    0x6b,0x8e,0x28,0x9d,0xc6,0x93,0x5b,0x3e,0xce,0x04,0x62,0xdb,0x0a,0x22,0xb8,0xe7
};

#define LIMBS 16 // 16 * 64 = 1024 bits, little-endian uint64_t limbs

static void be128_to_limbs(const uint8_t be[128], uint64_t out[LIMBS]) {
    for (int i = 0; i < LIMBS; i++) {
        uint64_t v = 0;
        const uint8_t *p = be + (LIMBS - 1 - i) * 8;
        for (int b = 0; b < 8; b++) v = (v << 8) | p[b];
        out[i] = v;
    }
}

static void limbs_to_be128(const uint64_t in[LIMBS], uint8_t out[128]) {
    for (int i = 0; i < LIMBS; i++) {
        uint64_t v = in[i];
        uint8_t *p = out + (LIMBS - 1 - i) * 8;
        for (int b = 7; b >= 0; b--) {
            p[b] = (uint8_t)(v & 0xff);
            v >>= 8;
        }
    }
}

static int limbs_ge(const uint64_t a[LIMBS], const uint64_t b[LIMBS]) {
    for (int i = LIMBS - 1; i >= 0; i--) {
        if (a[i] != b[i]) return a[i] > b[i];
    }
    return 1;
}

static void limbs_sub(uint64_t a[LIMBS], const uint64_t b[LIMBS]) {
    __uint128_t borrow = 0;
    for (int i = 0; i < LIMBS; i++) {
        __uint128_t sub = (__uint128_t)b[i] + borrow;
        if (a[i] < sub) {
            a[i] = (uint64_t)(((__uint128_t)1 << 64) + a[i] - sub);
            borrow = 1;
        } else {
            a[i] = (uint64_t)(a[i] - sub);
            borrow = 0;
        }
    }
}

// out = (a + b) mod m (assumes a < m, b < m)
static void mod_add(uint64_t out[LIMBS], const uint64_t a[LIMBS], const uint64_t b[LIMBS], const uint64_t m[LIMBS]) {
    __uint128_t carry = 0;
    for (int i = 0; i < LIMBS; i++) {
        __uint128_t sum = (__uint128_t)a[i] + b[i] + carry;
        out[i] = (uint64_t)sum;
        carry = sum >> 64;
    }
    if (carry || limbs_ge(out, m)) limbs_sub(out, m);
}

// out = (a * b) mod m using simple shift-add over bits (runs only 17 squarings/muls per request = <0.5ms)
static void mod_mul(uint64_t out[LIMBS], const uint64_t a[LIMBS], const uint64_t b[LIMBS], const uint64_t m[LIMBS]) {
    uint64_t res[LIMBS] = {0};
    uint64_t cur[LIMBS];
    memcpy(cur, a, sizeof(cur));
    for (int i = 0; i < LIMBS; i++) {
        uint64_t word = b[i];
        if (word == 0 && i > 0) {
            // Shift cur left by 64 bits mod m
            for (int bit = 0; bit < 64; bit++) {
                mod_add(cur, cur, cur, m);
            }
            continue;
        }
        for (int bit = 0; bit < 64; bit++) {
            if (word & 1) mod_add(res, res, cur, m);
            mod_add(cur, cur, cur, m);
            word >>= 1;
        }
    }
    memcpy(out, res, sizeof(res));
}

static void ncm_rsa_enc(const uint8_t secret16[16], uint8_t hex_out[256]) {
    // Reversed secret16 right-aligned in 128-byte big-endian block
    uint8_t plain_be[128] = {0};
    for (int i = 0; i < 16; i++) {
        plain_be[127 - i] = secret16[i];
    }
    uint64_t base[LIMBS], mod[LIMBS], res[LIMBS] = {0};
    be128_to_limbs(plain_be, base);
    be128_to_limbs(NCM_MOD, mod);
    res[0] = 1;
    // e = 0x10001 = 65537 = (1 << 16) + 1
    uint32_t e = 0x10001u;
    while (e > 0) {
        if (e & 1u) mod_mul(res, res, base, mod);
        e >>= 1u;
        if (e > 0) mod_mul(base, base, base, mod);
    }
    uint8_t out_be[128];
    limbs_to_be128(res, out_be);
    static const char HEX[] = "0123456789abcdef";
    for (int i = 0; i < 128; i++) {
        hex_out[i * 2] = (uint8_t)HEX[(out_be[i] >> 4) & 0xf];
        hex_out[i * 2 + 1] = (uint8_t)HEX[out_be[i] & 0xf];
    }
}

static const uint8_t NCM_PRESET_KEY[16] = {
    '0','C','o','J','U','m','6','Q','y','w','8','W','8','j','u','d'
};
static const uint8_t NCM_IV[16] = {
    '0','1','0','2','0','3','0','4','0','5','0','6','0','7','0','8'
};

int32_t ncm_weapi_encrypt(
    const uint8_t *json, size_t json_len,
    const uint8_t *secret16,
    uint8_t *params_out, size_t params_cap, size_t *params_len,
    uint8_t *enc_key_out, size_t enc_key_cap, size_t *enc_key_len
) {
    if (!json || !secret16 || !params_out || !enc_key_out || enc_key_cap < 256) return -1;
    size_t c1_cap = json_len + 32;
    size_t b1_cap = ((c1_cap + 2) / 3) * 4 + 32;
    if (b1_cap > 65536) return -2;

    uint8_t c1[65536];
    uint8_t b1[65536];
    uint8_t c2[65536];

    size_t c1_len = aes128_cbc_pkcs7(json, json_len, NCM_PRESET_KEY, NCM_IV, c1, sizeof(c1));
    if (c1_len == 0) return -3;
    size_t b1_len = b64_encode(c1, c1_len, b1, sizeof(b1));
    if (b1_len == 0) return -4;
    size_t c2_len = aes128_cbc_pkcs7(b1, b1_len, secret16, NCM_IV, c2, sizeof(c2));
    if (c2_len == 0) return -5;
    size_t p_len = b64_encode(c2, c2_len, params_out, params_cap);
    if (p_len == 0) return -6;

    ncm_rsa_enc(secret16, enc_key_out);
    if (params_len) *params_len = p_len;
    if (enc_key_len) *enc_key_len = 256;
    return 0;
}

int32_t ncm_qr_side(const uint8_t *text, size_t text_len, int32_t scale, int32_t border) {
    if (!text || text_len == 0 || text_len > 1024 || scale < 1 || border < 0) return 0;
    char buf[1025];
    memcpy(buf, text, text_len);
    buf[text_len] = '\0';
    uint8_t qr[qrcodegen_BUFFER_LEN_MAX];
    uint8_t tmp[qrcodegen_BUFFER_LEN_MAX];
    if (!qrcodegen_encodeText(buf, tmp, qr, qrcodegen_Ecc_LOW, qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true)) {
        return 0;
    }
    int size = qrcodegen_getSize(qr);
    return (size + border * 2) * scale;
}

int32_t ncm_qr_rgba(
    const uint8_t *text, size_t text_len,
    int32_t scale, int32_t border,
    uint8_t *rgba_out, size_t rgba_cap
) {
    if (!text || text_len == 0 || text_len > 1024 || !rgba_out || scale < 1 || border < 0) return 0;
    char buf[1025];
    memcpy(buf, text, text_len);
    buf[text_len] = '\0';
    uint8_t qr[qrcodegen_BUFFER_LEN_MAX];
    uint8_t tmp[qrcodegen_BUFFER_LEN_MAX];
    if (!qrcodegen_encodeText(buf, tmp, qr, qrcodegen_Ecc_LOW, qrcodegen_VERSION_MIN, qrcodegen_VERSION_MAX, qrcodegen_Mask_AUTO, true)) {
        return 0;
    }
    int size = qrcodegen_getSize(qr);
    int side = (size + border * 2) * scale;
    size_t need = (size_t)side * (size_t)side * 4;
    if (need > rgba_cap) return 0;
    memset(rgba_out, 255, need);
    for (int y = 0; y < size; y++) {
        for (int x = 0; x < size; x++) {
            if (!qrcodegen_getModule(qr, x, y)) continue;
            for (int sy = 0; sy < scale; sy++) {
                int py = (y + border) * scale + sy;
                for (int sx = 0; sx < scale; sx++) {
                    int px = (x + border) * scale + sx;
                    uint8_t *p = rgba_out + ((size_t)py * (size_t)side + (size_t)px) * 4;
                    p[0] = 0;
                    p[1] = 0;
                    p[2] = 0;
                    p[3] = 255;
                }
            }
        }
    }
    return side;
}
