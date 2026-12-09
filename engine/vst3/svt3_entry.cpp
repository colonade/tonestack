// Einstieg des AmpFett-SVT-3PRO-Plugins für clap-wrapper (VST3): verweist auf die Funktionen aus engine/clap/svt3plugin.cpp
#include <clap/clap.h>
extern "C" {
bool svt3_entry_init(const char *path);
void svt3_entry_deinit();
const void *svt3_entry_factory(const char *id);
CLAP_EXPORT extern const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, svt3_entry_init, svt3_entry_deinit, svt3_entry_factory};
}
