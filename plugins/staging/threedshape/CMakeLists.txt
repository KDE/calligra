add_definitions(-DTRANSLATION_DOMAIN=\"calligra_shape_threed\")

include_directories( ${FLAKE_INCLUDES} )

########### Flake Plugin library ###############

set (threedshape_LIB_SRCS
    ThreedDebug.cpp
    ThreedShapePlugin.cpp
    ThreedShapeFactory.cpp
    #ThreedToolFactory.cpp
    #ThreedTool.cpp
    #ThreedShapeConfigWidget.cpp

    Object3D.cpp
    SceneObject.cpp
    Objects.cpp
)

add_library(threedshape_geometry STATIC Mesh3D.cpp Renderer3D.cpp utils.cpp)
set_target_properties(threedshape_geometry PROPERTIES POSITION_INDEPENDENT_CODE ON)
target_link_libraries(threedshape_geometry PUBLIC flake)

add_library(calligra_shape_threed MODULE ${threedshape_LIB_SRCS})

target_link_libraries(calligra_shape_threed threedshape_geometry flake)

if(BUILD_TESTING)
    add_subdirectory(tests)
endif()
install(TARGETS calligra_shape_threed DESTINATION ${KDE_INSTALL_PLUGINDIR}/calligra/shapes)
