#include <furi.h>
#include <toolbox/protocols/protocol.h>
#include <toolbox/manchester_decoder.h>
#include "lfrfid_protocols.h"

#define EM4305_DECODED_DATA_SIZE (4)

#define EM4305_READ_SHORT_TIME_BASE  (256)
#define EM4305_READ_LONG_TIME_BASE   (512)
#define EM4305_READ_JITTER_TIME_BASE (100)

typedef struct {
    uint8_t data[EM4305_DECODED_DATA_SIZE];
    uint32_t encoded_data;
    uint8_t bit_count;
    ManchesterState manchester_state;
} ProtocolEM4305;

static uint16_t protocol_em4305_get_short_time_low(void) {
    return EM4305_READ_SHORT_TIME_BASE - EM4305_READ_JITTER_TIME_BASE;
}

static uint16_t protocol_em4305_get_short_time_high(void) {
    return EM4305_READ_SHORT_TIME_BASE + EM4305_READ_JITTER_TIME_BASE;
}

static uint16_t protocol_em4305_get_long_time_low(void) {
    return EM4305_READ_LONG_TIME_BASE - EM4305_READ_JITTER_TIME_BASE;
}

static uint16_t protocol_em4305_get_long_time_high(void) {
    return EM4305_READ_LONG_TIME_BASE + EM4305_READ_JITTER_TIME_BASE;
}

ProtocolEM4305* protocol_em4305_alloc(void) {
    return malloc(sizeof(ProtocolEM4305));
}

void protocol_em4305_free(ProtocolEM4305* proto) {
    free(proto);
}

uint8_t* protocol_em4305_get_data(ProtocolEM4305* proto) {
    return proto->data;
}

void protocol_em4305_decoder_start(ProtocolEM4305* proto) {
    memset(proto->data, 0, sizeof(proto->data));
    proto->encoded_data = 0;
    proto->bit_count = 0;
    manchester_advance(
        proto->manchester_state, ManchesterEventReset, &proto->manchester_state, NULL);
}

static bool protocol_em4305_decoder_feed_manchester_common(
    ProtocolEM4305* proto,
    bool level,
    uint32_t duration,
    bool invert_polarity) {
    bool result = false;
    ManchesterEvent event = ManchesterEventReset;

    if(duration > protocol_em4305_get_short_time_low() &&
       duration < protocol_em4305_get_short_time_high()) {
        if((!level) ^ invert_polarity) {
            event = ManchesterEventShortHigh;
        } else {
            event = ManchesterEventShortLow;
        }
    } else if(
        duration > protocol_em4305_get_long_time_low() &&
        duration < protocol_em4305_get_long_time_high()) {
        if((!level) ^ invert_polarity) {
            event = ManchesterEventLongHigh;
        } else {
            event = ManchesterEventLongLow;
        }
    }

    if(event != ManchesterEventReset) {
        bool data;
        bool data_ok =
            manchester_advance(proto->manchester_state, event, &proto->manchester_state, &data);

        if(data_ok) {
            proto->encoded_data = (proto->encoded_data << 1) | data;
            if(proto->bit_count < 32) proto->bit_count++;

            if(proto->bit_count >= 32) {
                proto->data[0] = proto->encoded_data >> 24;
                proto->data[1] = proto->encoded_data >> 16;
                proto->data[2] = proto->encoded_data >> 8;
                proto->data[3] = proto->encoded_data;
                result = true;
            }
        }
    }

    return result;
}

bool protocol_em4305_decoder_feed_manchester(ProtocolEM4305* proto, bool level, uint32_t duration) {
    return protocol_em4305_decoder_feed_manchester_common(proto, level, duration, false);
}

bool protocol_em4305_decoder_feed_biphase(ProtocolEM4305* proto, bool level, uint32_t duration) {
    return protocol_em4305_decoder_feed_manchester_common(proto, level, duration, true);
}

void protocol_em4305_render_data(ProtocolEM4305* protocol, FuriString* result) {
    furi_string_printf(
        result,
        "Data: 0x%02X%02X%02X%02X",
        protocol->data[0],
        protocol->data[1],
        protocol->data[2],
        protocol->data[3]);
}

const ProtocolBase protocol_em4305_manchester = {
    .name = "EM4305",
    .manufacturer = "EM-Micro",
    .data_size = EM4305_DECODED_DATA_SIZE,
    .features = LFRFIDFeatureASK,
    .validate_count = 2,
    .alloc = (ProtocolAlloc)protocol_em4305_alloc,
    .free = (ProtocolFree)protocol_em4305_free,
    .get_data = (ProtocolGetData)protocol_em4305_get_data,
    .decoder =
        {
            .start = (ProtocolDecoderStart)protocol_em4305_decoder_start,
            .feed = (ProtocolDecoderFeed)protocol_em4305_decoder_feed_manchester,
        },
    .render_data = (ProtocolRenderData)protocol_em4305_render_data,
    .render_brief_data = (ProtocolRenderData)protocol_em4305_render_data,
};

const ProtocolBase protocol_em4305_biphase = {
    .name = "EM4305/Biphase",
    .manufacturer = "EM-Micro",
    .data_size = EM4305_DECODED_DATA_SIZE,
    .features = LFRFIDFeatureASK,
    .validate_count = 2,
    .alloc = (ProtocolAlloc)protocol_em4305_alloc,
    .free = (ProtocolFree)protocol_em4305_free,
    .get_data = (ProtocolGetData)protocol_em4305_get_data,
    .decoder =
        {
            .start = (ProtocolDecoderStart)protocol_em4305_decoder_start,
            .feed = (ProtocolDecoderFeed)protocol_em4305_decoder_feed_biphase,
        },
    .render_data = (ProtocolRenderData)protocol_em4305_render_data,
    .render_brief_data = (ProtocolRenderData)protocol_em4305_render_data,
};
