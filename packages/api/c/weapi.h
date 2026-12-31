#ifndef MYMUSIC_WEAPI_H
#define MYMUSIC_WEAPI_H

#include <stddef.h>
#include <stdint.h>

// Encrypts JSON payload using NetEase Cloud Music weapi (double AES-128-CBC + RSA).
// secret16: 16 ASCII bytes (random per request).
// Returns 0 on success, negative on error.
int32_t ncm_weapi_encrypt(
    const uint8_t *json, size_t json_len,
    const uint8_t *secret16,
    uint8_t *params_out, size_t params_cap, size_t *params_len,
    uint8_t *enc_key_out, size_t enc_key_cap, size_t *enc_key_len
);

// Renders a QR code for text into an RGBA buffer (side x side x 4).
// Returns side (> 0) on success, 0 on error.
int32_t ncm_qr_rgba(
    const uint8_t *text, size_t text_len,
    int32_t scale, int32_t border,
    uint8_t *rgba_out, size_t rgba_cap
);

// Returns the required side dimension for a QR code given text, scale, border, or 0 on error.
int32_t ncm_qr_side(
    const uint8_t *text, size_t text_len,
    int32_t scale, int32_t border
);

#endif
