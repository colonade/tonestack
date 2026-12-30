// Einstieg des Mothers-Drummer-Plugins für clap-wrapper (VST3): verweist auf die Funktionen aus engine/clap/mothersplugin.cpp
#include <clap/clap.h>
extern "C" {
bool mothers_entry_init(const char *path);
void mothers_entry_deinit();
const void *mothers_entry_factory(const char *id);
CLAP_EXPORT extern const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, mothers_entry_init, mothers_entry_deinit, mothers_entry_factory};
}
