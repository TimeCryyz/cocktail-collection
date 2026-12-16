cmake_minimum_required(VERSION 3.21)

project(CocktailCollection VERSION 1.0 LANGUAGES CXX)

set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

find_package(Qt6 6.3 REQUIRED COMPONENTS Core Gui Widgets Sql Network)
qt_standard_project_setup()

qt_add_executable(cocktail-collection
    src/main.cpp
    src/mainwindow.cpp
    src/mainwindow.h
    src/addcocktaildialog.cpp
    src/addcocktaildialog.h
    src/cocktaildelegate.cpp
    src/cocktaildelegate.h
    src/cocktailshare.cpp
    src/cocktailshare.h
    src/digitfilter.cpp
    src/digitfilter.h
    src/hotkeyfilter.cpp
    src/hotkeyfilter.h
    src/logger.cpp
    src/logger.h
    src/notificationwidget.cpp
    src/notificationwidget.h
    src/platformservices.cpp
    src/platformservices.h
    src/shareprotocol.cpp
    src/shareprotocol.h
    src/spinnerwidget.cpp
    src/spinnerwidget.h
    src/strengthchartwidget.cpp
    src/strengthchartwidget.h
    src/weatherclient.cpp
    src/weatherclient.h
    src/weatherdata.cpp
    src/weatherdata.h
    models/cocktailimportworker.cpp
    models/cocktailimportworker.h
    models/cocktailio.cpp
    models/cocktailio.h
    models/cocktailmodel.cpp
    models/cocktailmodel.h
    models/cocktailrepository.cpp
    models/cocktailrepository.h
)

target_include_directories(cocktail-collection PRIVATE
    ${CMAKE_CURRENT_SOURCE_DIR}
)

target_link_libraries(cocktail-collection PRIVATE
    Qt6::Core
    Qt6::Gui
    Qt6::Widgets
    Qt6::Sql
    Qt6::Network
)

target_compile_definitions(cocktail-collection PRIVATE QT_MESSAGELOGCONTEXT)

set_target_properties(cocktail-collection PROPERTIES
    WIN32_EXECUTABLE TRUE
    MACOSX_BUNDLE TRUE
)

install(TARGETS cocktail-collection
    BUNDLE DESTINATION .
    RUNTIME DESTINATION bin
)

# Qt 6.5+ использует OUTPUT_SCRIPT, Qt 6.4 и раньше — FILENAME_VARIABLE.
if(Qt6_VERSION VERSION_LESS 6.5)
    qt_generate_deploy_app_script(
        TARGET cocktail-collection
        FILENAME_VARIABLE deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
    )
else()
    qt_generate_deploy_app_script(
        TARGET cocktail-collection
        OUTPUT_SCRIPT deploy_script
        NO_UNSUPPORTED_PLATFORM_ERROR
    )
endif()
install(SCRIPT ${deploy_script})
