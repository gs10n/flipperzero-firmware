#include "../lfrfid_i.h"
#include <lfrfid/tools/em4305.h>

void lfrfid_scene_read_em4305_on_enter(void* context) {
    LfRfid* app = context;
    ByteInput* byte_input = app->byte_input;

    app->em4305_address_input = app->em4305_address;

    byte_input_set_header_text(byte_input, "EM4305 Address (0-0F)");
    byte_input_set_result_callback(
        byte_input, lfrfid_text_input_callback, NULL, app, &app->em4305_address_input, 1);

    view_dispatcher_switch_to_view(app->view_dispatcher, LfRfidViewByteInput);
}

bool lfrfid_scene_read_em4305_on_event(void* context, SceneManagerEvent event) {
    LfRfid* app = context;
    bool consumed = false;

    if(event.type == SceneManagerEventTypeCustom) {
        if(event.event == LfRfidEventNext) {
            app->em4305_address = app->em4305_address_input & 0x0F;
            app->em4305_read_success = em4305_read_word(app->em4305_address, &app->em4305_data);
            scene_manager_next_scene(app->scene_manager, LfRfidSceneReadEm4305Result);
            consumed = true;
        }
    }

    return consumed;
}

void lfrfid_scene_read_em4305_on_exit(void* context) {
    UNUSED(context);
}
