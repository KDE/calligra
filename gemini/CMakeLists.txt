project(calligragemini)

include(ECMFindQmlModule)
ecm_find_qmlmodule(org.kde.kirigamiaddons.delegates REQUIRED)

include_directories(${KOMAIN_INCLUDES}
                    ${CMAKE_CURRENT_SOURCE_DIR}
                    ${CMAKE_CURRENT_SOURCE_DIR}/..
                    ${CMAKE_CURRENT_BINARY_DIR}
                    ${CMAKE_SOURCE_DIR}/libs/pageapp
                    ${CMAKE_SOURCE_DIR}/stage
                    ${CMAKE_SOURCE_DIR}/stage/part
                    ${CMAKE_SOURCE_DIR}/words
                    ${CMAKE_SOURCE_DIR}/words/part)

set(calligragemini_SRCS
    main.cpp
    ApplicationController.cpp
    Constants.cpp
    DocumentListModel.cpp
    DocumentManager.cpp
    ProgressProxy.cpp
    RecentFileManager.cpp
    Settings.cpp
    ToolManager.cpp
    ParagraphStylesModel.cpp
    ScribbleArea.cpp
    TextFormat.cpp
    RecentImageImageProvider.cpp
    RecentFilesModel.cpp
    TemplatesModel.cpp
    TemplateVariantsModel.cpp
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
        qml/MainPage.qml
        qml/PresentationDJMode.qml
        qml/StageDocumentPage.qml
        qml/WelcomePage.qml
        qml/WordsDocumentPage.qml
        qml/components/DocumentTile.qml
        qml/components/FormatAction.qml
        qml/components/Label.qml
        qml/components/RangeInput.qml
        qml/components/ScrollDecorator.qml
        qml/panels/ImageToolsPanel.qml
        qml/panels/NotesPanel.qml
        qml/panels/TextStylePanel.qml
        qml/panels/notespanelpages/NotesPanelAddCustom.qml
        qml/panels/notespanelpages/NotesPanelMain.qml
        qml/panels/notespanelpages/NotesPanelSummary.qml
        qml/welcomepages/CustomDocWords.qml
        qml/welcomepages/VariantSelector.qml
        qml/welcomepages/WelcomePageFilebrowser.qml
        qml/welcomepages/WelcomePageRecent.qml
        qml/welcomepages/WelcomePageStage.qml
        qml/welcomepages/WelcomePageWords.qml
    RESOURCES
        qml/assets/Sticker-A.svg
        qml/assets/Sticker-Apple.svg
        qml/assets/Sticker-ArrowTarget.svg
        qml/assets/Sticker-B.svg
        qml/assets/Sticker-C.svg
        qml/assets/Sticker-D.svg
        qml/assets/Sticker-F.svg
        qml/assets/Sticker-Feather.svg
        qml/assets/Sticker-Lightbulb.svg
        qml/assets/Sticker-OK.svg
        qml/assets/Sticker-Ribbon.svg
        qml/assets/Sticker-ThumbsUp.svg
        qml/assets/checker-small.svg
        qml/assets/intel-Stage-Slide-PieChart-Default.svg
        qml/assets/intel-Stage-Slide-PieChart-PieceTappedOn.svg
        qml/assets/intel-Words-Handle-cursor.svg
        qml/assets/intel-Words-Note-Circle-Green.svg
        qml/assets/intel-Words-Note-Circle-Red.svg
        qml/assets/intel-Words-Note-Circle-Yellow.svg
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
)

install(TARGETS   calligragemini calligrageminithumbnailhelper ${KDE_INSTALL_TARGETS_DEFAULT_ARGS})
install(PROGRAMS  org.kde.calligra.gemini.desktop               DESTINATION ${KDE_INSTALL_APPDIR})
install(FILES org.kde.calligra.gemini.metainfo.xml DESTINATION ${KDE_INSTALL_METAINFODIR})
if(APPLE)
   install( FILES ${CMAKE_CURRENT_BINARY_DIR}/calligragemini_SRCS.icns DESTINATION ${KDE_INSTALL_BUNDLEDIR}/calligragemini.app/Contents/Resources)
endif()

add_subdirectory(pics)
