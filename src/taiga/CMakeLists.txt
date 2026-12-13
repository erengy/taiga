add_library(taiga-core STATIC)

target_sources(taiga-core PRIVATE
	accounts.cpp
	accounts.hpp
	config.h
	network.cpp
	network.hpp
	path.cpp
	path.hpp
	settings.cpp
	settings.hpp
	settings_store.cpp
	settings_store.hpp
	version.cpp
	version.hpp
)

target_link_libraries(taiga-core PUBLIC
	Qt6::Core
	Qt6::Network
	taiga-base
	taiga-config
	taiga-deps
)

if (TAIGA_PORTABLE)
	target_compile_definitions(taiga-core PRIVATE TAIGA_PORTABLE)
endif()
