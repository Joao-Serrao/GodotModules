#include "register_types.h"

#include "core/object/class_db.h"  // For ClassDB
#include "live_screen_capture.h"   // Your class header

using namespace godot;

void initialize_live_screen_capture_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    ClassDB::register_class<LiveScreenCapture>();
}

void uninitialize_live_screen_capture_module(ModuleInitializationLevel p_level) {
    if (p_level != MODULE_INITIALIZATION_LEVEL_SCENE) return;
    // Nothing to do
}
