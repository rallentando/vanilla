cmake_minimum_required(VERSION 3.21)

# the version lives in 'VERSION', which the sources include as a header.
file(READ "${CMAKE_CURRENT_SOURCE_DIR}/VERSION" VANILLA_VERSION_HEADER)
string(REGEX MATCH "\"([0-9]+\\.[0-9]+\\.[0-9]+)\"" _ "${VANILLA_VERSION_HEADER}")
if(NOT CMAKE_MATCH_1)
    message(FATAL_ERROR "cannot read VANILLA_VERSION out of the 'VERSION' file.")
endif()

project(vanilla VERSION ${CMAKE_MATCH_1} LANGUAGES CXX)

find_package(Qt6 6.8 REQUIRED COMPONENTS
    Core Gui Widgets Xml Network
    OpenGL OpenGLWidgets
    WebChannel
    Multimedia MultimediaWidgets
    Qml Quick QuickWidgets
    LinguistTools)

# optional in the same sense as 'qtHaveModule()' in the '.pro'.
find_package(Qt6 6.8 QUIET COMPONENTS PrintSupport)

# a build which draws pages with Edge WebView2 and nothing else (D-779): no
# Qt WebEngine, and no Qt WebView either, whose plugins would bring it back
# into the package.
option(VANILLA_EDGE_ONLY
    "Build with Edge WebView2 as the only web view, without Qt WebEngine and Qt WebView (Windows x64)" OFF)
if(NOT VANILLA_EDGE_ONLY)
    find_package(Qt6 6.8 QUIET COMPONENTS WebEngineCore WebEngineWidgets WebEngineQuick)
endif()

qt_standard_project_setup(REQUIRES 6.8)

# the '.qrc' files are compiled where they sit, the same way qmake did it.
set(CMAKE_AUTORCC ON)

if(APPLE)
    enable_language(OBJCXX)
endif()

set(VANILLA_HEADERS
    src/app/application.hpp
    src/app/extensionhost.hpp
    src/app/extensioncontroller.hpp
    src/ui/extensionbar.hpp
    src/ui/panelwindow.hpp
    src/ui/siteinfo.hpp
    src/ui/sidepanels.hpp
    src/ui/docktitlebar.hpp
    src/view/webengine/webengineextensions.hpp
    src/app/saveflow.hpp
    src/app/shutdownflow.hpp
    src/input/actionmapper.hpp
    src/ui/mainwindow.hpp
    src/ui/titlebar.hpp
    src/app/saver.hpp
    src/core/lightnode.hpp
    src/core/devicescale.hpp
    src/core/treeserializer.hpp
    src/core/bookmarkio.hpp
    src/core/settingsio.hpp
    src/core/inputmap.hpp
    src/core/inputmapschema.hpp
    src/core/menuschema.hpp
    src/core/commandmap.hpp
    src/core/actiontext.hpp
    src/core/searchsuggest.hpp
    src/core/commandframe.hpp
    src/core/certificatepolicy.hpp
    src/core/fileoperation.hpp
    src/core/fileexchange.hpp
    src/core/windowledger.hpp
    src/core/windowframereveal.hpp
    src/core/windowframehit.hpp
    src/core/useragent.hpp
    src/core/cdpshims.hpp
    src/core/extensioncopy.hpp
    src/core/extensionhostwire.hpp
    src/core/extensionmainscripts.hpp
    src/core/extensionalarms.hpp
    src/core/extensionuserscripts.hpp
    src/core/extensionui.hpp
    src/core/dnrrules.hpp
    src/core/downloadname.hpp
    src/core/referrer.hpp
    src/core/passwordpolicy.hpp
    src/core/urlorigin.hpp
    src/core/spacerename.hpp
    src/core/profilelist.hpp
    src/app/profiles.hpp
    src/core/permissiontable.hpp
    src/core/qtlog.hpp
    src/core/loadending.hpp
    src/core/translationorder.hpp
    src/core/nativehistory.hpp
    src/ui/treebank.hpp
    src/ui/treebar.hpp
    src/ui/toolbar.hpp
    src/ui/notifier.hpp
    src/ui/plaintooltip.hpp
    src/ui/downloadbar.hpp
    src/ui/minimap.hpp
    src/ui/nodepreview.hpp
    src/app/networkcontroller.hpp
    src/app/passwordstore.hpp
    src/app/downloadhistory.hpp
    src/app/runninguploads.hpp
    src/app/sitepermissions.hpp
    src/core/switch.hpp
    src/core/callback.hpp
    src/core/const.hpp
    src/ui/theme.hpp
    src/ui/blurbehind.hpp
    src/ui/ownedraise.hpp
    src/ui/ownedtoolwindow.hpp
    src/core/settingsschema.hpp
    src/app/settingspage.hpp
    src/app/directorypage.hpp
    src/input/keymap.hpp
    src/input/mousemap.hpp
    src/input/spentbuttons.hpp
    src/app/receiver.hpp
    src/app/transmitter.hpp
    src/ui/dialog.hpp
    src/view/view.hpp
    src/view/sitedatalink.hpp
    src/view/webengine/webenginesitedatalink.hpp
    src/view/page.hpp
    src/view/webelement.hpp
    src/view/mediatype.hpp
    src/view/localview.hpp
    src/view/webengine/webenginepage.hpp
    src/view/webengine/webenginepasswords.hpp
    src/view/webengine/passwordsuggestions.hpp
    src/view/webengine/webengineview.hpp
    src/view/webengine/quickwebengineview.hpp
    src/view/quicknativewebview.hpp
    src/view/edge/edgewebview.hpp
    src/view/edge/edgewebview_p.hpp
    src/view/edge/edgeeventsubscriptions.hpp
    src/view/edge/edgeunadoptedcontroller.hpp
    src/view/edge/edgewebviewstate.hpp
    src/view/edge/edgemenuitem.hpp
    src/view/edge/edgehostwindow.hpp
    src/gadgets/graphicstableview.hpp
    src/gadgets/gadgets.hpp
    src/gadgets/gadgetsstyle.hpp
    src/gadgets/abstractnodeitem.hpp
    src/gadgets/thumbnail.hpp
    src/gadgets/nodetitle.hpp
    src/gadgets/accessiblewebelement.hpp)

set(VANILLA_SOURCES
    src/app/application.cpp
    src/app/extensionhost.cpp
    src/app/extensioncontroller.cpp
    src/ui/extensionbar.cpp
    src/ui/siteinfo.cpp
    src/ui/sidepanels.cpp
    src/ui/docktitlebar.cpp
    src/view/webengine/webengineextensions.cpp
    src/view/edge/edgeextensions.cpp
    src/ui/mainwindow.cpp
    src/ui/titlebar.cpp
    src/ui/systemmenu.cpp
    src/ui/systemmenu.hpp
    src/app/saver.cpp
    src/core/lightnode.cpp
    src/core/devicescale.cpp
    src/core/treeserializer.cpp
    src/core/bookmarkio.cpp
    src/core/settingsio.cpp
    src/core/inputmap.cpp
    src/core/inputmapschema.cpp
    src/core/menuschema.cpp
    src/core/commandmap.cpp
    src/core/actiontext.cpp
    src/core/searchsuggest.cpp
    src/core/commandframe.cpp
    src/core/certificatepolicy.cpp
    src/core/fileoperation.cpp
    src/core/fileexchange.cpp
    src/core/useragent.cpp
    src/core/cdpshims.cpp
    src/core/extensioncopy.cpp
    src/core/extensionhostwire.cpp
    src/core/extensionmainscripts.cpp
    src/core/extensionalarms.cpp
    src/core/extensionuserscripts.cpp
    src/core/extensionui.cpp
    src/core/dnrrules.cpp
    src/core/downloadname.cpp
    src/core/referrer.cpp
    src/core/passwordpolicy.cpp
    src/core/spacerename.cpp
    src/core/profilelist.cpp
    src/app/profiles.cpp
    src/core/permissiontable.cpp
    src/core/qtlog.cpp
    src/core/nativehistory.cpp
    src/ui/treebank.cpp
    src/ui/treebar.cpp
    src/ui/toolbar.cpp
    src/ui/notifier.cpp
    src/ui/downloadbar.cpp
    src/ui/minimap.cpp
    src/ui/minimapjs.cpp
    src/ui/nodepreview.cpp
    src/app/networkcontroller.cpp
    src/app/passwordstore.cpp
    src/app/downloadhistory.cpp
    src/app/runninguploads.cpp
    src/app/sitepermissions.cpp
    src/ui/theme.cpp
    src/ui/blurbehind.cpp
    src/ui/ownedraise.cpp
    src/ui/ownedtoolwindow.cpp
    src/core/settingsschema.cpp
    src/app/settingspage.cpp
    src/app/directorypage.cpp
    src/app/receiver.cpp
    src/app/receiversuggest.cpp
    src/app/receivertarget.cpp
    src/app/transmitter.cpp
    src/ui/dialog.cpp
    src/ui/editmenu.cpp
    src/ui/menukeys.cpp
    src/ui/menuiconrow.cpp
    src/ui/menucards.cpp
    src/ui/menuloop.hpp
    src/view/view.cpp
    src/view/viewjscode.cpp
    src/view/page.cpp
    src/view/webelement.cpp
    src/view/mediatype.cpp
    src/view/localview.cpp
    src/view/webengine/webenginepage.cpp
    src/view/webengine/webenginepasswords.cpp
    src/view/webengine/passwordsuggestions.cpp
    src/view/webengine/webengineview.cpp
    src/view/webengine/webenginesitedatalink.cpp
    src/view/webengine/quickwebengineview.cpp
    src/view/quicknativewebview.cpp
    src/view/edge/edgewebview.cpp
    src/view/edge/edgeenvironment.cpp
    src/view/edge/edgewebviewhandlers.cpp
    src/view/edge/edgewebviewinput.cpp
    src/view/edge/edgewebviewdragdrop.cpp
    src/view/edge/edgewebviewinspector.cpp
    src/view/edge/edgewebviewpage.cpp
    src/view/edge/edgewebviewprofile.cpp
    src/view/edge/edgecookiecopy.cpp
    src/view/edge/edgewebviewstate.cpp
    src/view/edge/edgehostwindow.cpp
    src/view/edge/edgeeventsubscriptions.cpp
    src/gadgets/graphicstableview.cpp
    src/gadgets/gadgets.cpp
    src/gadgets/gadgetsstyle.cpp
    src/gadgets/abstractnodeitem.cpp
    src/gadgets/thumbnail.cpp
    src/gadgets/nodetitle.cpp
    src/gadgets/accessiblewebelement.cpp)

# everything but 'main.cpp' lives in a static library, so that the tests under
# 'tests/' can link against the same objects the executable is built from.
# the usage requirements are PUBLIC because the headers carry them: the include
# directories are used by '#include "view.hpp"' and friends, and the feature
# macros ('WEBENGINEVIEW' and so on) decide what the headers declare. a target
# compiled with a different set would see a different class layout.
qt_add_library(vanilla_core STATIC
    ${VANILLA_SOURCES}
    ${VANILLA_HEADERS})

# every '#include' in this project is a bare file name, so each directory
# holding a header is on the path. the repository root is there for 'VERSION',
# which the sources include as a header.
target_include_directories(vanilla_core PUBLIC
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/src/core
    ${CMAKE_CURRENT_SOURCE_DIR}/src/app
    ${CMAKE_CURRENT_SOURCE_DIR}/src/input
    ${CMAKE_CURRENT_SOURCE_DIR}/src/ui
    ${CMAKE_CURRENT_SOURCE_DIR}/src/view
    ${CMAKE_CURRENT_SOURCE_DIR}/src/view/edge
    ${CMAKE_CURRENT_SOURCE_DIR}/src/view/webengine
    ${CMAKE_CURRENT_SOURCE_DIR}/src/gadgets)

target_compile_definitions(vanilla_core PUBLIC LOCALVIEW)

target_link_libraries(vanilla_core PUBLIC
    Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Xml Qt6::Network
    Qt6::OpenGL Qt6::OpenGLWidgets
    Qt6::WebChannel
    Qt6::Multimedia Qt6::MultimediaWidgets
    Qt6::Qml Qt6::Quick Qt6::QuickWidgets)

# a border on full screen OpenGL windows, so other windows show over them
# ('QWindowsApplication::setHasBorderInFullScreenDefault', application.cpp).
if(WIN32)
    find_package(Qt6 REQUIRED COMPONENTS GuiPrivate)
    target_link_libraries(vanilla_core PUBLIC Qt6::GuiPrivate)
endif()

if(TARGET Qt6::PrintSupport)
    target_link_libraries(vanilla_core PUBLIC Qt6::PrintSupport)
endif()

# 'WebEngineQuick' provides the QML module which QuickWebEngineView loads,
# and 'QtWebEngineQuick::initialize()'.
if(TARGET Qt6::WebEngineWidgets)
    target_compile_definitions(vanilla_core PUBLIC WEBENGINEVIEW)
    target_link_libraries(vanilla_core PUBLIC
        Qt6::WebEngineCore Qt6::WebEngineWidgets Qt6::WebEngineQuick)
elseif(NOT VANILLA_EDGE_ONLY)
    message(WARNING "Qt WebEngine was not found. building without the default view.")
endif()

# where a WebEngine view keeps the passwords it saves (D-491): the OS's own
# store, through QtKeychain. It is vendored unmodified and built from this
# file rather than from its own 'CMakeLists.txt', which would add its
# headers, its library and its package files to this one's install. The
# sources and definitions per platform are the ones that file uses.
set(VANILLA_QTKEYCHAIN_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qtkeychain")
if(TARGET Qt6::WebEngineWidgets AND EXISTS "${VANILLA_QTKEYCHAIN_DIR}/keychain.cpp")
    set(VANILLA_QTKEYCHAIN_SOURCES
        "${VANILLA_QTKEYCHAIN_DIR}/keychain.cpp"
        "${VANILLA_QTKEYCHAIN_DIR}/keychain.h"
        "${VANILLA_QTKEYCHAIN_DIR}/keychain_p.h")
    set(VANILLA_QTKEYCHAIN_DEFINITIONS)
    set(VANILLA_QTKEYCHAIN_LIBRARIES)
    set(VANILLA_QTKEYCHAIN_OK TRUE)

    if(WIN32)
        # the credential store, not the registry file encrypted with DPAPI.
        list(APPEND VANILLA_QTKEYCHAIN_SOURCES "${VANILLA_QTKEYCHAIN_DIR}/keychain_win.cpp")
        list(APPEND VANILLA_QTKEYCHAIN_DEFINITIONS USE_CREDENTIAL_STORE=1)
    elseif(APPLE)
        enable_language(OBJCXX)
        list(APPEND VANILLA_QTKEYCHAIN_SOURCES "${VANILLA_QTKEYCHAIN_DIR}/keychain_apple.mm")
        list(APPEND VANILLA_QTKEYCHAIN_LIBRARIES "-framework Foundation" "-framework Security")
    elseif(UNIX AND NOT ANDROID)
        find_package(Qt6 QUIET COMPONENTS DBus)
        find_package(PkgConfig QUIET)
        if(PkgConfig_FOUND)
            pkg_check_modules(VANILLA_LIBSECRET QUIET IMPORTED_TARGET libsecret-1)
        endif()
        if(TARGET Qt6::DBus)
            list(APPEND VANILLA_QTKEYCHAIN_SOURCES
                "${VANILLA_QTKEYCHAIN_DIR}/keychain_unix.cpp"
                "${VANILLA_QTKEYCHAIN_DIR}/gnomekeyring.cpp"
                "${VANILLA_QTKEYCHAIN_DIR}/gnomekeyring_p.h"
                "${VANILLA_QTKEYCHAIN_DIR}/libsecret.cpp"
                "${VANILLA_QTKEYCHAIN_DIR}/libsecret_p.h"
                "${VANILLA_QTKEYCHAIN_DIR}/plaintextstore.cpp")
            qt_add_dbus_interface(VANILLA_QTKEYCHAIN_SOURCES
                "${VANILLA_QTKEYCHAIN_DIR}/org.kde.KWallet.xml" kwallet_interface)
            list(APPEND VANILLA_QTKEYCHAIN_DEFINITIONS KEYCHAIN_DBUS=1)
            list(APPEND VANILLA_QTKEYCHAIN_LIBRARIES Qt6::DBus)
            if(TARGET PkgConfig::VANILLA_LIBSECRET)
                list(APPEND VANILLA_QTKEYCHAIN_DEFINITIONS HAVE_LIBSECRET=1)
                list(APPEND VANILLA_QTKEYCHAIN_LIBRARIES PkgConfig::VANILLA_LIBSECRET)
            endif()
        else()
            set(VANILLA_QTKEYCHAIN_OK FALSE)
        endif()
    else()
        set(VANILLA_QTKEYCHAIN_OK FALSE)
    endif()

    if(VANILLA_QTKEYCHAIN_OK)
        qt_add_library(vanilla_qtkeychain STATIC ${VANILLA_QTKEYCHAIN_SOURCES})
        include(GenerateExportHeader)
        generate_export_header(vanilla_qtkeychain
            EXPORT_FILE_NAME qkeychain_export.h
            EXPORT_MACRO_NAME QKEYCHAIN_EXPORT)
        target_compile_definitions(vanilla_qtkeychain
            PUBLIC VANILLA_QTKEYCHAIN_STATIC_DEFINE
            PRIVATE ${VANILLA_QTKEYCHAIN_DEFINITIONS})
        target_include_directories(vanilla_qtkeychain PUBLIC
            "${VANILLA_QTKEYCHAIN_DIR}" "${CMAKE_CURRENT_BINARY_DIR}")
        target_link_libraries(vanilla_qtkeychain PUBLIC Qt6::Core ${VANILLA_QTKEYCHAIN_LIBRARIES})
        # nothing a translator here should see: the job's messages are not shown.
        set_property(TARGET vanilla_qtkeychain PROPERTY QT_EXCLUDE_FROM_TRANSLATION ON)

        target_compile_definitions(vanilla_core PUBLIC VANILLA_PASSWORDS)
        target_link_libraries(vanilla_core PUBLIC vanilla_qtkeychain)

        # the Quick view's channel is a 'QQmlWebChannel', made in C++ so that
        # the QML needs no 'import QtWebChannel' (D-492).
        find_package(Qt6 QUIET COMPONENTS WebChannelQuick)
        if(TARGET Qt6::WebChannelQuick)
            target_compile_definitions(vanilla_core PUBLIC VANILLA_QUICK_PASSWORDS)
            target_link_libraries(vanilla_core PUBLIC Qt6::WebChannelQuick)
            # and the forms in frames, which take the QML item's private
            # frame type (D-610). Without it, the main frame's only.
            find_package(Qt6 QUIET COMPONENTS WebEngineQuickPrivate)
            # a distribution may ship the package's CMake files without the
            # headers (Ubuntu's 'qt6-webengine-dev'), and the target then
            # names a directory which is not there; the header is looked for
            # beside the public ones, or under 'Headers' of a framework, whose
            # public directory is 'QtWebEngineQuick.framework' (D-610 追記 5).
            set(VANILLA_QUICK_FRAME_HEADER OFF)
            if(TARGET Qt6::WebEngineQuickPrivate)
                get_target_property(_vanilla_quick_includes Qt6::WebEngineQuick INTERFACE_INCLUDE_DIRECTORIES)
                foreach(_dir IN LISTS _vanilla_quick_includes)
                    foreach(_sub "" "/Headers")
                        if(EXISTS "${_dir}${_sub}/${Qt6WebEngineQuick_VERSION}/QtWebEngineQuick/private/qquickwebengineframe_p.h")
                            set(VANILLA_QUICK_FRAME_HEADER ON)
                        endif()
                    endforeach()
                endforeach()
            endif()
            if(VANILLA_QUICK_FRAME_HEADER)
                target_compile_definitions(vanilla_core PUBLIC VANILLA_QUICK_PASSWORD_FRAMES)
                target_link_libraries(vanilla_core PUBLIC Qt6::WebEngineQuickPrivate)
            else()
                message(STATUS "Qt WebEngineQuickPrivate or its headers were not found. a Quick view will not save passwords in frames.")
            endif()
        else()
            message(STATUS "Qt WebChannelQuick was not found. a Quick view will not save passwords.")
        endif()
    else()
        message(STATUS "no store for passwords on this platform. a WebEngine view will not save them.")
    endif()
endif()

# 'WebView' is the platform's own web view -- the system one on Android and
# iOS, and Qt WebEngine underneath on the desktop. It used to be built only
# for the two mobile targets, which meant the desktop had no second engine to
# fall back on; it is built wherever the module is installed now (D-062).
if(NOT VANILLA_EDGE_ONLY)
    find_package(Qt6 6.8 QUIET COMPONENTS WebView)
endif()
if(TARGET Qt6::WebView)
    target_compile_definitions(vanilla_core PUBLIC NATIVEWEBVIEW)
    target_link_libraries(vanilla_core PUBLIC Qt6::WebView)
else()
    message(STATUS "Qt WebView was not found. building without QuickNativeWebView.")
endif()

# 'EdgeWebView' hosts Edge WebView2 itself rather than through Qt WebView, so
# that the host side callbacks exist at all (C-7, D-166). Windows and x64 only,
# and only when the vendored SDK is here: without it the view is left out and
# everything else still builds.
set(VANILLA_WEBVIEW2_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/webview2")
if(WIN32 AND CMAKE_SIZEOF_VOID_P EQUAL 8 AND
   NOT CMAKE_CXX_COMPILER_ARCHITECTURE_ID MATCHES "ARM64" AND
   EXISTS "${VANILLA_WEBVIEW2_DIR}/include/WebView2.h" AND
   EXISTS "${VANILLA_WEBVIEW2_DIR}/x64/WebView2Loader.dll" AND
   EXISTS "${VANILLA_WEBVIEW2_DIR}/x64/WebView2Loader.dll.lib")

    target_compile_definitions(vanilla_core PUBLIC EDGEWEBVIEW)
    target_include_directories(vanilla_core PUBLIC "${VANILLA_WEBVIEW2_DIR}/include")
    target_link_libraries(vanilla_core PUBLIC
        "${VANILLA_WEBVIEW2_DIR}/x64/WebView2Loader.dll.lib")

    set(VANILLA_WEBVIEW2_LOADER "${VANILLA_WEBVIEW2_DIR}/x64/WebView2Loader.dll")

    # visual hosting composes the page into a DirectComposition tree of
    # this side's own (C-7 e). 'shlwapi' comes with it for the stream the
    # backend writes its own screenshot into.
    target_link_libraries(vanilla_core PUBLIC dcomp shlwapi)
elseif(VANILLA_EDGE_ONLY)
    message(FATAL_ERROR "VANILLA_EDGE_ONLY needs Windows x64 and the WebView2 SDK in 'third_party/webview2'.")
else()
    message(STATUS "the WebView2 SDK was not found. building without EdgeWebView.")
endif()

if(WIN32)
    # 'windows.h' defines 'min'/'max' as macros and they break Qt headers
    # such as <QtConcurrent> ('std::max' -> 'std::(...)').
    # PUBLIC: the headers of this project include 'windows.h' too.
    target_compile_definitions(vanilla_core PUBLIC NOMINMAX)
    # 'dwmapi' for the main window's cloak while its first frame is drawn
    # (D-513) and the floating inspector dock's title bar colour (A-26):
    # the window is built whether or not the Edge view is (R-354 中 1).
    target_link_libraries(vanilla_core PUBLIC dwmapi)
endif()

if(APPLE)
    target_sources(vanilla_core PRIVATE src/ui/mainwindowsettings.mm)
    target_link_libraries(vanilla_core PUBLIC "-framework AppKit")
endif()

# the '.qrc' files stay on the executable. a resource compiled into a static
# library registers itself from a static initializer, which the linker is free
# to drop when nothing else in that object is referenced.
qt_add_executable(vanilla WIN32 MACOSX_BUNDLE
    src/app/main.cpp
    qrc/vanilla.qrc)

target_link_libraries(vanilla PRIVATE vanilla_core)

if(TARGET Qt6::WebEngineWidgets)
    target_sources(vanilla PRIVATE qrc/quickwebengineview6.qrc)
endif()

if(TARGET Qt6::WebView)
    target_sources(vanilla PRIVATE qrc/quicknativewebview.qrc)
endif()

if(WIN32)
    # the '.pro' had to strip '-Zc:strictStrings', which the qmake mkspec adds.
    # nothing adds it here, so there is nothing to strip.
    target_sources(vanilla PRIVATE vanilla.rc)
endif()

if(APPLE)
    set(VANILLA_ICON "${CMAKE_CURRENT_SOURCE_DIR}/vanilla.icns")
    target_sources(vanilla PRIVATE ${VANILLA_ICON})
    set_source_files_properties(${VANILLA_ICON} PROPERTIES
        MACOSX_PACKAGE_LOCATION Resources)
    set_target_properties(vanilla PROPERTIES
        MACOSX_BUNDLE_ICON_FILE vanilla.icns
        MACOSX_BUNDLE_BUNDLE_VERSION ${PROJECT_VERSION}
        MACOSX_BUNDLE_SHORT_VERSION_STRING ${PROJECT_VERSION})
endif()

# translations.
#
# the '.qm' files are not embedded as resources: 'Application::BootApplication'
# loads them from a 'translations' directory next to the executable, together
# with Qt's own 'qt_*.qm' and 'qtbase_*.qm'.
#
# with no 'SOURCE_TARGETS', lupdate reads every target of this project, so the
# sources moved into 'vanilla_core' are still scanned. 'tests/' opts out with
# 'QT_EXCLUDE_FROM_TRANSLATION'.
set(VANILLA_QM_DIR "${CMAKE_CURRENT_BINARY_DIR}/translations")

#
# '-no-obsolete' drops the entries whose source string no longer exists. they
# are inert -- lrelease ignores them -- but they pile up (182 of them by the
# time this was added), and a '.ts' one can read is a '.ts' one can check.
# it also means a string lupdate fails to find is dropped rather than kept as
# obsolete, so after renaming or re-wording anything, look at the diff.
qt_add_translations(vanilla
    TS_FILES
        translations/vanilla_en.ts
        translations/vanilla_ja.ts
    SOURCES
        src/view/webengine/quickwebengineview6.qml
        src/view/quicknativewebview.qml
    LUPDATE_OPTIONS -no-obsolete
    QM_OUTPUT_DIRECTORY ${VANILLA_QM_DIR}
    QM_FILES_OUTPUT_VARIABLE VANILLA_QM_FILES)

# 'custom_*.ts' is written by hand (it translates strings coming from Qt, not
# from this project), so it is released but never handed to lupdate.
qt_add_lrelease(
    TS_FILES
        translations/custom_en.ts
        translations/custom_ja.ts
    QM_OUTPUT_DIRECTORY ${VANILLA_QM_DIR}
    QM_FILES_OUTPUT_VARIABLE VANILLA_CUSTOM_QM_FILES)

list(APPEND VANILLA_QM_FILES ${VANILLA_CUSTOM_QM_FILES})

# put them next to the executable, so that running from the build directory
# shows the translated UI. made before it is linked: a command run after the
# link takes no files to wait for, and a fresh parallel build could come to
# the copy with no '.qm' there yet (D-812).
add_dependencies(vanilla release_translations)
add_custom_command(TARGET vanilla POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E make_directory
        "$<TARGET_FILE_DIR:vanilla>/translations"
    COMMAND ${CMAKE_COMMAND} -E copy_if_different
        ${VANILLA_QM_FILES} "$<TARGET_FILE_DIR:vanilla>/translations"
    VERBATIM)

# 'WebView2Loader.dll' is the shim which finds the installed Edge runtime. it
# has to be beside the executable, in the build tree as well as in an install.
if(VANILLA_WEBVIEW2_LOADER)
    add_custom_command(TARGET vanilla POST_BUILD
        COMMAND ${CMAKE_COMMAND} -E copy_if_different
            "${VANILLA_WEBVIEW2_LOADER}" "$<TARGET_FILE_DIR:vanilla>"
        VERBATIM)

endif()

# tests.
#
# 'ctest --test-dir <builddir>' runs them. they link 'vanilla_core', so they
# exercise the very objects the executable is built from.
option(VANILLA_BUILD_TESTS "build the unit tests" ON)

if(VANILLA_BUILD_TESTS)
    enable_testing()
    add_subdirectory(tests)
endif()

# packaging.
#
# 'cmake --install <builddir> --prefix <somewhere>' produces a directory which
# runs on a machine with no Qt installed. everything is laid out flat next to
# the executable, because 'Application::BaseDirectory()' keeps 'data/' there.
if(APPLE)
    set(VANILLA_INSTALL_RUNTIME_DIR .)
    set(VANILLA_INSTALL_DATA_DIR vanilla.app/Contents/MacOS)
else()
    set(VANILLA_INSTALL_RUNTIME_DIR .)
    set(VANILLA_INSTALL_DATA_DIR .)
endif()

install(TARGETS vanilla
    BUNDLE  DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR}
    RUNTIME DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR})

install(FILES ${VANILLA_QM_FILES}
    DESTINATION ${VANILLA_INSTALL_DATA_DIR}/translations)

# the loader shim goes beside the executable, as it does in the build
# tree. without it the Edge view cannot start (C-7).
if(VANILLA_WEBVIEW2_LOADER)
    install(FILES "${VANILLA_WEBVIEW2_LOADER}"
        DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR})
endif()

# the licences of what the package carries (D-241 gate 2). vanilla's own
# goes beside the executable.
install(FILES "${CMAKE_CURRENT_SOURCE_DIR}/LICENSE"
    DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR})

# the loader is Microsoft's binary, and its licence asks for the copyright
# notice to travel with it. a build which ships the loader without the
# notices does not configure -- the two cannot come apart by accident.
if(VANILLA_WEBVIEW2_LOADER)
    foreach(notice LICENSE.txt NOTICE.txt)
        if(NOT EXISTS "${VANILLA_WEBVIEW2_DIR}/${notice}")
            message(FATAL_ERROR
                "'${VANILLA_WEBVIEW2_DIR}/${notice}' is missing. "
                "'WebView2Loader.dll' may not ship without the SDK's notices.")
        endif()
    endforeach()

    install(FILES "${VANILLA_WEBVIEW2_DIR}/LICENSE.txt"
                  "${VANILLA_WEBVIEW2_DIR}/NOTICE.txt"
        DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR}/licenses/webview2)
endif()

# QtKeychain is linked in when a WebEngine view saves passwords (D-491). Its
# licence asks for the copyright notice to travel with a binary.
if(TARGET vanilla_qtkeychain)
    install(FILES "${VANILLA_QTKEYCHAIN_DIR}/COPYING"
        DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR}/licenses/qtkeychain)
endif()

# the Qt libraries and Qt WebEngine travel with the package under the LGPLv3,
# which asks for its own text to travel with them. our own NOTICE names what
# ships, under which licence, and where its source is.
set(VANILLA_QT_LICENSE_DIR "${CMAKE_CURRENT_SOURCE_DIR}/third_party/qt")

# a package without Qt WebEngine has a notice of its own, which names neither
# it nor Chromium (D-779).
if(VANILLA_EDGE_ONLY)
    set(VANILLA_QT_NOTICE_FILE "${VANILLA_QT_LICENSE_DIR}/NOTICE-edge-only.txt")
else()
    set(VANILLA_QT_NOTICE_FILE "${VANILLA_QT_LICENSE_DIR}/NOTICE.txt")
    install(FILES "${VANILLA_QT_LICENSE_DIR}/LICENSE.Chromium"
                  "${VANILLA_QT_LICENSE_DIR}/THIRD-PARTY-CHROMIUM.txt"
        DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR}/licenses/qt)
endif()
install(FILES "${VANILLA_QT_LICENSE_DIR}/LGPL-3.0-only.txt"
              "${VANILLA_QT_LICENSE_DIR}/GPL-3.0-only.txt"
              "${VANILLA_QT_LICENSE_DIR}/THIRD-PARTY-QT.txt"
              "${VANILLA_QT_LICENSE_DIR}/THIRD-PARTY-GRAPHICS.txt"
    DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR}/licenses/qt)
install(FILES "${VANILLA_QT_NOTICE_FILE}"
    DESTINATION ${VANILLA_INSTALL_RUNTIME_DIR}/licenses/qt RENAME NOTICE.txt)

# the notice carries a version number, so it can go stale without anything
# else changing. a build against another Qt would ship a notice which does
# not describe what it carries.
file(READ "${VANILLA_QT_NOTICE_FILE}" VANILLA_QT_NOTICE)
string(REGEX MATCH "Qt ([0-9]+\.[0-9]+\.[0-9]+)" _ "${VANILLA_QT_NOTICE}")
if(NOT CMAKE_MATCH_1 STREQUAL Qt6_VERSION)
    message(WARNING
        "'${VANILLA_QT_NOTICE_FILE}' names Qt ${CMAKE_MATCH_1}, but this builds "
        "against Qt ${Qt6_VERSION}. update the notice and 'third_party/qt/README.md' "
        "before shipping this build.")
endif()

if(NOT APPLE)
    # the deployment defaults follow 'GNUInstallDirs' and would put the Qt
    # libraries in 'bin' while the executable sits at the top. keep everything
    # flat instead: the executable has to find the libraries next to itself,
    # and 'Application::BaseDirectory()' keeps 'data/' there as well.
    install(CODE "
        set(QT_DEPLOY_BIN_DIR \".\")
        set(QT_DEPLOY_LIBEXEC_DIR \".\")
    ")
endif()

# windeployqt / macdeployqt bring the Qt libraries, the plugins, the QML
# modules and the WebEngine resources. the '--qmldir' is what lets the tool
# see the imports of 'src/view/webengine/quickwebengineview6.qml', which lives in a resource
# rather than in a QML module. Every QML file here belongs to a view an Edge
# only build leaves out, and their imports would bring Qt WebEngine along.
if(VANILLA_EDGE_ONLY)
    set(VANILLA_DEPLOY_OPTIONS --no-quick-import)
else()
    set(VANILLA_DEPLOY_OPTIONS --qmldir "${CMAKE_CURRENT_SOURCE_DIR}/src/view")
endif()

if(WIN32)
    # FFmpeg is not redistributed (D-241). '--no-ffmpeg' leaves its
    # libraries out, and the multimedia plugin which needs them has to go
    # with them -- what is left plays video through Windows Media.
    # A package that stays on this machine may keep them (D-241 addendum 6):
    # with the FFmpeg backend present, Qt Multimedia prefers it and
    # 'LocalView' plays what Windows Media cannot. OFF is the default so
    # that a distribution build cannot ship FFmpeg by forgetting a flag.
    option(VANILLA_PACKAGE_FFMPEG
        "Ship Qt Multimedia's FFmpeg backend in the package (local packages only; a distributed package excludes it, D-241)"
        OFF)
    # the PDF image format plugin is deployed whenever Qt PDF is installed
    # beside Qt, and it brings 'Qt6Pdf.dll' with it: with them 'LocalView'
    # has the first page of a PDF as its thumbnail, without them a file
    # icon (D-783). The Edge-only package does without: PDFium comes from Qt
    # WebEngine's source, and nothing of that is in it (D-779).
    # '--exclude-plugins' takes one list, so the plugins left out are
    # gathered here.
    set(VANILLA_EXCLUDED_PLUGINS)
    if(VANILLA_EDGE_ONLY)
        list(APPEND VANILLA_EXCLUDED_PLUGINS qpdf)
    elseif(NOT EXISTS "${QT6_INSTALL_PREFIX}/${QT6_INSTALL_PLUGINS}/imageformats/qpdf.dll")
        message(WARNING "Qt PDF is not installed beside Qt: the package will have no thumbnails of PDF files (D-783).")
    endif()
    if(NOT VANILLA_PACKAGE_FFMPEG)
        list(APPEND VANILLA_DEPLOY_OPTIONS --no-ffmpeg)
        list(APPEND VANILLA_EXCLUDED_PLUGINS ffmpegmediaplugin)
    endif()
    if(VANILLA_EXCLUDED_PLUGINS)
        list(JOIN VANILLA_EXCLUDED_PLUGINS "," VANILLA_EXCLUDED_PLUGINS)
        list(APPEND VANILLA_DEPLOY_OPTIONS --exclude-plugins ${VANILLA_EXCLUDED_PLUGINS})
    endif()

    # 'vc_redist.x64.exe' belongs in the package (D-241). the tool deploys
    # it by default, so this only says so out loud -- it does NOT make a
    # shell without 'VCINSTALLDIR' complain: measured on Qt 6.11.1
    # (2026-08-27), a bare shell says nothing either way. the package has
    # to be made in a vcvars shell and the file's presence checked.
    list(APPEND VANILLA_DEPLOY_OPTIONS --compiler-runtime)
endif()

qt_generate_deploy_app_script(
    TARGET vanilla
    OUTPUT_SCRIPT VANILLA_DEPLOY_SCRIPT
    NO_UNSUPPORTED_PLATFORM_ERROR
    DEPLOY_TOOL_OPTIONS ${VANILLA_DEPLOY_OPTIONS})
install(SCRIPT ${VANILLA_DEPLOY_SCRIPT})

# windeployqt follows optional imports and copies several standalone QML
# modules which neither our three QML files nor WebEngine's control delegates
# require. Windows style imports Fusion and its Menu uses Effects, so those
# transitive dependencies stay in the package (D-297).
set(VANILLA_UNUSED_QML_MODULES
    QtQml/XmlListModel
    QtQuick/Controls/FluentWinUI3
    QtQuick/Controls/Imagine
    QtQuick/Controls/Material
    QtQuick/Controls/Universal
    QtQuick/Dialogs/quickimpl/qml/+Fusion
    QtQuick/Dialogs/quickimpl/qml/+Imagine
    QtQuick/Dialogs/quickimpl/qml/+Material
    QtQuick/Dialogs/quickimpl/qml/+Universal
    QtQuick/LocalStorage
    QtQuick/Particles
    QtQuick/Pdf
    QtQuick/Shapes
    QtQuick/tooling
    QtQuick/VectorImage)
foreach(module IN LISTS VANILLA_UNUSED_QML_MODULES)
    install(CODE "file(REMOVE_RECURSE \"\${CMAKE_INSTALL_PREFIX}/qml/${module}\")")
endforeach()

set(VANILLA_UNUSED_QML_LIBRARIES
    Qt6QuickControls2FluentWinUI3StyleImpl
    Qt6QuickControls2Imagine
    Qt6QuickControls2ImagineStyleImpl
    Qt6QuickControls2Material
    Qt6QuickControls2MaterialStyleImpl
    Qt6QuickControls2Universal
    Qt6QuickControls2UniversalStyleImpl
    Qt6QuickShapes)
foreach(library IN LISTS VANILLA_UNUSED_QML_LIBRARIES)
    install(CODE "file(REMOVE \"\${CMAKE_INSTALL_PREFIX}/${CMAKE_SHARED_LIBRARY_PREFIX}${library}${CMAKE_SHARED_LIBRARY_SUFFIX}\")")
endforeach()
