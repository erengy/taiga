include(QtSetup)

include_directories(${CMAKE_CURRENT_SOURCE_DIR})

# Libraries in dependency order: each one may only depend on the ones before it.
# gui is the exception, since it also uses app, which is part of the executable.
add_subdirectory(base)
add_subdirectory(taiga)
add_subdirectory(media)
add_subdirectory(compat)
add_subdirectory(sync)
add_subdirectory(track)
add_subdirectory(share)
add_subdirectory(gui)
add_subdirectory(resources)

add_executable(taiga)

target_sources(taiga PRIVATE
	app/application.cpp
	app/application.hpp
	app/migration.cpp
	app/migration.hpp

	main.cpp
)

target_link_libraries(taiga PRIVATE
	Qt6::Core
	Qt6::Gui
	Qt6::Network
	Qt6::Sql
	Qt6::Widgets
	taiga-compat
	taiga-config
	taiga-gui
	taiga-resources
	taiga-share
)

if (CMAKE_SYSTEM_NAME STREQUAL "Windows")
	set_target_properties(taiga PROPERTIES OUTPUT_NAME Taiga)
	set_target_properties(taiga PROPERTIES WIN32_EXECUTABLE ON)
	target_sources(taiga PRIVATE
		resources/taiga.manifest
		resources/taiga.rc
	)

	add_custom_command(TARGET taiga POST_BUILD
		COMMAND Qt6::windeployqt "$<IF:$<CONFIG:Debug>,--debug,--release>" --no-translations "$<TARGET_FILE:taiga>"
		VERBATIM
	)

	if (MSVC)
		string(TOLOWER "${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}" TAIGA_MSVCRT_ARCH)
		if (NOT TAIGA_MSVCRT_ARCH MATCHES "^(x64|arm64)$")
			message(FATAL_ERROR "Unsupported MSVC runtime architecture: ${CMAKE_CXX_COMPILER_ARCHITECTURE_ID}")
		endif()

		file(GLOB TAIGA_MSVCRT_DLLS "$ENV{VCToolsRedistDir}/${TAIGA_MSVCRT_ARCH}/Microsoft.VC*.CRT/*.dll")
		if (NOT TAIGA_MSVCRT_DLLS)
			message(FATAL_ERROR "Unable to locate the MSVC runtime DLLs for the portable Windows build")
		endif()

		add_custom_command(TARGET taiga POST_BUILD
			COMMAND ${CMAKE_COMMAND} -E copy_if_different ${TAIGA_MSVCRT_DLLS} "$<TARGET_FILE_DIR:taiga>"
			VERBATIM
		)
	endif()
endif()

qt_add_translations(taiga
	SOURCE_TARGETS taiga-gui
	TS_FILE_BASE taiga
	TS_FILE_DIR resources/translations
	LUPDATE_OPTIONS -no-obsolete -locations none
)
