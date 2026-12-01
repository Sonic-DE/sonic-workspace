include_directories(${CMAKE_CURRENT_BINARY_DIR}/.. ${CMAKE_CURRENT_SOURCE_DIR}/..)

add_executable(sonicshellmigrationtest legacyshellmigrationtest.cpp)
target_link_libraries(sonicshellmigrationtest PRIVATE sonicshellmigration Qt::Test)
add_test(NAME sonicshellmigrationtest COMMAND sonicshellmigrationtest)

add_executable(sonicshellretiredrunnerstest retiredrunnerstest.cpp ../retiredrunners.cpp)
target_include_directories(sonicshellretiredrunnerstest PRIVATE ..)
target_link_libraries(sonicshellretiredrunnerstest PRIVATE KF6::ConfigCore Qt::Test)
add_test(NAME sonicshellretiredrunnerstest COMMAND sonicshellretiredrunnerstest)
