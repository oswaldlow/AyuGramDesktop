// See tlottie.h: no animation loads on the Switch for now.
#include "tlottie.h"

TLottieInstance *tlottie_new(const uint8_t *json_ptr, size_t json_len)
{
    (void)json_ptr;
    (void)json_len;
    return NULL;
}

TLottieInstance *tlottie_new_with_options(
    const uint8_t *json_ptr,
    size_t json_len,
    uint32_t fitz_modifier,
    const TLottieLayerColorReplacement *replacements,
    size_t replacements_len,
    const TLottieColorReplacement *color_replacements,
    size_t color_replacements_len,
    uint32_t channel_order)
{
    (void)fitz_modifier;
    (void)replacements;
    (void)replacements_len;
    (void)color_replacements;
    (void)color_replacements_len;
    (void)channel_order;
    return tlottie_new(json_ptr, json_len);
}

void tlottie_drop(TLottieInstance *renderer)
{
    (void)renderer;
}

uint32_t tlottie_width(const TLottieInstance *renderer)
{
    (void)renderer;
    return 0;
}

uint32_t tlottie_height(const TLottieInstance *renderer)
{
    (void)renderer;
    return 0;
}

float tlottie_frame_rate(const TLottieInstance *renderer)
{
    (void)renderer;
    return 0.f;
}

uint32_t tlottie_frame_count(const TLottieInstance *renderer)
{
    (void)renderer;
    return 0;
}

int32_t tlottie_render(
    TLottieInstance *renderer,
    float frame,
    uint32_t width,
    uint32_t height,
    uint32_t *out,
    size_t out_len,
    uint32_t antialias)
{
    (void)renderer;
    (void)frame;
    (void)width;
    (void)height;
    (void)out;
    (void)out_len;
    (void)antialias;
    return TLOTTIE_ERROR_RENDER;
}
