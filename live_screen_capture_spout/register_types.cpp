#include "register_types.h"
#include "core/object/class_db.h"
#include "live_screen_capture_spout.h"


void initialize_live_screen_capture_spout_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    ClassDB::register_class<LiveScreenCaptureSpout>();
}

void uninitialize_live_screen_capture_spout_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    // Nothing to do
}
