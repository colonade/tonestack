// Einstieg des Kaskade-42-Plugins für clap-wrapper (VST3): verweist auf die Funktionen aus engine/clap/kaskadeplugin.cpp
#include <clap/clap.h>
extern "C" {
bool kaskade_entry_init(const char *path);
void kaskade_entry_deinit();
const void *kaskade_entry_factory(const char *id);
CLAP_EXPORT extern const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, kaskade_entry_init, kaskade_entry_deinit, kaskade_entry_factory};
}
