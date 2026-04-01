set(PROJECTION_SOURCES
    main.cpp
    src/primitive_renderer.cpp
)

set(PROJECTION_HEADERS
    include/primitive_renderer.h
)

set(APP_NAME "primitive")

create_app(
        NAME ${APP_NAME}
        FOLDER "Applications/SandBox"
        SOURCES ${PROJECTION_SOURCES}
        HEADERS ${PROJECTION_HEADERS}
)