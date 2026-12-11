// Einstieg des Etlusch-Plugins für clap-wrapper (VST3): verweist auf die Funktionen aus engine/clap/etluschplugin.cpp
#include <clap/clap.h>
extern "C" {
bool etlusch_entry_init(const char *path);
void etlusch_entry_deinit();
const void *etlusch_entry_factory(const char *id);
CLAP_EXPORT extern const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, etlusch_entry_init, etlusch_entry_deinit, etlusch_entry_factory};
}
