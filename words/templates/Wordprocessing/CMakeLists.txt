set(templates A4 Essay Flyer Letter Newsletter Report Resume)

foreach(template ${templates})
    string(TOLOWER ${template} thumbnail)
    list(APPEND template_sources ${template}.odt)
    list(APPEND template_desktops ${template}.desktop)
    list(APPEND template_thumbnails ${thumbnail}.png)
endforeach()

install(FILES ${template_sources} DESTINATION ${KDE_INSTALL_DATADIR}/calligrawords/templates/Normal/.source)
install(FILES ${template_thumbnails} DESTINATION ${KDE_INSTALL_DATADIR}/calligrawords/templates/Normal/.thumbnail)
install(FILES .directory ${template_desktops} DESTINATION ${KDE_INSTALL_DATADIR}/calligrawords/templates/Normal)
