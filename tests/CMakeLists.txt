# Platform-appropriate tests. The Linux tests mirror linux/Makefile.linux;
# Windows tests remain driven by the root Makefile for now.

if(WB_BUILD_LINUX AND NOT WIN32)
    add_executable(linux_hid_test linux_hid_test.cpp)
    target_link_libraries(linux_hid_test PRIVATE wb_headers wb_drivers)
    # Tests rely on assert; do not silently disable checks in Release builds.
    target_compile_options(linux_hid_test PRIVATE -Wall -Wno-missing-field-initializers -UNDEBUG)
    add_test(NAME linux_hid_test COMMAND linux_hid_test)

    add_executable(json_output_test json_output_test.cpp)
    target_link_libraries(json_output_test PRIVATE wb_headers)
    target_compile_options(json_output_test PRIVATE -UNDEBUG)
    add_test(NAME json_output_test COMMAND json_output_test)

    add_executable(chart_policy_test chart_policy_test.cpp)
    target_compile_options(chart_policy_test PRIVATE -UNDEBUG)
    add_test(NAME chart_policy_test COMMAND chart_policy_test)
    add_executable(dashboard_layout_test dashboard_layout_test.cpp)
    target_compile_options(dashboard_layout_test PRIVATE -UNDEBUG)
    add_test(NAME dashboard_layout_test COMMAND dashboard_layout_test)
    add_executable(custom_colors_test custom_colors_test.cpp ../src/brands.cpp)
    target_compile_options(custom_colors_test PRIVATE -UNDEBUG)
    add_test(NAME custom_colors_test COMMAND custom_colors_test)
    add_executable(adaptive_poll_test adaptive_poll_test.cpp)
    target_compile_options(adaptive_poll_test PRIVATE -UNDEBUG)
    add_test(NAME adaptive_poll_test COMMAND adaptive_poll_test)
    add_executable(reading_freshness_test reading_freshness_test.cpp)
    target_compile_options(reading_freshness_test PRIVATE -UNDEBUG)
    add_test(NAME reading_freshness_test COMMAND reading_freshness_test)

    add_executable(update_core_test update_core_test.cpp ../src/update_core.cpp)
    target_link_libraries(update_core_test PRIVATE wb_headers)
    target_compile_options(update_core_test PRIVATE -Wall -UNDEBUG)
    add_test(NAME update_core_test COMMAND update_core_test)
endif()
