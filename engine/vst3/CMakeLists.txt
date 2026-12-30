# VST3-Fassungen der CLAP-Plugins über clap-wrapper (free-audio, MIT) und das VST3-SDK (Steinberg, MIT seit 3.8).
# Derselbe Plugin-Code wie die CLAP-Fassung (engine/clap/plugin.cpp, yplugin.cpp, b15plugin.cpp), als statische Bibliothek; der Wrapper
# übersetzt VST3 ↔ CLAP. Beide SDKs werden beim ersten Konfigurieren in festen Versionen aus GitHub geholt.
#
#   cmake -S engine/vst3 -B engine/build/vst3 -G Ninja -DCMAKE_BUILD_TYPE=Release
#   cmake --build engine/build/vst3
#   → engine/build/vst3/Laney_AOR50.vst3, Lametta_B100II.vst3, AmpFett_B15NF.vst3, GK_800RB.vst3, Lametta_G100.vst3, Lametta_B100III.vst3, AmpFett_SVTCL.vst3, Wien_EQ.vst3, AmpFett_76.vst3, Loldano_SLO100.vst3, Kaiserin_Reverb.vst3, Blech_140.vst3, Wisent_Echoreck.vst3, Viereck_34.vst3, Cultec_EQ1A.vst3, AmpFett_SVT3PRO.vst3, FakeEi_MFC42.vst3, Etlusch.vst3, Mothers_Drummer.vst3   (Ordner-Bundles, so nach ~/.vst3 kopieren)
# macOS (Xcode-Befehlszeilenwerkzeuge, cmake, ninja): dieselben Befehle; gebaut werden VST3 und Audio Unit (AUv2, .component)
# für Apple Silicon und Intel, mit Frontplatte (NSView + CoreGraphics: clap/macview.mm, clap/cairo_cg.hpp).
# Windows (x86-64, ab 2026-11-21): unter Linux mit MinGW-w64 übersetzt (engine/win/build.sh, Werkzeugkette engine/win/mingw64.cmake),
# gebaut werden VST3 und CLAP, mit Frontplatte (HWND + Cairo: clap/winview.cpp, clap/cairo_win.hpp); Cairo und pixman statisch
# aus TS_CAIRO_PREFIX (engine/win/build-cairo.sh), Laufzeitbibliotheken statisch (keine DLL außer denen von Windows).
cmake_minimum_required(VERSION 3.21)
if (APPLE)
  set(CMAKE_OSX_ARCHITECTURES "arm64;x86_64" CACHE STRING "")
  set(CMAKE_OSX_DEPLOYMENT_TARGET "11.0" CACHE STRING "")
endif()
project(tonestack-vst3 LANGUAGES C CXX)
if (APPLE)
  enable_language(OBJC OBJCXX)   # die AUv2- und VST3-Wrapper enthalten Objective-C++
endif()
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_POSITION_INDEPENDENT_CODE ON)
set(CMAKE_CXX_VISIBILITY_PRESET hidden)
set(CMAKE_OBJCXX_VISIBILITY_PRESET hidden)   # auch macview.mm (tsmac::*) nicht exportieren
set(CMAKE_VISIBILITY_INLINES_HIDDEN ON)
if (NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE Release)
endif()

# Linux (ab 2026-11-27): gehärtet wie Debians dpkg-buildflags (hardening=+all) – _FORTIFY_SOURCE, Stack-Schutz, Sprungziel-Schutz, RELRO und
# sofortiges Binden (BIND_NOW) – und ohne Symboltabelle (-s; die exportierten Einstiege bleiben). Gilt für alle Quellen samt clap-wrapper und VST3-SDK,
# darum vor FetchContent. Dieselben Schalter wie die CLAP-Fassung in engine/build.sh.
if (CMAKE_SYSTEM_NAME STREQUAL "Linux")
  get_filename_component(TS_ENGINE "${CMAKE_CURRENT_SOURCE_DIR}/.." ABSOLUTE)
  if (CMAKE_SYSTEM_PROCESSOR MATCHES "^(x86_64|AMD64)$")
    set(TS_CFI "-fcf-protection")
  elseif (CMAKE_SYSTEM_PROCESSOR MATCHES "^(aarch64|arm64)$")
    set(TS_CFI "-mbranch-protection=standard -ffp-contract=off")   # ohne FMA-Zusammenziehen: rechnet wie x86-64 und WebAssembly
  else()
    set(TS_CFI "")
  endif()
  set(TS_HARD_C "-U_FORTIFY_SOURCE -D_FORTIFY_SOURCE=3 -fstack-protector-strong -fstack-clash-protection ${TS_CFI} -ffile-prefix-map=${TS_ENGINE}/=")
  string(APPEND CMAKE_C_FLAGS " ${TS_HARD_C}")
  string(APPEND CMAKE_CXX_FLAGS " ${TS_HARD_C}")
  string(APPEND CMAKE_SHARED_LINKER_FLAGS " -Wl,-z,relro -Wl,-z,now -s")
  string(APPEND CMAKE_MODULE_LINKER_FLAGS " -Wl,-z,relro -Wl,-z,now -s")
endif()

# clap-wrapper fest auf einen geprüften Stand (2026-10-20); er holt CLAP 1.2.10 und VST3-SDK 3.8.0 selbst (CPM)
set(CLAP_WRAPPER_DOWNLOAD_DEPENDENCIES TRUE CACHE BOOL "" FORCE)
set(CLAP_WRAPPER_BUILD_TESTS OFF CACHE BOOL "" FORCE)
include(FetchContent)
FetchContent_Declare(clap-wrapper
  GIT_REPOSITORY https://github.com/free-audio/clap-wrapper.git
  GIT_TAG 806bba0a5f792e3966b99c1561ab9952d3316d7c)
FetchContent_MakeAvailable(clap-wrapper)

if (WIN32)
  set(TS_CAIRO_PREFIX "" CACHE PATH "Ordner mit include/cairo und lib/libcairo.a, lib/libpixman-1.a (engine/win/build-cairo.sh)")
  if (NOT EXISTS "${TS_CAIRO_PREFIX}/lib/libcairo.a")
    message(FATAL_ERROR "Cairo für Windows fehlt: -DTS_CAIRO_PREFIX=… (engine/win/build-cairo.sh)")
  endif()
elseif (NOT APPLE)
  find_package(PkgConfig REQUIRED)
  pkg_check_modules(GUI REQUIRED IMPORTED_TARGET cairo x11)
endif()

set(E ${CMAKE_CURRENT_SOURCE_DIR}/..)
function(tonestack_plugin name src entry outname bundle version aucode)
  # optional achtes Argument: Typ der Audio Unit (Grundwert aufx = Effekt; aumu = Instrument)
  set(autype "aufx")
  if (ARGC GREATER 7)
    set(autype "${ARGV7}")
  endif()
  if (APPLE)
    add_library(${name}-impl STATIC ${E}/clap/${src} ${E}/clap/macview.mm)
    set_source_files_properties(${E}/clap/macview.mm TARGET_DIRECTORY ${name}-impl PROPERTIES COMPILE_OPTIONS "-fobjc-arc")
  elseif (WIN32)
    add_library(${name}-impl STATIC ${E}/clap/${src} ${E}/clap/winview.cpp)
  else()
    add_library(${name}-impl STATIC ${E}/clap/${src})
  endif()
  target_include_directories(${name}-impl PRIVATE ${E}/src ${E}/gen ${E}/third_party)
  target_compile_definitions(${name}-impl PRIVATE TONESTACK_CLAP_FIRST=1)
  target_compile_options(${name}-impl PRIVATE -O3 -fmacro-prefix-map=${E}/third_party/=)
  if (APPLE)
    target_compile_definitions(${name}-impl PRIVATE TS_VIEW_CLASS=TSView_${name})   # eigener Klassenname je Plugin
    target_link_libraries(${name}-impl PUBLIC clap "-framework Cocoa" "-framework CoreGraphics" "-framework CoreText")
    set(FORMATS CLAP VST3 AUV2)
  elseif (WIN32)
    target_include_directories(${name}-impl PRIVATE ${TS_CAIRO_PREFIX}/include/cairo)
    target_compile_definitions(${name}-impl PRIVATE CAIRO_WIN32_STATIC_BUILD=1)
    target_link_libraries(${name}-impl PUBLIC clap ${TS_CAIRO_PREFIX}/lib/libcairo.a ${TS_CAIRO_PREFIX}/lib/libpixman-1.a
      gdi32 msimg32 dwrite d2d1 windowscodecs user32 ole32 uuid)
    set(FORMATS CLAP VST3)
  else()
    target_link_libraries(${name}-impl PUBLIC PkgConfig::GUI clap)   # clap: Header für die Einstiegsdatei
    set(FORMATS CLAP VST3)
  endif()
  make_clapfirst_plugins(
    TARGET_NAME ${name}
    IMPL_TARGET ${name}-impl
    OUTPUT_NAME "${outname}"
    ENTRY_SOURCE ${CMAKE_CURRENT_SOURCE_DIR}/${entry}
    BUNDLE_IDENTIFIER "${bundle}"
    BUNDLE_VERSION "${version}"
    COPY_AFTER_BUILD FALSE
    PLUGIN_FORMATS ${FORMATS}   # CLAP verlangt der Wrapper hier; unter Linux wird die CLAP aus engine/build.sh ausgeliefert
    AUV2_MANUFACTURER_NAME "tonestack"
    AUV2_MANUFACTURER_CODE "Tnst"
    AUV2_SUBTYPE_CODE "${aucode}"
    AUV2_INSTRUMENT_TYPE "${autype}"
    WINDOWS_FOLDER_VST3 TRUE   # Windows: Ordner-Bundle wie unter Linux/macOS (Steinberg-Empfehlung seit VST 3.6.10)
    ASSET_OUTPUT_DIRECTORY ${CMAKE_BINARY_DIR})
  if (WIN32)
    # alles statisch (libstdc++, libgcc, winpthreads): die DLL braucht nur Windows-eigene Bibliotheken
    target_link_options(${name}_vst3 PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--no-insert-timestamp ${E}/win/vst3.def)   # .def: nur die Einstiege exportieren
    target_link_options(${name}_clap PRIVATE -static -static-libgcc -static-libstdc++ -Wl,--no-insert-timestamp ${E}/win/clap.def)
    set_target_properties(${name}_vst3 ${name}_clap PROPERTIES PREFIX "")   # MinGW setzte sonst „lib“ davor
  elseif (NOT APPLE)
    # wie die CLAP-Fassung: libstdc++/libgcc statisch, damit nur glibc ≥ 2.38 nötig ist
    target_link_options(${name}_vst3 PRIVATE -static-libgcc -static-libstdc++ -Wl,--version-script=${CMAKE_CURRENT_SOURCE_DIR}/exports.map)
    # wie dh_strip: Abschnitte .comment (Übersetzer-Kennung) und .note entfernen (ab 2026-11-27; Lintian: binary-has-unneeded-section)
    add_custom_command(TARGET ${name}_vst3 POST_BUILD COMMAND ${CMAKE_STRIP} --remove-section=.comment --remove-section=.note $<TARGET_FILE:${name}_vst3> VERBATIM)
  endif()
endfunction()

# Version aus TS_VERSION der Quelle (ab 2026-11-03; vorher von Hand doppelt gepflegt): daraus macht clap-wrapper die Audio-Unit-Version,
# an der Logic erkennt, dass es das Plugin neu prüfen (und neue Parameter einlesen) muss
function(ts_version src out)
  file(STRINGS ${E}/clap/${src} line REGEX "#define TS_VERSION \"[^\"]*\"")
  string(REGEX REPLACE ".*TS_VERSION \"([^\"]*)\".*" "\\1" v "${line}")
  if (NOT v MATCHES "^[0-9]+\\.[0-9]+$")
    message(FATAL_ERROR "TS_VERSION in ${src} nicht gefunden")
  endif()
  set(${out} ${v} PARENT_SCOPE)
endfunction()
ts_version(plugin.cpp LV)
ts_version(yplugin.cpp YV)
ts_version(b15plugin.cpp BV)
ts_version(gkplugin.cpp GV)
ts_version(g100plugin.cpp G1V)
ts_version(b3plugin.cpp B3V)
ts_version(svtplugin.cpp SVV)
ts_version(weqplugin.cpp WQV)
ts_version(u76plugin.cpp U76V)
ts_version(sloplugin.cpp LOV)
ts_version(kaiplugin.cpp KAV)
ts_version(blechplugin.cpp BLV)
ts_version(wisentplugin.cpp WIV)
ts_version(viereckplugin.cpp VRV)
ts_version(cultecplugin.cpp CTV)
ts_version(svt3plugin.cpp S3V)
ts_version(fakeeiplugin.cpp KSV)
ts_version(etluschplugin.cpp ETV)
ts_version(mothersplugin.cpp MDV)
message(STATUS "tonestack: Laney ${LV}, Yamaha ${YV}, AmpFett ${BV}, GK ${GV}, G100 ${G1V}, B100-III ${B3V}, SVT-CL ${SVV}, Wien EQ ${WQV}, AmpFett 76 ${U76V}, Loldano ${LOV}, Kaiserin Reverb ${KAV}, Blech 140 ${BLV}, Wisent Echoreck ${WIV}, Viereck 34 ${VRV}, Cultec EQ-1A ${CTV}, SVT-3PRO ${S3V}, FakeEi MFC42 ${KSV}, Etlusch ${ETV}, Mothers Drummer ${MDV}")
tonestack_plugin(laney  plugin.cpp  laney_entry.cpp  Laney_AOR50   de.tonestack.laney-aor50.vst3   ${LV} Lany)
tonestack_plugin(yamaha yplugin.cpp yamaha_entry.cpp Lametta_B100II de.tonestack.lametta-b100ii.vst3 ${YV} B100)
tonestack_plugin(b15    b15plugin.cpp b15_entry.cpp AmpFett_B15NF de.tonestack.ampfett-b15nf.vst3  ${BV} AFB1)
tonestack_plugin(gk     gkplugin.cpp  gk_entry.cpp  GK_800RB      de.tonestack.gk-800rb.vst3       ${GV} GK8R)
tonestack_plugin(g100   g100plugin.cpp g100_entry.cpp Lametta_G100 de.tonestack.lametta-g100.vst3    ${G1V} YG10)
tonestack_plugin(b3     b3plugin.cpp  b3_entry.cpp  Lametta_B100III de.tonestack.lametta-b100iii.vst3 ${B3V} YB3A)
tonestack_plugin(svt    svtplugin.cpp svt_entry.cpp AmpFett_SVTCL de.tonestack.ampfett-svtcl.vst3 ${SVV} AFSV)
tonestack_plugin(weq    weqplugin.cpp weq_entry.cpp Wien_EQ       de.tonestack.wien-eq.vst3        ${WQV} WEQ5)
tonestack_plugin(u76    u76plugin.cpp u76_entry.cpp AmpFett_76    de.tonestack.ampfett-76.vst3     ${U76V} AF76)
tonestack_plugin(slo    sloplugin.cpp slo_entry.cpp Loldano_SLO100 de.tonestack.loldano-slo100.vst3 ${LOV} LSLO)
tonestack_plugin(kai    kaiplugin.cpp kai_entry.cpp Kaiserin_Reverb de.tonestack.kaiserin-reverb.vst3 ${KAV} KAIR)
tonestack_plugin(blech  blechplugin.cpp blech_entry.cpp Blech_140 de.tonestack.blech-140.vst3 ${BLV} BL14)
tonestack_plugin(wisent wisentplugin.cpp wisent_entry.cpp Wisent_Echoreck de.tonestack.wisent-echoreck.vst3 ${WIV} WSEC)
tonestack_plugin(viereck viereckplugin.cpp viereck_entry.cpp Viereck_34 de.tonestack.viereck-34.vst3 ${VRV} VR34)
tonestack_plugin(cultec cultecplugin.cpp cultec_entry.cpp Cultec_EQ1A de.tonestack.cultec-eq1a.vst3 ${CTV} CEQ1)
tonestack_plugin(svt3   svt3plugin.cpp svt3_entry.cpp AmpFett_SVT3PRO de.tonestack.ampfett-svt3pro.vst3 ${S3V} AFS3)
tonestack_plugin(fakeei fakeeiplugin.cpp fakeei_entry.cpp FakeEi_MFC42 de.tonestack.fakeei-mfc42.vst3 ${KSV} FEMC)
tonestack_plugin(etlusch etluschplugin.cpp etlusch_entry.cpp Etlusch de.tonestack.etlusch.vst3 ${ETV} ETLS)
# Mothers Drummer: Klangerzeuger, als Audio Unit ein Instrument (aumu, ab 2026-12-30 auf Wunsch des Nutzers); auf dem Mac ohne Audioeingang
tonestack_plugin(mothers mothersplugin.cpp mothers_entry.cpp Mothers_Drummer de.tonestack.mothersdrummer.vst3 ${MDV} MDRM aumu)
