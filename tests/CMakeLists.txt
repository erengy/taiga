include(TaigaTest)

add_library(taiga-test-utils STATIC)

target_sources(taiga-test-utils PRIVATE
	utils/data_folder.cpp
	utils/data_folder.hpp
	utils/fake_network.cpp
	utils/fake_network.hpp
)

target_include_directories(taiga-test-utils PUBLIC
	${CMAKE_SOURCE_DIR}/src
	${CMAKE_CURRENT_SOURCE_DIR}
)

target_compile_definitions(taiga-test-utils PUBLIC
	TAIGA_TEST_DATA_DIR="${CMAKE_CURRENT_SOURCE_DIR}/data"
)

target_link_libraries(taiga-test-utils PUBLIC
	Qt6::Core
	Qt6::Network
	Qt6::Test
	taiga-config
	taiga-core
)

taiga_add_test(app/migration
	SOURCES ../src/app/migration.cpp ../src/app/migration.hpp
	LIBS taiga-compat taiga-share taiga-resources
)
taiga_add_test(base/chrono LIBS taiga-base)
taiga_add_test(base/file LIBS taiga-base)
taiga_add_test(base/settings LIBS taiga-base)
taiga_add_test(base/string LIBS taiga-base)
taiga_add_test(base/xml LIBS taiga-base)
taiga_add_test(compat/anime LIBS taiga-compat)
taiga_add_test(compat/common LIBS taiga-compat)
taiga_add_test(compat/history LIBS taiga-compat)
taiga_add_test(compat/list LIBS taiga-compat)
taiga_add_test(compat/settings LIBS taiga-compat)
taiga_add_test(media/anime_db LIBS taiga-media taiga-resources)
taiga_add_test(media/anime_history LIBS taiga-media taiga-resources)
taiga_add_test(media/anime_list_utils LIBS taiga-media)
taiga_add_test(media/anime_season LIBS taiga-media)
taiga_add_test(media/anime_utils LIBS taiga-media taiga-resources)
taiga_add_test(share/discord LIBS taiga-share taiga-resources)
taiga_add_test(share/discord_ipc
	SOURCES share/fake_discord.cpp share/fake_discord.hpp
	LIBS taiga-share
)
taiga_add_test(share/discord_rpc
	SOURCES share/fake_discord.cpp share/fake_discord.hpp
	LIBS taiga-share
)
taiga_add_test(share/event LIBS taiga-share taiga-resources)
taiga_add_test(share/http LIBS taiga-share taiga-resources)
taiga_add_test(sync/anilist/anilist LIBS taiga-sync taiga-resources)
taiga_add_test(sync/anilist/anilist_parsers LIBS taiga-sync)
taiga_add_test(sync/anilist/anilist_ratings LIBS taiga-sync)
taiga_add_test(sync/anilist/anilist_utils LIBS taiga-sync)
taiga_add_test(sync/kitsu/kitsu LIBS taiga-sync taiga-resources)
taiga_add_test(sync/kitsu/kitsu_parsers LIBS taiga-sync)
taiga_add_test(sync/kitsu/kitsu_ratings LIBS taiga-sync)
taiga_add_test(sync/kitsu/kitsu_utils LIBS taiga-sync)
taiga_add_test(sync/myanimelist/myanimelist LIBS taiga-sync taiga-resources)
taiga_add_test(sync/myanimelist/myanimelist_parsers LIBS taiga-sync)
taiga_add_test(sync/myanimelist/myanimelist_ratings LIBS taiga-sync)
taiga_add_test(sync/myanimelist/myanimelist_utils LIBS taiga-sync)
taiga_add_test(sync/list_updates LIBS taiga-sync taiga-resources)
taiga_add_test(sync/queue LIBS taiga-sync taiga-resources)
taiga_add_test(sync/service LIBS taiga-sync taiga-resources)
taiga_add_test(taiga/accounts LIBS taiga-core)
taiga_add_test(taiga/network LIBS taiga-core)
taiga_add_test(taiga/settings_store LIBS taiga-core)
taiga_add_test(track/episode LIBS taiga-track)
taiga_add_test(track/media LIBS taiga-track)
taiga_add_test(track/media_player LIBS taiga-track taiga-resources)
taiga_add_test(track/play LIBS taiga-track taiga-resources)
taiga_add_test(track/recognition LIBS taiga-track taiga-resources)
taiga_add_test(track/recognition_index LIBS taiga-track)
taiga_add_test(track/recognition_normalize LIBS taiga-track)
taiga_add_test(track/recognition_path LIBS taiga-track)
taiga_add_test(track/recognition_validate LIBS taiga-track)
taiga_add_test(track/scanner LIBS taiga-track taiga-resources)
taiga_add_test(track/update_decision LIBS taiga-track)
taiga_add_test(track/update_session LIBS taiga-track taiga-resources)
