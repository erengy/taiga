# Writes the compilation database INPUT to OUTPUT with one entry per source
# file, keeping the first. Multi-config generators list every file once per
# configuration, and clang-tidy and clazy analyze every entry for a file.
#
#   cmake -DINPUT=<file> -DOUTPUT=<file> -P DedupeCompileCommands.cmake

file(READ "${INPUT}" json)
string(JSON count LENGTH "${json}")

set(entries "")
set(separator "")
if (count GREATER 0)
	math(EXPR last "${count} - 1")
	foreach(i RANGE ${last})
		string(JSON entry GET "${json}" ${i})
		string(JSON source GET "${entry}" file)
		string(MD5 key "${source}")
		if (NOT DEFINED seen_${key})
			set(seen_${key} TRUE)
			string(APPEND entries "${separator}${entry}")
			set(separator ",\n")
		endif()
	endforeach()
endif()

file(WRITE "${OUTPUT}" "[\n${entries}\n]\n")
