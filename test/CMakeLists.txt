cmake_minimum_required(VERSION 3.5)
project(WatchTime_test CXX)

# 包含控制器源码，确保路由注册
add_executable(${PROJECT_NAME}
    test_main.cc
    ../controllers/WatchController.cc
)

target_include_directories(${PROJECT_NAME} PRIVATE ..)
target_link_libraries(${PROJECT_NAME} PRIVATE Drogon::Drogon)

ParseAndAddDrogonTests(${PROJECT_NAME})
