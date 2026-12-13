add_library(taiga-sync STATIC)

target_sources(taiga-sync PRIVATE
	anilist/anilist.cpp
	anilist/anilist.hpp
	anilist/anilist_auth.cpp
	anilist/anilist_error.cpp
	anilist/anilist_error.hpp
	anilist/anilist_parsers.cpp
	anilist/anilist_parsers.hpp
	anilist/anilist_ratings.cpp
	anilist/anilist_ratings.hpp
	anilist/anilist_utils.cpp
	anilist/anilist_utils.hpp
	kitsu/kitsu.cpp
	kitsu/kitsu.hpp
	kitsu/kitsu_auth.cpp
	kitsu/kitsu_error.cpp
	kitsu/kitsu_error.hpp
	kitsu/kitsu_parsers.cpp
	kitsu/kitsu_parsers.hpp
	kitsu/kitsu_ratings.cpp
	kitsu/kitsu_ratings.hpp
	kitsu/kitsu_utils.cpp
	kitsu/kitsu_utils.hpp
	myanimelist/myanimelist.cpp
	myanimelist/myanimelist.hpp
	myanimelist/myanimelist_auth.cpp
	myanimelist/myanimelist_error.cpp
	myanimelist/myanimelist_error.hpp
	myanimelist/myanimelist_parsers.cpp
	myanimelist/myanimelist_parsers.hpp
	myanimelist/myanimelist_ratings.cpp
	myanimelist/myanimelist_ratings.hpp
	myanimelist/myanimelist_utils.cpp
	myanimelist/myanimelist_utils.hpp
	list_updates.cpp
	list_updates.hpp
	queue.cpp
	queue.hpp
	service.cpp
	service.hpp
	settings.cpp
	settings.hpp
)

target_link_libraries(taiga-sync PUBLIC
	Qt6::Core
	Qt6::Network
	Qt6::Sql
	taiga-base
	taiga-config
	taiga-core
	taiga-media
)
