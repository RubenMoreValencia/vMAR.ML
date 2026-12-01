cmake_minimum_required(VERSION 3.21)
project(vMAR_ML VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)
include(CTest)

set(VMAR_ML_SOURCES src/status.c src/trace.c src/metrics.c
                    src/regimes.c src/frontier.c src/base.c
                    src/evaluation.c src/ffi.c src/meta_control.c
                    src/meta_execution.c)
option(VMAR_ML_BUILD_SHARED "Build experimental F4.1 shared C23 ABI" ON)

add_library(vmar_ml STATIC ${VMAR_ML_SOURCES})
if(VMAR_ML_BUILD_SHARED)
    add_library(vmar_ml_shared SHARED ${VMAR_ML_SOURCES})
    set_target_properties(vmar_ml_shared PROPERTIES OUTPUT_NAME vmar_ml
                          VERSION ${PROJECT_VERSION} SOVERSION 0)
endif()

foreach(target IN ITEMS vmar_ml)
    target_compile_features(${target} PUBLIC c_std_23)
    target_include_directories(${target} PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    if(NOT MSVC)
        target_link_libraries(${target} PUBLIC m)
    endif()
endforeach()

if(VMAR_ML_BUILD_SHARED)
    target_compile_features(vmar_ml_shared PUBLIC c_std_23)
    target_include_directories(vmar_ml_shared PUBLIC
        $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
        $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)
    if(NOT MSVC)
        target_link_libraries(vmar_ml_shared PUBLIC m)
    endif()
endif()

if(BUILD_TESTING)
    foreach(case IN ITEMS trace metrics regimes base evaluation ffi meta_control meta_execution)
        add_executable(test_${case} tests/test_${case}.c)
        target_link_libraries(test_${case} PRIVATE vmar_ml)
        add_test(NAME test_${case} COMMAND test_${case})
    endforeach()
    add_executable(emit_meta_control tests/emit_meta_control.c)
    target_link_libraries(emit_meta_control PRIVATE vmar_ml)
    add_executable(example_meta_control examples/c/03_meta_control.c)
    target_link_libraries(example_meta_control PRIVATE vmar_ml)
    if(VMAR_ML_BUILD_SHARED)
        # Dedicated smoke verifies the actual shared binary and loader.
        add_executable(test_ffi_shared tests/test_ffi.c)
        target_link_libraries(test_ffi_shared PRIVATE vmar_ml_shared)
        add_test(NAME test_ffi_shared COMMAND test_ffi_shared)
        add_executable(test_meta_control_shared tests/test_meta_control.c)
        target_link_libraries(test_meta_control_shared PRIVATE vmar_ml_shared)
        add_test(NAME test_meta_control_shared COMMAND test_meta_control_shared)
        add_executable(test_meta_execution_shared tests/test_meta_execution.c)
        target_link_libraries(test_meta_execution_shared PRIVATE vmar_ml_shared)
        add_test(NAME test_meta_execution_shared COMMAND test_meta_execution_shared)
    endif()
endif()

install(TARGETS vmar_ml EXPORT vmar_mlTargets
        ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR})
if(VMAR_ML_BUILD_SHARED)
    install(TARGETS vmar_ml_shared EXPORT vmar_mlTargets
            ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
            LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
            RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR})
endif()
install(DIRECTORY include/vmar_ml DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})
install(EXPORT vmar_mlTargets FILE vmar_mlTargets.cmake
        NAMESPACE vmar_ml:: DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/vmar_ml)
