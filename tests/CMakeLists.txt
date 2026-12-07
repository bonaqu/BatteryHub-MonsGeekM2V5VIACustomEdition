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

    add_executable(update_core_test update_core_test.cpp ../src/update_core.cpp)
    target_link_libraries(update_core_test PRIVATE wb_headers)
    target_compile_options(update_core_test PRIVATE -Wall -UNDEBUG)
    add_test(NAME update_core_test COMMAND update_core_test)
endif()
