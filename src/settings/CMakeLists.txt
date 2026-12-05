add_library(taiga-settings STATIC)

target_sources(taiga-settings PRIVATE
	settings.cpp
	settings.hpp
)

target_link_libraries(taiga-settings PUBLIC
	Qt6::Core
	Qt6::Network
	taiga-base
	taiga-config
	taiga-core
	taiga-media
	taiga-track
)
