set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Keep the compilation database at a fixed path for clang-tidy and clazy. Only
# Ninja and Makefile generators write one, elsewhere the copy would fail the build.
#
# The copy has one entry per file, from the configuration being built (see
# DedupeCompileCommands.cmake), since files generated for other configurations
# (e.g. moc's) may not exist. Deduplicating reruns only when CMake regenerates the
# database, but every build copies the result, so the preset and configuration
# built last win.
if (CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
	set(deduped ${CMAKE_BINARY_DIR}/compile_commands_deduped_$<CONFIG>.json)
	add_custom_command(
		OUTPUT ${deduped}
		COMMAND ${CMAKE_COMMAND}
			-DINPUT=${CMAKE_BINARY_DIR}/compile_commands.json
			-DOUTPUT=${deduped}
			-DCONFIG=$<CONFIG>
			-P ${CMAKE_CURRENT_LIST_DIR}/DedupeCompileCommands.cmake
		DEPENDS
			${CMAKE_BINARY_DIR}/compile_commands.json
			${CMAKE_CURRENT_LIST_DIR}/DedupeCompileCommands.cmake
		COMMENT "Deduplicating compile_commands.json"
		VERBATIM
	)
	add_custom_target(copy-compile-commands ALL
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			${deduped}
			${CMAKE_SOURCE_DIR}/build/compile_commands.json
		DEPENDS ${deduped}
		VERBATIM
	)
endif()
