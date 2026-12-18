# These local measurement tools never enter the product, installer or CTest suite.
foreach(name IN ITEMS gcs_bench_ui gcs_bench_profile)
    add_executable(${name} ShellBench.cpp)
    target_link_libraries(${name} PRIVATE gcs_options gcs_bootstrap gcs_live gcs_services gcs_files Qt6::Test)
    check_project_links(${name} gcs_options gcs_bootstrap gcs_live gcs_services gcs_files)
endforeach()
target_compile_definitions(gcs_bench_profile PRIVATE QT_QML_DEBUG)

add_executable(gcs_bench_copy CopyBench.cpp)
target_link_libraries(gcs_bench_copy PRIVATE gcs_options gcs_diagnostics gcs_video)
check_project_links(gcs_bench_copy gcs_options gcs_diagnostics gcs_video)
