#include "../lfrfid_i.h"
#include <lfrfid/tools/em4305.h>

#define EM4305_READ_RETRY_DELAY_MS (100)

typedef struct {
    FuriTimer* timer;
    bool reading;
} LfRfidReadEm4305State;

static void lfrfid_scene_read_em4305_timer_callback(void* context) {
    LfRfid* app = context;
    view_dispatcher_send_custom_event(app->view_dispatcher, LfRfidEventReadDone);
}

void lfrfid_scene_read_em4305_on_enter(void* context) {
    LfRfid* app = context;
    ByteInput* byte_input = app->byte_input;

    LfRfidReadEm4305State* state = malloc(sizeof(LfRfidReadEm4305State));
    state->timer = furi_timer_alloc(lfrfid_scene_read_em4305_timer_callback, FuriTimerTypeOnce, app);
    state->reading = false;
    scene_manager_set_scene_state(app->scene_manager, LfRfidSceneReadEm4305, (uint32_t)state);

    app->em4305_address_input = app->em4305_address;

    byte_input_set_header_text(byte_input, "EM4305 Address (0-0F)");
    byte_input_set_result_callback(
        byte_input, lfrfid_text_input_callback, NULL, app, &app->em4305_address_input, 1);

    view_dispatcher_switch_to_view(app->view_dispatcher, LfRfidViewByteInput);
}

bool lfrfid_scene_read_em4305_on_event(void* context, SceneManagerEvent event) {
    LfRfid* app = context;
    Popup* popup = app->popup;
    LfRfidReadEm4305State* state =
        (LfRfidReadEm4305State*)scene_manager_get_scene_state(app->scene_manager, LfRfidSceneReadEm4305);
    bool consumed = false;

    furi_assert(state);

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == LfRfidEventNext) {
            app->em4305_address = app->em4305_address_input & 0x0F;

            popup_set_icon(popup, 0, 8, &I_NFC_manual_60x50);
            popup_set_header(popup, "Reading EM4305", 94, 16, AlignCenter, AlignTop);
            lfrfid_text_store_set(app, "Address: %u", app->em4305_address);
            popup_set_text(popup, app->text_store, 94, 34, AlignCenter, AlignTop);
            view_dispatcher_switch_to_view(app->view_dispatcher, LfRfidViewPopup);

            state->reading = true;
            furi_timer_start(state->timer, 1);
            consumed = true;
        } else if(event.event == LfRfidEventReadDone && state->reading) {
            app->em4305_read_success = em4305_read_word(app->em4305_address, &app->em4305_data);
            if(app->em4305_read_success) {
                scene_manager_next_scene(app->scene_manager, LfRfidSceneReadEm4305Result);
            } else {
                furi_timer_start(state->timer, EM4305_READ_RETRY_DELAY_MS);
            }
            consumed = true;
        }
    }

    return consumed;
}

void lfrfid_scene_read_em4305_on_exit(void* context) {
    LfRfid* app = context;

    LfRfidReadEm4305State* state =
        (LfRfidReadEm4305State*)scene_manager_get_scene_state(app->scene_manager, LfRfidSceneReadEm4305);
    furi_assert(state);

    furi_timer_stop(state->timer);
    furi_timer_free(state->timer);
    free(state);

    scene_manager_set_scene_state(app->scene_manager, LfRfidSceneReadEm4305, 0);
    popup_reset(app->popup);
}
