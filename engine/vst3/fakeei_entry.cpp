// Einstieg des FakeEi-MFC42-Plugins für clap-wrapper (VST3): verweist auf die Funktionen aus engine/clap/fakeeiplugin.cpp
#include <clap/clap.h>
extern "C" {
bool fakeei_entry_init(const char *path);
void fakeei_entry_deinit();
const void *fakeei_entry_factory(const char *id);
CLAP_EXPORT extern const clap_plugin_entry_t clap_entry = {CLAP_VERSION_INIT, fakeei_entry_init, fakeei_entry_deinit, fakeei_entry_factory};
}
