add_library(taiga-compat STATIC)

target_sources(taiga-compat PRIVATE
	anime.cpp
	anime.hpp
	common.cpp
	common.hpp
	history.cpp
	history.hpp
	list.cpp
	list.hpp
	settings.cpp
	settings.hpp
)

target_link_libraries(taiga-compat PUBLIC
	Qt6::Core
	Qt6::Network
	taiga-base
	taiga-config
	taiga-media
)
