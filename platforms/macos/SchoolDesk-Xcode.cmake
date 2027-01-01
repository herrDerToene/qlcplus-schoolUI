# SPDX-License-Identifier: Apache-2.0
# Development bundle. Qt and engine libraries are resolved via build-tree rpaths.
set(SCHOOL_DESK_QT "$ENV{QTDIR}" CACHE PATH "Local Qt installation for School Desk")
if(NOT EXISTS "${SCHOOL_DESK_QT}/plugins/platforms/libqcocoa.dylib")
    message(FATAL_ERROR "Use SchoolDesk-Xcode.command to configure Qt for this Mac")
endif()

set_target_properties(qlcplus PROPERTIES
    MACOSX_BUNDLE TRUE
    MACOSX_BUNDLE_INFO_PLIST "${CMAKE_CURRENT_LIST_DIR}/SchoolDesk-Info.plist.in"
    XCODE_GENERATE_SCHEME TRUE
    XCODE_ATTRIBUTE_PRODUCT_BUNDLE_IDENTIFIER "com.github.herrdertoene.schooldesk.local"
    XCODE_ATTRIBUTE_CODE_SIGN_IDENTITY "-"
    XCODE_ATTRIBUTE_CODE_SIGN_STYLE "Manual"
    XCODE_ATTRIBUTE_ENABLE_HARDENED_RUNTIME "NO"
    XCODE_SCHEME_ARGUMENTS "--locale;de_DE"
)

# Xcode signs the bundle after these build phases. Only copy changed files.
set(contents "$<TARGET_BUNDLE_DIR:qlcplus>/Contents")
add_custom_command(TARGET qlcplus POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory "${contents}/PlugIns" "${contents}/Resources/Translations"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_SOURCE_DIR}/resources/icons/qlcplus.icns" "${contents}/Resources/"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different "${CMAKE_BINARY_DIR}/ui/src/qlcplus_de_DE.qm" "${contents}/Resources/Translations/"
    VERBATIM)
foreach(plugin IN ITEMS artnet e131 loopback dmxusb midiplugin)
    add_dependencies(qlcplus ${plugin})
    add_custom_command(TARGET qlcplus POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different "$<TARGET_FILE:${plugin}>" "${contents}/PlugIns/"
        VERBATIM)
endforeach()
foreach(folder IN ITEMS platforms iconengines imageformats styles multimedia)
    if(IS_DIRECTORY "${SCHOOL_DESK_QT}/plugins/${folder}")
        add_custom_command(TARGET qlcplus POST_BUILD
            COMMAND ${CMAKE_COMMAND} -E copy_directory "${SCHOOL_DESK_QT}/plugins/${folder}" "${contents}/PlugIns/${folder}"
            VERBATIM)
    endif()
endforeach()
foreach(folder IN ITEMS Fixtures InputProfiles MidiTemplates ModifiersTemplates RGBScripts Gobos)
    string(TOLOWER "${folder}" source_folder)
    add_custom_command(TARGET qlcplus POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_directory "${CMAKE_SOURCE_DIR}/resources/${source_folder}" "${contents}/Resources/${folder}"
        VERBATIM)
endforeach()
