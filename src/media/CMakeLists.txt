add_library(taiga-media STATIC)

target_sources(taiga-media PRIVATE
	anime_db.cpp
	anime_db.hpp
	anime_history.cpp
	anime_history.hpp
	anime_list_utils.cpp
	anime_list_utils.hpp
	anime_list.hpp
	anime_season.cpp
	anime_season.hpp
	anime_settings.hpp
	anime_utils.cpp
	anime_utils.hpp
	anime.hpp
	settings.cpp
	settings.hpp
)

target_link_libraries(taiga-media PUBLIC
	Qt6::Core
	Qt6::Sql
	taiga-base
	taiga-config
	taiga-core
)
