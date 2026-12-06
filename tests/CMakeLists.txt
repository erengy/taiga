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

# gui links to app, which is part of the executable, so gui tests need its sources
add_library(taiga-test-app STATIC
	../src/app/application.cpp
	../src/app/application.hpp
	../src/app/migration.cpp
	../src/app/migration.hpp
)
target_link_libraries(taiga-test-app PUBLIC taiga-compat taiga-gui taiga-resources taiga-test-utils)

taiga_add_test(app/migration
	SOURCES ../src/app/migration.cpp ../src/app/migration.hpp
	LIBS taiga-compat taiga-share taiga-resources
)
taiga_add_test(base/chrono LIBS taiga-base)
taiga_add_test(base/file LIBS taiga-base)
taiga_add_test(base/log LIBS taiga-base)
taiga_add_test(base/settings LIBS taiga-base)
taiga_add_test(base/string LIBS taiga-base)
taiga_add_test(base/xml LIBS taiga-base)
taiga_add_test(compat/anime LIBS taiga-compat)
taiga_add_test(compat/common LIBS taiga-compat)
taiga_add_test(compat/history LIBS taiga-compat)
taiga_add_test(compat/list LIBS taiga-compat)
taiga_add_test(compat/settings LIBS taiga-compat)
taiga_add_test(gui/list/list_export LIBS taiga-test-app)
taiga_add_test(gui/models/anime_list_model LIBS taiga-test-app)
taiga_add_test(gui/models/anime_list_proxy_model LIBS taiga-test-app)
taiga_add_test(gui/models/history_model LIBS taiga-test-app)
taiga_add_test(gui/models/history_proxy_model LIBS taiga-test-app)
taiga_add_test(gui/utils/format LIBS taiga-test-app)
taiga_add_test(gui/utils/image_provider LIBS taiga-test-app)
taiga_add_test(gui/utils/rating LIBS taiga-test-app)
taiga_add_test(gui/utils/session LIBS taiga-test-app)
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
taiga_add_test(track/recognition_cache LIBS taiga-track taiga-resources)
taiga_add_test(track/recognition_index LIBS taiga-track)
taiga_add_test(track/recognition_normalize LIBS taiga-track)
taiga_add_test(track/recognition_path LIBS taiga-track)
taiga_add_test(track/recognition_validate LIBS taiga-track)
taiga_add_test(track/scanner LIBS taiga-track taiga-resources)
taiga_add_test(track/update_decision LIBS taiga-track)
taiga_add_test(track/update_session LIBS taiga-track taiga-resources)

# Plurals in text come from the English translation, which the app embeds
qt_add_lrelease(
	TS_FILES ${CMAKE_SOURCE_DIR}/src/resources/translations/taiga_en.ts
	LRELEASE_TARGET taiga-test-translations
	QM_FILES_OUTPUT_VARIABLE qm_files
)
qt_add_resources(taiga-test-gui-utils-format "translations"
	PREFIX "/i18n"
	BASE ${CMAKE_CURRENT_BINARY_DIR}
	FILES ${qm_files}
)
