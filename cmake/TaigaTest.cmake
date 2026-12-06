include(QtSetup)

find_package(Qt6 REQUIRED COMPONENTS Test)

# Adds the test `<path>`, built from `<path>_test.cpp` and any other `SOURCES` (e.g. test
# doubles), and linked with `LIBS`, the libraries of the folders it tests (e.g.
# `taiga_add_test(track/recognition_normalize LIBS taiga-track)`).
function(taiga_add_test path)
	cmake_parse_arguments(PARSE_ARGV 1 arg "" "" "SOURCES;LIBS")
	string(REPLACE "/" "-" name "taiga-test-${path}")
	add_executable(${name} ${path}_test.cpp ${arg_SOURCES})
	target_link_libraries(${name} PRIVATE taiga-test-utils ${arg_LIBS})
	# Keep tests out of bin/, next to the executable
	set_target_properties(${name} PROPERTIES RUNTIME_OUTPUT_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR})
	add_test(NAME ${path} COMMAND ${name})
	# Qt's libraries aren't deployed next to tests, and tests don't need a display
	set_tests_properties(${path} PROPERTIES ENVIRONMENT_MODIFICATION
		"PATH=path_list_prepend:$<TARGET_FILE_DIR:Qt6::Core>;QT_QPA_PLATFORM=set:offscreen"
	)
endfunction()
