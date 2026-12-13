add_library(taiga-resources STATIC)

target_sources(taiga-resources PUBLIC
	deps.qrc
	gql.qrc
	icons.qrc
	styles.qrc
	sql.qrc
)

target_link_libraries(taiga-resources
	taiga-config
)
