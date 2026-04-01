set(PROJECTION_SOURCES
    main.cpp
    src/demo_renderer.cpp
    src/demo.cpp
    src/demo_eventsystem.cpp
    src/demo_editor.cpp
)

set(PROJECTION_HEADERS
    include/demo_renderer.h
    include/demo.h
    include/demo_eventsystem.h
    include/demo_special_events.h
    include/demo_saving.h
    include/demo_editor.h
)

set(APP_NAME "demo")

create_app(
        NAME ${APP_NAME}
        FOLDER "Applications"
        SOURCES ${PROJECTION_SOURCES}
        HEADERS ${PROJECTION_HEADERS}
)