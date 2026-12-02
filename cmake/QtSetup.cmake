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

if (WIN32)
	find_package(Qt6QWebpPlugin REQUIRED CONFIG PATHS "${Qt6_DIR}/../Qt6Gui" NO_DEFAULT_PATH)
endif()

qt_standard_project_setup(
	REQUIRES 6.10
)
