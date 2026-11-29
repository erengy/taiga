set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

# Keep the compilation database at a fixed path for clang-tidy and clazy. Only
# Ninja and Makefile generators write one, elsewhere the copy would fail the build.
if (CMAKE_GENERATOR MATCHES "Ninja|Makefiles")
	add_custom_target(copy-compile-commands ALL
		COMMAND ${CMAKE_COMMAND} -E copy_if_different
			${CMAKE_BINARY_DIR}/compile_commands.json
			${CMAKE_SOURCE_DIR}/build/compile_commands.json
	)
endif()
