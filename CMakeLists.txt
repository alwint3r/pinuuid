cmake_minimum_required(VERSION 3.15)

project(pinuuid VERSION 0.1.0 LANGUAGES C)

include(GNUInstallDirs)

option(PINUUID_BUILD_TESTS "Build pinuuid tests" ON)

if(NOT TARGET pinrad::pinrad)
	find_package(pinrad CONFIG REQUIRED)
endif()

add_library(pinuuid src/pinuuid.c)
add_library(pinuuid::pinuuid ALIAS pinuuid)

target_include_directories(pinuuid
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
		$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>)

set_target_properties(pinuuid PROPERTIES
	C_STANDARD 99
	C_STANDARD_REQUIRED ON
	VERSION ${PROJECT_VERSION})

target_link_libraries(pinuuid PUBLIC pinrad::pinrad)

if(PINUUID_BUILD_TESTS)
	enable_testing()
	add_executable(pinuuid_tests tests/pinuuid_tests.c)
	target_link_libraries(pinuuid_tests PRIVATE pinuuid)
	add_test(NAME pinuuid_tests COMMAND pinuuid_tests)
endif()

include(CMakePackageConfigHelpers)

write_basic_package_version_file(
	"${CMAKE_CURRENT_BINARY_DIR}/pinuuidConfigVersion.cmake"
	VERSION ${PROJECT_VERSION}
	COMPATIBILITY SameMajorVersion)

configure_package_config_file(
	"${CMAKE_CURRENT_SOURCE_DIR}/cmake/pinuuidConfig.cmake.in"
	"${CMAKE_CURRENT_BINARY_DIR}/pinuuidConfig.cmake"
	INSTALL_DESTINATION "${CMAKE_INSTALL_LIBDIR}/cmake/pinuuid")

install(TARGETS pinuuid
	EXPORT pinuuidTargets
	ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
	LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
	RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
	INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(DIRECTORY include/ DESTINATION ${CMAKE_INSTALL_INCLUDEDIR})

install(EXPORT pinuuidTargets
	NAMESPACE pinuuid::
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pinuuid)

install(FILES
	"${CMAKE_CURRENT_BINARY_DIR}/pinuuidConfig.cmake"
	"${CMAKE_CURRENT_BINARY_DIR}/pinuuidConfigVersion.cmake"
	DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/pinuuid)
