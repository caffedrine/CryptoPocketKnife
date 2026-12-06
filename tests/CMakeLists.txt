cmake_minimum_required(VERSION 3.16)

# Common test setup
include(${BASE_LIBS_DIR}/cmake/CMakeUtils.cmake)
qbase_setup_tests()

# The tests link the code of the application (all of it but main()), as the executable does
qbase_add_test(test_${PROJECT_NAME}_WorkspaceState LIBRARY ${APP_CODE_TARGET} TIMEOUT 60)

message(STATUS "${PROJECT_NAME} tests configured")
