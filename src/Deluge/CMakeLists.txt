# Deluge runs on the Windows 7 and later nodes only; it is not built with the
# XP toolset and never installed in the XP folder.
if(CMAKE_VS_PLATFORM_TOOLSET MATCHES "_xp$")
    message(STATUS "Deluge is not built with the XP toolset")
    return()
endif()

add_executable(Deluge WIN32
    main.cpp
    Deluge.rc
    Deluge.ico
)
target_link_libraries(Deluge PRIVATE user32 gdi32 comdlg32 shell32 ole32)
