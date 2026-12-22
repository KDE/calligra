set(templates Blank Budget ExpenseReport Invoice MealPlanner ProjectTracker TravelChecklist)

foreach(template ${templates})
    string(TOLOWER ${template} thumbnail)
    list(APPEND template_sources ${template}.ots)
    list(APPEND template_desktops ${template}.desktop)
    list(APPEND template_thumbnails ${thumbnail}.png)
endforeach()

install(FILES ${template_sources} DESTINATION ${KDE_INSTALL_DATADIR}/calligrasheets/templates/General/.source)
install(FILES ${template_thumbnails} DESTINATION ${KDE_INSTALL_DATADIR}/calligrasheets/templates/General/.thumbnail)
install(FILES .directory ${template_desktops} DESTINATION ${KDE_INSTALL_DATADIR}/calligrasheets/templates/General)
