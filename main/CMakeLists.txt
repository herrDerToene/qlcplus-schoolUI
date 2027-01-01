set(module_name "qlcplus")

add_executable(${module_name} WIN32
    main.cpp
    schooldesk.cpp
    schoolprofile.cpp
    ../fixtureeditor/rangebar.cpp ../fixtureeditor/rangebar.h
    schoolicons.qrc
)

set_target_properties(${module_name} PROPERTIES AUTORCC ON)
# Reuse the standalone QXF editor widgets inside the patch dialog.
foreach(widget addchannelsdialog capabilitywizard editchannel edithead editmode editphysical fixtureeditor)
    target_sources(${module_name} PRIVATE
        ../fixtureeditor/${widget}.cpp ../fixtureeditor/${widget}.h ../fixtureeditor/${widget}.ui)
endforeach()
set(editor_ts "${CMAKE_CURRENT_SOURCE_DIR}/../fixtureeditor/fixtureeditor_de_DE.ts")
set(editor_qm "${CMAKE_CURRENT_BINARY_DIR}/school_editor.qm")
add_custom_command(OUTPUT "${editor_qm}"
    COMMAND Qt${QT_MAJOR_VERSION}::lrelease "${editor_ts}" -qm "${editor_qm}"
    DEPENDS "${editor_ts}" VERBATIM)
configure_file(editor.qrc.in editor.qrc @ONLY)
target_sources(${module_name} PRIVATE "${editor_qm}" "${CMAKE_CURRENT_BINARY_DIR}/editor.qrc")

option(SCHOOL_DESK_DEFAULT "Start the Widgets executable in School Desk mode" OFF)
if(SCHOOL_DESK_DEFAULT)
    target_compile_definitions(${module_name} PRIVATE SCHOOL_DESK_DEFAULT)
endif()

target_include_directories(${module_name} PRIVATE
    ../engine/src
    ../ui/src
    ../ui/src/virtualconsole
    ../webaccess/src
)

target_link_libraries(${module_name} PRIVATE
    Qt${QT_MAJOR_VERSION}::Core
    Qt${QT_MAJOR_VERSION}::Gui
    Qt${QT_MAJOR_VERSION}::Widgets
    qlcplusengine
    qlcplusui
    qlcpluswebaccess
)


if(QT_VERSION_MAJOR EQUAL 5)
    qt5_add_resources(qlcplusui_resource_files ${CMAKE_SOURCE_DIR}/ui/src/qlcui.qrc)
    target_sources(${module_name} PRIVATE
        ${qlcplusui_resource_files}
    )
endif()

if(WIN32 OR APPLE)
    target_sources(${module_name} PRIVATE
        ../ui/src/debugbox.cpp ../ui/src/debugbox.h ../ui/src/debugbox.ui
    )
endif()

if(WIN32)
    target_sources(${module_name} PRIVATE
        main.rc
    )
endif()

if(qmlui OR (QT_VERSION_MAJOR GREATER 5))
    target_link_libraries(${module_name} PRIVATE
        Qt${QT_MAJOR_VERSION}::Qml
    )
else()
    target_link_libraries(${module_name} PRIVATE
        Qt${QT_MAJOR_VERSION}::Script
    )
endif()

if(APPLE AND XCODE AND SCHOOL_DESK_DEFAULT)
    include("${CMAKE_SOURCE_DIR}/platforms/macos/SchoolDesk-Xcode.cmake")
else()
    install(TARGETS ${module_name}
        DESTINATION ${INSTALLROOT}/${BINDIR}
    )
endif()

# Consider using qt_generate_deploy_app_script() for app deployment if
# the project can use Qt 6.3. In that case rerun qmake2cmake with
# --min-qt-version=6.3.
