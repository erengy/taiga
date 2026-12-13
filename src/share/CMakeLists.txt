add_library(taiga-share STATIC)

target_sources(taiga-share PRIVATE
	discord.cpp
	discord.hpp
	discord_ipc.cpp
	discord_ipc.hpp
	discord_rpc.cpp
	discord_rpc.hpp
	event.cpp
	event.hpp
	http.cpp
	http.hpp
	settings.cpp
	settings.hpp
)

target_link_libraries(taiga-share PUBLIC
	Qt6::Core
	Qt6::Network
	taiga-base
	taiga-config
	taiga-core
	taiga-media
	taiga-sync
	taiga-track
)
