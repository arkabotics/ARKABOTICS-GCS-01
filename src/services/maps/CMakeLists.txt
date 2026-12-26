add_library(gcs_map_native MODULE NativeProvider.cpp)
target_link_libraries(gcs_map_native PRIVATE QMapLibre::Core gcs_options)
target_compile_definitions(gcs_map_native PRIVATE GCS_MAP_SDK_VERSION="${QMapLibre_VERSION}")
# The loader uses an explicit sibling path for single- and multi-config kits.
set_target_properties(gcs_map_native PROPERTIES
    LIBRARY_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:gcs>/maps"
    RUNTIME_OUTPUT_DIRECTORY "$<TARGET_FILE_DIR:gcs>/maps")
target_compile_definitions(gcs PRIVATE GCS_MAP_MODULE="$<TARGET_FILE_NAME:gcs_map_native>")
add_dependencies(gcs gcs_map_native)
install(TARGETS gcs_map_native
    LIBRARY DESTINATION "${CMAKE_INSTALL_BINDIR}/maps"
    RUNTIME DESTINATION "${CMAKE_INSTALL_BINDIR}/maps")
