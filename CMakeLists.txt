cmake_minimum_required(VERSION 3.21)

project(QFluentRibbon VERSION 0.1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_AUTOMOC ON)

if(MSVC)
	set(CMAKE_MSVC_RUNTIME_LIBRARY "MultiThreaded$<$<CONFIG:Debug>:Debug>DLL")
	add_compile_options(/MP)
	# Emit PDBs in Release too: WER crash dumps symbolicate against our
	# binaries when PDBs sit beside them (see e.g. Volition's
	# scripts/analyze_crash.py). /Zi keeps compiler Release optimization;
	# /DEBUG:FULL emits a linker PDB and would otherwise disable /OPT:REF/ICF.
	add_compile_options("$<$<CONFIG:Release>:/Zi>")
	add_link_options("$<$<CONFIG:Release>:/DEBUG:FULL;/OPT:REF;/OPT:ICF>")
endif()

option(QFR_BUILD_SHARED "Build qfr_ribbon as a shared library" ON)
option(QFR_BUILD_EXAMPLES "Build demo application (qfr_demo)" ON)
option(QFR_BUILD_TESTS "Build tests" OFF)
option(QFR_INSTALL "Install library, headers, and CMake package" ON)
option(QFR_BUILD_QTE_ADAPTER
	"Build the optional qfr_qte adapter (QFluentRibbon::qte), which links QThemeEngine" ON)

include(GNUInstallDirs)
include(GenerateExportHeader)

find_package(Qt6 REQUIRED COMPONENTS Widgets)

# Release-only Qt installations still link in Debug; deploy release Qt in that
# case because qwindowsd/qwindowsd plugins are not available.
set(QFR_QT_DEPLOY_FLAG "--release")
if(TARGET Qt6::Core)
	get_target_property(_qfr_qt_configs Qt6::Core IMPORTED_CONFIGURATIONS)
	if(_qfr_qt_configs)
		foreach(_qfr_qt_config IN LISTS _qfr_qt_configs)
			string(TOUPPER "${_qfr_qt_config}" _qfr_qt_config_upper)
			if(_qfr_qt_config_upper STREQUAL "DEBUG")
				set(QFR_QT_DEPLOY_FLAG "$<IF:$<CONFIG:Debug>,--debug,--release>")
				break()
			endif()
		endforeach()
	endif()
endif()

set(QFR_LIB_SOURCES
	src/ribbon_tokens.cpp
	src/ribbon_theme_source.cpp
	src/theme_bridge.cpp
	src/ribbon_bar.cpp
	src/ribbon_tab.cpp
	src/ribbon_group.cpp
	src/ribbon_window.cpp
	src/screen_tip.cpp
	src/quick_access_bar.cpp
	src/backstage.cpp
	src/key_tip.cpp
	src/ribbon_gallery.cpp
	src/layout/collapse.cpp
	include/qfluentribbon/ribbon_tokens.hpp
	include/qfluentribbon/ribbon_theme_source.hpp
	include/qfluentribbon/theme_bridge.hpp
	include/qfluentribbon/ribbon_bar.hpp
	include/qfluentribbon/ribbon_tab.hpp
	include/qfluentribbon/ribbon_group.hpp
	include/qfluentribbon/ribbon_window.hpp
	include/qfluentribbon/ribbon_types.hpp
	include/qfluentribbon/screen_tip.hpp
	include/qfluentribbon/quick_access_bar.hpp
	include/qfluentribbon/backstage.hpp
	include/qfluentribbon/key_tip.hpp
	include/qfluentribbon/ribbon_gallery.hpp
	include/qfluentribbon/layout/collapse.hpp
	include/qfluentribbon/qfluentribbon.hpp
)

if(QFR_BUILD_SHARED)
	add_library(qfr_ribbon SHARED ${QFR_LIB_SOURCES})
else()
	add_library(qfr_ribbon STATIC ${QFR_LIB_SOURCES})
endif()
add_library(QFluentRibbon::ribbon ALIAS qfr_ribbon)

set(QFR_GENERATED_INCLUDE_DIR "${CMAKE_CURRENT_BINARY_DIR}/include")
file(MAKE_DIRECTORY "${QFR_GENERATED_INCLUDE_DIR}/qfluentribbon")
generate_export_header(qfr_ribbon
	BASE_NAME QFR
	EXPORT_MACRO_NAME QFR_EXPORT
	EXPORT_FILE_NAME "${QFR_GENERATED_INCLUDE_DIR}/qfluentribbon/qfluentribbon_export.hpp"
)

target_include_directories(qfr_ribbon
	PUBLIC
		$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
		$<BUILD_INTERFACE:${QFR_GENERATED_INCLUDE_DIR}>
		$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_link_libraries(qfr_ribbon PUBLIC Qt6::Widgets)

set_target_properties(qfr_ribbon PROPERTIES
	OUTPUT_NAME qfr_ribbon
	EXPORT_NAME ribbon
	VERSION ${PROJECT_VERSION}
	SOVERSION ${PROJECT_VERSION_MAJOR}
	CXX_VISIBILITY_PRESET hidden
	VISIBILITY_INLINES_HIDDEN ON
)

# Resolve QThemeEngine once for the adapter and the Gallery. The core qfr_ribbon
# target never links QTE; qfr_qte is a separate component for QTE-integrated apps.
set(QFR_HAVE_QTE FALSE)
if(QFR_BUILD_QTE_ADAPTER OR QFR_BUILD_EXAMPLES)
	if(TARGET QThemeEngine::engine)
		set(QFR_HAVE_QTE TRUE)
		set(QFR_QTE_TARGET QThemeEngine::engine)
	elseif(TARGET qte_engine)
		set(QFR_HAVE_QTE TRUE)
		set(QFR_QTE_TARGET qte_engine)
	else()
		find_package(QThemeEngine CONFIG QUIET)
		if(QThemeEngine_FOUND)
			set(QFR_HAVE_QTE TRUE)
			set(QFR_QTE_TARGET QThemeEngine::engine)
		endif()
	endif()
endif()

if(QFR_HAVE_QTE)
	message(STATUS "QFluentRibbon: QThemeEngine adapter available (${QFR_QTE_TARGET})")
endif()

if(QFR_BUILD_QTE_ADAPTER AND QFR_HAVE_QTE)
	add_library(qfr_qte STATIC
		src/qte_theme_source.cpp
		include/qfluentribbon/qte_theme_source.hpp
	)
	add_library(QFluentRibbon::qte ALIAS qfr_qte)
	target_include_directories(qfr_qte
		PUBLIC
			$<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/include>
			$<BUILD_INTERFACE:${QFR_GENERATED_INCLUDE_DIR}>
			$<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
	)
	target_link_libraries(qfr_qte PUBLIC qfr_ribbon ${QFR_QTE_TARGET})
	set_target_properties(qfr_qte PROPERTIES
		OUTPUT_NAME qfr_qte
		EXPORT_NAME qte
	)
endif()

if(QFR_BUILD_EXAMPLES)
	if(NOT QFR_HAVE_QTE)
		message(FATAL_ERROR "QFR_BUILD_EXAMPLES requires QThemeEngine (install QTE or set QFR_BUILD_EXAMPLES=OFF)")
	endif()
	if(NOT TARGET qfr_qte)
		message(FATAL_ERROR "QFR_BUILD_EXAMPLES requires the qfr_qte adapter (set QFR_BUILD_QTE_ADAPTER=ON)")
	endif()
	add_executable(qfr_demo
		examples/gallery/main.cpp
	)
	target_link_libraries(qfr_demo PRIVATE qfr_ribbon qfr_qte)
	set_target_properties(qfr_demo PROPERTIES WIN32_EXECUTABLE TRUE)
	if(WIN32)
		find_program(QFR_WINDEPLOYQT_EXECUTABLE windeployqt HINTS "${Qt6_DIR}/../../../bin" "$ENV{QTDIR}/bin")
		add_custom_command(TARGET qfr_demo POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
					$<TARGET_FILE:qfr_ribbon>
					$<TARGET_FILE_DIR:qfr_demo>
			COMMAND ${CMAKE_COMMAND} -E copy_if_different
					$<TARGET_FILE:${QFR_QTE_TARGET}>
					$<TARGET_FILE_DIR:qfr_demo>
			COMMENT "Copy qfr_ribbon.dll + qte_engine.dll beside qfr_demo"
			VERBATIM
		)
		if(QFR_WINDEPLOYQT_EXECUTABLE)
			add_custom_command(TARGET qfr_demo POST_BUILD
				COMMAND "${QFR_WINDEPLOYQT_EXECUTABLE}" ${QFR_QT_DEPLOY_FLAG} --no-translations --compiler-runtime
					"$<TARGET_FILE:qfr_demo>"
				COMMENT "windeployqt: deploy Qt runtime beside qfr_demo"
			)
		endif()
	endif()
endif()

if(QFR_BUILD_TESTS)
	find_package(Qt6 REQUIRED COMPONENTS Test)
	enable_testing()
	add_executable(qfr_tests tests/test_collapse.cpp)
	target_link_libraries(qfr_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_tests COMMAND qfr_tests)

	add_executable(qfr_qat_tests tests/test_qat_state.cpp)
	target_link_libraries(qfr_qat_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_qat_tests COMMAND qfr_qat_tests)

	add_executable(qfr_group_action_tests tests/test_ribbon_group_actions.cpp)
	target_link_libraries(qfr_group_action_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_group_action_tests COMMAND qfr_group_action_tests)

	# Phase B1: ThemeBridge::bind coverage with a fake RibbonThemeSource. Links only
	# qfr_ribbon + Qt6::Test — deliberately no find_package(QThemeEngine) here.
	add_executable(qfr_theme_bridge_tests tests/test_theme_bridge_bind.cpp)
	target_link_libraries(qfr_theme_bridge_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_theme_bridge_tests COMMAND qfr_theme_bridge_tests)
	set_tests_properties(qfr_theme_bridge_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

	# Phase 0 lock: fixed-width round-trip collapse (offscreen, pinned DPI scale).
	# Asserts tier monotonicity and an upper bound on LayoutRequest events.
	add_executable(qfr_collapse_roundtrip_tests tests/test_collapse_roundtrip.cpp)
	target_link_libraries(qfr_collapse_roundtrip_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_collapse_roundtrip_tests COMMAND qfr_collapse_roundtrip_tests)
	set_tests_properties(qfr_collapse_roundtrip_tests PROPERTIES
		ENVIRONMENT "QT_QPA_PLATFORM=offscreen;QT_SCALE_FACTOR=1"
		TIMEOUT 60
	)

	# Phase 2a acceptance: a consumer that includes ONLY ribbon.hpp compiles
	# and drives the stable surface; also locks the ThemeBridge lifetime
	# contract (observed via QPointer, never owned).
	add_executable(qfr_ribbon_header_tests tests/test_ribbon_header_only.cpp)
	target_link_libraries(qfr_ribbon_header_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_ribbon_header_tests COMMAND qfr_ribbon_header_tests)
	set_tests_properties(qfr_ribbon_header_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

	# Phase 2b hard gate: per-bridge token caches. Two RibbonBars bound to two
	# bridges with different snapshots must not cross-contaminate; bridge-less
	# controls keep reading the process-global default cache.
	add_executable(qfr_per_bridge_tests tests/test_per_bridge_cache.cpp)
	target_link_libraries(qfr_per_bridge_tests PRIVATE qfr_ribbon Qt6::Test)
	add_test(NAME qfr_per_bridge_tests COMMAND qfr_per_bridge_tests)
	set_tests_properties(qfr_per_bridge_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")

	# Optional qfr_qte adapter coverage: links QThemeEngine through qfr_qte (the
	# core qfr_ribbon target is not on this link line). Verifies the adapter
	# snapshots colors + the complete ribbon.* metric set + DPI from a real
	# Engine, and forwards appearance changes as themeChanged().
	if(TARGET qfr_qte)
		add_executable(qfr_qte_tests tests/test_qte_adapter.cpp)
		target_link_libraries(qfr_qte_tests PRIVATE qfr_qte Qt6::Test)
		add_test(NAME qfr_qte_tests COMMAND qfr_qte_tests)
		set_tests_properties(qfr_qte_tests PROPERTIES ENVIRONMENT "QT_QPA_PLATFORM=offscreen")
	endif()

	if(WIN32 AND QFR_BUILD_SHARED)
		foreach(_qfr_test IN ITEMS qfr_tests qfr_qat_tests qfr_group_action_tests qfr_theme_bridge_tests
								   qfr_collapse_roundtrip_tests qfr_ribbon_header_tests qfr_per_bridge_tests)
			add_custom_command(TARGET ${_qfr_test} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:qfr_ribbon>
						$<TARGET_FILE_DIR:${_qfr_test}>
				COMMENT "Copy qfr_ribbon.dll beside ${_qfr_test}"
				VERBATIM
			)
		endforeach()
		# The bind test exercises RibbonBar (widgets) headless: deploy the Qt runtime
		# and the offscreen platform plugin beside it so ctest needs no PATH setup.
		# The collapse round-trip and ribbon-header tests run offscreen too and
		# need the same runtime.
		foreach(_qfr_qt_lib IN ITEMS Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
			add_custom_command(TARGET qfr_theme_bridge_tests POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:${_qfr_qt_lib}>
						$<TARGET_FILE_DIR:qfr_theme_bridge_tests>
				VERBATIM
			)
			add_custom_command(TARGET qfr_collapse_roundtrip_tests POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:${_qfr_qt_lib}>
						$<TARGET_FILE_DIR:qfr_collapse_roundtrip_tests>
				VERBATIM
			)
			add_custom_command(TARGET qfr_ribbon_header_tests POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:${_qfr_qt_lib}>
						$<TARGET_FILE_DIR:qfr_ribbon_header_tests>
				VERBATIM
			)
			add_custom_command(TARGET qfr_per_bridge_tests POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:${_qfr_qt_lib}>
						$<TARGET_FILE_DIR:qfr_per_bridge_tests>
				VERBATIM
			)
		endforeach()
		foreach(_qfr_qt_test IN ITEMS qfr_theme_bridge_tests qfr_collapse_roundtrip_tests qfr_ribbon_header_tests qfr_per_bridge_tests)
			add_custom_command(TARGET ${_qfr_qt_test} POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:${_qfr_qt_test}>/platforms
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						"${Qt6_DIR}/../../../plugins/platforms/qoffscreen.dll"
						$<TARGET_FILE_DIR:${_qfr_qt_test}>/platforms/
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						"${Qt6_DIR}/../../../plugins/platforms/qwindows.dll"
						$<TARGET_FILE_DIR:${_qfr_qt_test}>/platforms/
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						"${Qt6_DIR}/../../../plugins/platforms/qminimal.dll"
						$<TARGET_FILE_DIR:${_qfr_qt_test}>/platforms/
				COMMENT "Copy Qt runtime + platform plugins beside ${_qfr_qt_test}"
				VERBATIM
			)
		endforeach()
		# The qfr_qte test runs offscreen and needs the QTE runtime too.
		if(TARGET qfr_qte_tests)
			add_custom_command(TARGET qfr_qte_tests POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:qfr_ribbon>
						$<TARGET_FILE_DIR:qfr_qte_tests>
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						$<TARGET_FILE:${QFR_QTE_TARGET}>
						$<TARGET_FILE_DIR:qfr_qte_tests>
				COMMENT "Copy qfr_ribbon.dll + qte_engine.dll beside qfr_qte_tests"
				VERBATIM
			)
			foreach(_qfr_qt_lib IN ITEMS Qt6::Core Qt6::Gui Qt6::Widgets Qt6::Test)
				add_custom_command(TARGET qfr_qte_tests POST_BUILD
					COMMAND ${CMAKE_COMMAND} -E copy_if_different
							$<TARGET_FILE:${_qfr_qt_lib}>
							$<TARGET_FILE_DIR:qfr_qte_tests>
					VERBATIM
				)
			endforeach()
			add_custom_command(TARGET qfr_qte_tests POST_BUILD
				COMMAND ${CMAKE_COMMAND} -E make_directory $<TARGET_FILE_DIR:qfr_qte_tests>/platforms
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						"${Qt6_DIR}/../../../plugins/platforms/qoffscreen.dll"
						$<TARGET_FILE_DIR:qfr_qte_tests>/platforms/
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						"${Qt6_DIR}/../../../plugins/platforms/qwindows.dll"
						$<TARGET_FILE_DIR:qfr_qte_tests>/platforms/
				COMMAND ${CMAKE_COMMAND} -E copy_if_different
						"${Qt6_DIR}/../../../plugins/platforms/qminimal.dll"
						$<TARGET_FILE_DIR:qfr_qte_tests>/platforms/
				COMMENT "Copy Qt runtime + platform plugins beside qfr_qte_tests"
				VERBATIM
			)
		endif()
	endif()
endif()

if(QFR_INSTALL)
	include(CMakePackageConfigHelpers)

	install(TARGETS qfr_ribbon
		EXPORT QFluentRibbonTargets
		ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
		LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
		RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
		INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
	)

	install(DIRECTORY include/qfluentribbon
		DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
		FILES_MATCHING PATTERN "*.hpp"
	)
	install(FILES "${QFR_GENERATED_INCLUDE_DIR}/qfluentribbon/qfluentribbon_export.hpp"
		DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/qfluentribbon
	)

	install(EXPORT QFluentRibbonTargets
		FILE QFluentRibbonTargets.cmake
		NAMESPACE QFluentRibbon::
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QFluentRibbon
	)

	# The QTE adapter is a separate component: it links QThemeEngine, so it is
	# exported apart from the core targets. The package config only pulls it in
	# when the consumer requests the "qte" component (find_dependency(QThemeEngine)).
	if(TARGET qfr_qte)
		install(TARGETS qfr_qte
			EXPORT QFluentRibbonQteTargets
			ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
			LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
			RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
			INCLUDES DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}
		)
		install(EXPORT QFluentRibbonQteTargets
			FILE QFluentRibbonQteTargets.cmake
			NAMESPACE QFluentRibbon::
			DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QFluentRibbon
		)
	endif()

	configure_package_config_file(
		"${CMAKE_CURRENT_SOURCE_DIR}/cmake/QFluentRibbonConfig.cmake.in"
		"${CMAKE_CURRENT_BINARY_DIR}/QFluentRibbonConfig.cmake"
		INSTALL_DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QFluentRibbon
	)

	write_basic_package_version_file(
		"${CMAKE_CURRENT_BINARY_DIR}/QFluentRibbonConfigVersion.cmake"
		VERSION ${PROJECT_VERSION}
		COMPATIBILITY SameMinorVersion
	)

	install(FILES
		"${CMAKE_CURRENT_BINARY_DIR}/QFluentRibbonConfig.cmake"
		"${CMAKE_CURRENT_BINARY_DIR}/QFluentRibbonConfigVersion.cmake"
		DESTINATION ${CMAKE_INSTALL_LIBDIR}/cmake/QFluentRibbon
	)
endif()

# Phase 0: core library link-line guard (dependency law). Reads the real
# target_link_libraries() arguments, so comments are never matched; the
# Gallery example and tests are not core targets and are exempt by
# construction (the example deliberately links QThemeEngine::engine).
include(${CMAKE_CURRENT_SOURCE_DIR}/cmake/CheckCoreLinkDependencies.cmake)
qfr_assert_core_link_isolated(qfr_ribbon)

# Opt-in strict build: /permissive- + /W4 on QFR's own targets only (Qt is SYSTEM).
option(QFR_STRICT_WARNINGS "Apply /permissive- /W4 to QFR targets" OFF)
if(QFR_STRICT_WARNINGS AND MSVC)
	foreach(_qfr_tgt qfr_ribbon qfr_qte qfr_demo qfr_tests qfr_qat_tests qfr_group_action_tests qfr_theme_bridge_tests qfr_collapse_roundtrip_tests qfr_ribbon_header_tests qfr_per_bridge_tests qfr_qte_tests)
		if(TARGET ${_qfr_tgt})
			target_compile_options(${_qfr_tgt} PRIVATE /permissive- /W4 /WX)
		endif()
	endforeach()
endif()

message(STATUS "QFluentRibbon ${PROJECT_VERSION}: shared=${QFR_BUILD_SHARED} examples=${QFR_BUILD_EXAMPLES} tests=${QFR_BUILD_TESTS} install=${QFR_INSTALL}")
