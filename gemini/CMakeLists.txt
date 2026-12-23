project(calligragemini)

include(ECMFindQmlModule)
ecm_find_qmlmodule(org.kde.kirigamiaddons.components REQUIRED)
ecm_find_qmlmodule(org.kde.kirigamiaddons.delegates REQUIRED)
ecm_find_qmlmodule(org.kde.kirigamiaddons.formcard REQUIRED)
ecm_find_qmlmodule(org.kde.ki18n REQUIRED)

include_directories(${KOMAIN_INCLUDES}
                    ${CMAKE_CURRENT_SOURCE_DIR}
                    ${CMAKE_CURRENT_SOURCE_DIR}/..
                    ${CMAKE_CURRENT_BINARY_DIR}
                    ${CMAKE_SOURCE_DIR}/libs/pageapp
                    ${CMAKE_SOURCE_DIR}/stage
                    ${CMAKE_SOURCE_DIR}/stage/part
                    ${CMAKE_SOURCE_DIR}/words
                    ${CMAKE_SOURCE_DIR}/words/part
                    ${CMAKE_SOURCE_DIR}/sheets
                    ${CMAKE_BINARY_DIR}/sheets)

set(calligragemini_SRCS
    main.cpp
    ApplicationController.cpp
    CellInput.cpp
    DocumentListModel.cpp
    DocumentSearch.cpp
    RecentFileManager.cpp
    ToolManager.cpp
    ParagraphStylesModel.cpp
    ScribbleArea.cpp
    ShapeFormat.cpp
    TextFormat.cpp
    RecentImageImageProvider.cpp
    RecentFilesModel.cpp
    TemplatesModel.cpp
)

set(thumbnailhelper_SRCS
    thumbnailhelper.cpp
    ThumbnailHelperImpl.cpp
)

file(GLOB ICONS_SRCS "pics/*-apps-calligragemini.png")
ecm_add_app_icon(calligragemini_SRCS ICONS ${ICONS_SRCS})

# Thumbnail helper application
# =============================================================================

add_executable(calligrageminithumbnailhelper ${thumbnailhelper_SRCS})
target_link_libraries(calligrageminithumbnailhelper
    komain
    KF6::Crash # needed to explicitly disable drkonqi if any plugin links to kdelibs4support
)

# Calligra Gemini application
# =============================================================================

add_executable(calligragemini ${calligragemini_SRCS})

if(QT_KNOWN_POLICY_QTP0004)
    qt_policy(SET QTP0004 NEW)
endif()

qt_add_qml_module(calligragemini
    URI org.kde.calligra.gemini
    QML_FILES
        qml/DocumentPage.qml
        qml/MainPage.qml
        qml/PresentationDJMode.qml
        qml/SheetsDocumentPage.qml
        qml/StageDocumentPage.qml
        qml/WelcomePage.qml
        qml/WordsDocumentPage.qml
        qml/components/DocumentTile.qml
        qml/components/CanvasTouchArea.qml
        qml/components/EditingToolBar.qml
        qml/components/FindBar.qml
        qml/components/FormatAction.qml
        qml/components/FormatButtons.qml
        qml/components/Thumbnail.qml
        qml/components/ZoomWheelHandler.qml
        qml/panels/ImageToolsPanel.qml
        qml/panels/ShapeFormattingPanel.qml
        qml/panels/TextFormattingPanel.qml
        qml/panels/TextStylePanel.qml
        qml/welcomepages/CustomDocWords.qml
        qml/welcomepages/TemplateGrid.qml
        qml/welcomepages/WelcomePageFilebrowser.qml
        qml/welcomepages/WelcomePageRecent.qml
        qml/welcomepages/WelcomePageSheets.qml
        qml/welcomepages/WelcomePageStage.qml
        qml/welcomepages/WelcomePageWords.qml
    # Where the Calligra components module is built
    IMPORT_PATH ${CMAKE_BINARY_DIR}/bin
    DEPENDENCIES
        QtQuick
        org.kde.kirigami
)

target_link_libraries(calligragemini PRIVATE
    Qt6::Quick
    Qt6::QuickControls2
    Qt6::Qml
    Qt6::Gui
    Qt6::Core
    KF6::I18nQml
    KF6::IconThemes
    komain
    wordsprivate
    calligrastageprivate
    calligrasheetspartlib
    calligrasheetsui
    calligrasheetscore
    calligrasheetsengine
)

install(TARGETS   calligragemini calligrageminithumbnailhelper ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(PROGRAMS  org.kde.calligra.gemini.desktop               DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES org.kde.calligra.gemini.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
if(APPLE)
   install( FILES ${CMAKE_CURRENT_BINARY_DIR}/calligragemini_SRCS.icns DESTINATION ${KDE_INSTALL_BUNDLEDIR}/calligragemini.app/Contents/Resources)
endif()

add_subdirectory(pics)
