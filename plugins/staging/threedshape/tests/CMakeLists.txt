include(ECMAddTests)

ecm_add_test(TestGeometry3D.cpp
    TEST_NAME TestGeometry3D
    NAME_PREFIX "shapes-threed-"
    LINK_LIBRARIES threedshape_geometry Qt6::Test
)

ecm_add_test(TestRenderer3D.cpp
    TEST_NAME TestRenderer3D
    NAME_PREFIX "shapes-threed-"
    LINK_LIBRARIES threedshape_geometry Qt6::Test
)
