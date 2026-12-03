# RtMidi 6.0.0 (https://github.com/thestk/rtmidi, MIT-licentie, zie LICENSE).
# Meegeleverd zodat het project zonder extra downloads bouwt. Per platform de juiste MIDI-API:
add_library(rtmidi STATIC RtMidi.cpp RtMidi.h)
target_include_directories(rtmidi PUBLIC ${CMAKE_CURRENT_SOURCE_DIR})

if(ANDROID)
    # Android-MIDI (AMidi) volgt bij de Android-build; tot dan bouwt het zonder MIDI
    target_compile_definitions(rtmidi PUBLIC __RTMIDI_DUMMY__)
elseif(WIN32)
    target_compile_definitions(rtmidi PUBLIC __WINDOWS_MM__)
    target_link_libraries(rtmidi PUBLIC winmm)
elseif(APPLE)
    target_compile_definitions(rtmidi PUBLIC __MACOSX_CORE__)
    target_link_libraries(rtmidi PUBLIC "-framework CoreMIDI" "-framework CoreAudio" "-framework CoreFoundation")
else()
    find_package(ALSA)
    if(ALSA_FOUND)
        target_compile_definitions(rtmidi PUBLIC __LINUX_ALSA__)
        target_link_libraries(rtmidi PUBLIC ALSA::ALSA pthread)
    else()
        message(WARNING "ALSA niet gevonden: de app bouwt zonder MIDI (installeer libasound2-dev)")
        target_compile_definitions(rtmidi PUBLIC __RTMIDI_DUMMY__)
    endif()
endif()
