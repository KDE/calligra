
# for now only install the desktop files of the templates that are ready
# but include all templates so that the translation team can do their work
set(desktop_FILES
    Boardroom.desktop
    Editorial.desktop
    Minimal.desktop
    Spotlight.desktop
    Workshop.desktop
    flood_light.desktop
    kde_events.desktop
    simple_waves.desktop
   )

set(otp_FILES
    Boardroom.otp
    Editorial.otp
    Minimal.otp
    Spotlight.otp
    Workshop.otp
    flood_light.otp
    kde_events.otp
    simple_waves.otp
   )

set(thumbnail_FILES
    boardroom.png
    editorial.png
    minimal.png
    spotlight.png
    workshop.png
    flood_light.png
    kde_events.png
    simple_waves.png
)
#file(GLOB desktop_FILES *.desktop)
#file(GLOB otp_FILES *.otp)

install( FILES ${desktop_FILES} DESTINATION ${KDE_INSTALL_DATADIR}/calligrastage/templates/odf/ )
install( FILES ${otp_FILES} DESTINATION ${KDE_INSTALL_DATADIR}/calligrastage/templates/odf/.source)
install( FILES ${thumbnail_FILES} DESTINATION ${KDE_INSTALL_DATADIR}/calligrastage/templates/odf/.thumbnail)
install( FILES .directory DESTINATION ${KDE_INSTALL_DATADIR}/calligrastage/templates/odf/)

ecm_install_icons( ICONS
    64-actions-flood_light.png
    64-actions-kde_events.png
    64-actions-simple_waves.png

    DESTINATION ${KDE_INSTALL_DATADIR}/calligrastage/icons
    THEME hicolor
)
