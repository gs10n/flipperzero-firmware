#include "../lfrfid_i.h"

void lfrfid_scene_read_em4305_result_on_enter(void* context) {
    LfRfid* app = context;
    Widget* widget = app->widget;

    if(app->em4305_read_success) {
        widget_add_string_element(
            widget,
            64,
            16,
            AlignCenter,
            AlignCenter,
            FontPrimary,
            "Read EM4305");
        lfrfid_text_store_set(
            app, "Address: %u\nData: 0x%08lX", app->em4305_address, (unsigned long)app->em4305_data);
        widget_add_text_box_element(
            widget,
            0,
            26,
            128,
            34,
            AlignCenter,
            AlignTop,
            app->text_store,
            false);
    } else {
        widget_add_string_element(
            widget,
            64,
            24,
            AlignCenter,
            AlignCenter,
            FontPrimary,
            "Read Failed");
    }

    view_dispatcher_switch_to_view(app->view_dispatcher, LfRfidViewWidget);
}

bool lfrfid_scene_read_em4305_result_on_event(void* context, SceneManagerEvent event) {
    UNUSED(context);
    UNUSED(event);
    return false;
}

void lfrfid_scene_read_em4305_result_on_exit(void* context) {
    LfRfid* app = context;
    widget_reset(app->widget);
}
