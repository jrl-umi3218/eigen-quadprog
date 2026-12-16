jrl_find_package(Boost REQUIRED COMPONENTS unit_test_framework)

add_executable(QPTest QPTest.cpp)
target_link_libraries(QPTest PRIVATE Boost::unit_test_framework ${PROJECT_NAME})
if(NOT APPLE)
  add_test(NAME QPTestUnit COMMAND $<TARGET_FILE:QPTest>)
endif()
