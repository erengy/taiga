add_library(taiga-base STATIC)

target_sources(taiga-base PRIVATE
	chrono.cpp
	chrono.hpp
	file.cpp
	file.hpp
	log.cpp
	log.hpp
	preprocessor.h
	rss.hpp
	settings.cpp
	settings.hpp
	string.cpp
	string.hpp
	xml.cpp
	xml.hpp
)

target_link_libraries(taiga-base PUBLIC
	Qt6::Core
	taiga-config
	taiga-deps
)
