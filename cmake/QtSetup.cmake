set(CMAKE_AUTOMOC ON)
set(CMAKE_AUTORCC ON)
set(CMAKE_AUTOUIC OFF)

list(APPEND CMAKE_PREFIX_PATH "$ENV{QTDIR}/lib/cmake")

find_package(Qt6 REQUIRED COMPONENTS
	Concurrent
	Core
	Gui
	LinguistTools
	Network
	Sql
	Svg
	Widgets
)

if (NOT TARGET Qt6::QWebpPlugin)
	message(FATAL_ERROR "Qt Image Formats module (qtimageformats) is required")
endif()

qt_standard_project_setup(
	REQUIRES 6.10
)
