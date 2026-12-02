# Siv3D (OpenSiv3D 0.6.16) for MSVC on Windows.
#   SIV3D_DIR         : -DSIV3D_DIR=<root>  -> C:/Siv3D_0.6.16  -> env SIV3D_0_6_16
#   SIV3D_ENGINE_DIR  : Siv3D's App/engine folder (shaders, fonts ... embedded through Resource.rc).
#                       Copy it from any Siv3D project, or pass -DSIV3D_ENGINE_DIR=<path>/App/engine.

if(NOT WIN32)
    message(FATAL_ERROR "exe-cpp-framework currently supports Windows (MSVC) only.")
endif()

if(NOT SIV3D_DIR)
    if(EXISTS "C:/Siv3D_0.6.16/include/Siv3D.hpp")
        set(SIV3D_DIR "C:/Siv3D_0.6.16" CACHE PATH "OpenSiv3D 0.6.16 root")
    elseif(DEFINED ENV{SIV3D_0_6_16})
        set(SIV3D_DIR "$ENV{SIV3D_0_6_16}" CACHE PATH "OpenSiv3D 0.6.16 root")
    endif()
endif()
if(NOT SIV3D_DIR OR NOT EXISTS "${SIV3D_DIR}/include/Siv3D.hpp")
    message(FATAL_ERROR "Siv3D not found. Install OpenSiv3D 0.6.16 and set SIV3D_0_6_16, or pass -DSIV3D_DIR=<root>.")
endif()

function(exe_framework_use_siv3d target)
    target_include_directories(${target} PUBLIC "${SIV3D_DIR}/include" "${SIV3D_DIR}/include/ThirdParty")
    target_compile_definitions(${target} PUBLIC
        _ENABLE_EXTENDED_ALIGNED_STORAGE
        _SILENCE_CXX20_CISO646_REMOVED_WARNING
        _SILENCE_ALL_CXX23_DEPRECATION_WARNINGS
        _SILENCE_ALL_MS_EXT_DEPRECATION_WARNINGS)
    # Siv3D needs UTF-8 sources and a correct __cplusplus everywhere; the warning level stays private to each target.
    target_compile_options(${target} PUBLIC "$<$<COMPILE_LANGUAGE:CXX>:/utf-8;/Zc:__cplusplus>")
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/permissive-;/W4;/wd26451;/wd26812>")
    target_link_directories(${target} PUBLIC "${SIV3D_DIR}/lib/Windows")
    target_link_libraries(${target} PUBLIC
        "$<$<CONFIG:Debug>:${SIV3D_DIR}/lib/Windows/Siv3D_d.lib>"
        "$<$<NOT:$<CONFIG:Debug>>:${SIV3D_DIR}/lib/Windows/Siv3D.lib>"
        delayimp.lib)
endfunction()

# exe_framework_add_game(<target> APP_DIR <dir with Resource.rc> SOURCES <files...>)
#   Builds a Siv3D game exe into APP_DIR (the working directory, like Siv3D projects).
function(exe_framework_add_game target)
    cmake_parse_arguments(ARG "" "APP_DIR" "SOURCES" ${ARGN})

    # Siv3D engine resources must sit in APP_DIR/engine (Resource.rc embeds them).
    if(NOT EXISTS "${ARG_APP_DIR}/engine/shader")
        if(NOT SIV3D_ENGINE_DIR AND DEFINED ENV{SIV3D_ENGINE_DIR})
            set(SIV3D_ENGINE_DIR "$ENV{SIV3D_ENGINE_DIR}")
        endif()
        if(SIV3D_ENGINE_DIR AND EXISTS "${SIV3D_ENGINE_DIR}/shader")
            message(STATUS "exe-cpp-framework: copying Siv3D engine from ${SIV3D_ENGINE_DIR}")
            file(COPY "${SIV3D_ENGINE_DIR}/" DESTINATION "${ARG_APP_DIR}/engine")
            if(EXISTS "${SIV3D_ENGINE_DIR}/../dll")
                file(COPY "${SIV3D_ENGINE_DIR}/../dll/" DESTINATION "${ARG_APP_DIR}/dll")
            endif()
        else()
            message(FATAL_ERROR "Siv3D engine folder missing: put Siv3D's App/engine into ${ARG_APP_DIR}/engine, "
                "or pass -DSIV3D_ENGINE_DIR=<some Siv3D project>/App/engine.")
        endif()
    endif()

    enable_language(RC)
    add_executable(${target} WIN32 ${ARG_SOURCES} "${ARG_APP_DIR}/Resource.rc")
    target_link_libraries(${target} PRIVATE ExeFramework::ExeFramework)
    target_compile_options(${target} PRIVATE "$<$<COMPILE_LANGUAGE:CXX>:/permissive-;/W4;/wd26451;/wd26812>")
    set_source_files_properties("${ARG_APP_DIR}/Resource.rc" PROPERTIES COMPILE_FLAGS "/I\"${SIV3D_DIR}/include\"")
    foreach(_dll IN ITEMS advapi32 crypt32 dwmapi gdi32 imm32 ole32 oleaut32 opengl32 shell32 shlwapi user32 winmm ws2_32)
        target_link_options(${target} PRIVATE "/DELAYLOAD:${_dll}.dll")
    endforeach()
    target_link_options(${target} PRIVATE /DEBUG)
    set_target_properties(${target} PROPERTIES
        RUNTIME_OUTPUT_DIRECTORY "${ARG_APP_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_DEBUG "${ARG_APP_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELEASE "${ARG_APP_DIR}"
        RUNTIME_OUTPUT_DIRECTORY_RELWITHDEBINFO "${ARG_APP_DIR}"
        OUTPUT_NAME_DEBUG "${target}(debug)"
        VS_DEBUGGER_WORKING_DIRECTORY "${ARG_APP_DIR}")
endfunction()
