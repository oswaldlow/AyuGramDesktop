// Stand-in for tlottie (https://github.com/dkaraush/tlottie) on the Nintendo
// Switch, where its Rust toolchain is not available yet. Declares the C API
// AyuGram Desktop uses; every animation fails to load, so animated stickers
// and emoji are not played (the app shows their static fallbacks).
#ifndef TLOTTIE_H
#define TLOTTIE_H

#include <stddef.h>
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct TLottieInstance TLottieInstance;

typedef struct TLottieLayerColorReplacement {
    const uint8_t *layer_name_prefix;
    size_t layer_name_prefix_len;
    uint32_t color;
} TLottieLayerColorReplacement;

typedef struct TLottieColorReplacement {
    uint32_t source_color;
    uint32_t target_color;
} TLottieColorReplacement;

enum TlottieChannelOrder {
    TLOTTIE_CHANNEL_RGBA = 0,
    TLOTTIE_CHANNEL_BGRA = 1,
};

enum TlottieFitzModifier {
    TLOTTIE_FITZ_NONE = 0,
    TLOTTIE_FITZ_TYPE_12 = 1,
    TLOTTIE_FITZ_TYPE_3 = 2,
    TLOTTIE_FITZ_TYPE_4 = 3,
    TLOTTIE_FITZ_TYPE_5 = 4,
    TLOTTIE_FITZ_TYPE_6 = 5,
};

enum TlottieStatus {
    TLOTTIE_OK = 0,
    TLOTTIE_ERROR_INVALID_ARGUMENT = -1,
    TLOTTIE_ERROR_BUFFER_TOO_SMALL = -2,
    TLOTTIE_ERROR_RENDER = -3,
};

TLottieInstance *tlottie_new(const uint8_t *json_ptr, size_t json_len);
TLottieInstance *tlottie_new_with_options(
    const uint8_t *json_ptr,
    size_t json_len,
    uint32_t fitz_modifier,
    const TLottieLayerColorReplacement *replacements,
    size_t replacements_len,
    const TLottieColorReplacement *color_replacements,
    size_t color_replacements_len,
    uint32_t channel_order);
void tlottie_drop(TLottieInstance *renderer);
uint32_t tlottie_width(const TLottieInstance *renderer);
uint32_t tlottie_height(const TLottieInstance *renderer);
float tlottie_frame_rate(const TLottieInstance *renderer);
uint32_t tlottie_frame_count(const TLottieInstance *renderer);
int32_t tlottie_render(
    TLottieInstance *renderer,
    float frame,
    uint32_t width,
    uint32_t height,
    uint32_t *out,
    size_t out_len,
    uint32_t antialias);

#ifdef __cplusplus
}
#endif

#endif
