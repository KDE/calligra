project(calligracomponentsplugin)

include(ECMQmlModule)

# TEMPORARY: for  Qt6/KF6 build porting phase deprecation warnings are only annoying noise
if (CMAKE_COMPILER_IS_GNUCXX OR CMAKE_COMPILER_IS_GNUC)
    add_definitions(-Wno-deprecated -Wno-deprecated-declarations)
endif ()

set(components_SRCS
    Document.cpp
    Enums.cpp
    Global.cpp
    ImageDataItem.cpp
    LinkArea.cpp
    View.cpp
    ViewController.cpp

    models/ContentsModel.cpp
    models/PresentationContentsModelImpl.cpp
    models/SpreadsheetContentsModelImpl.cpp
    models/TextContentsModelImpl.cpp

    impl/DocumentImpl.cpp
    impl/TextDocumentImpl.cpp
    impl/SpreadsheetImpl.cpp
    impl/PresentationImpl.cpp
    impl/PresentationKoPAView.cpp
    impl/ComponentsKoCanvasController.cpp
)

ecm_add_qml_module(CalligraComponentsPlugin URI "org.kde.calligra" VERSION 1.0 GENERATE_PLUGIN_SOURCE)
target_sources(CalligraComponentsPlugin PRIVATE ${components_SRCS})

target_include_directories(CalligraComponentsPlugin
    PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
    ${CMAKE_CURRENT_SOURCE_DIR}/models
)
target_link_libraries(CalligraComponentsPlugin PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Qml
    Qt6::Quick
    wordsprivate
    calligrasheetspartlib
    calligrastageprivate
    kotextlayout
    koplugin
)

ecm_finalize_qml_module(CalligraComponentsPlugin DESTINATION ${KDE_INSTALL_QMLDIR})
