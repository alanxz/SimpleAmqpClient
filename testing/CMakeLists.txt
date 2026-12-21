add_executable(test_api
    connected_test.h
    test_connect.cpp
    test_channels.cpp
    test_exchange.cpp
    test_queue.cpp
    test_publish.cpp
    test_get.cpp
    test_consume.cpp
    test_message.cpp
    test_table.cpp
    test_ack.cpp
    test_nack.cpp
    )
find_package(Threads REQUIRED)
target_link_libraries(
  test_api
  PRIVATE
    SimpleAmqpClient::SimpleAmqpClient
    GTest::gtest
    GTest::gtest_main
    Threads::Threads
    $<$<PLATFORM_ID:Windows>:ws2_32>
)

if (WIN32)
  add_custom_command(TARGET test_api POST_BUILD
    COMMAND ${CMAKE_COMMAND} -E
      $<IF:$<BOOL:$<TARGET_RUNTIME_DLLS:test_api>>,copy_if_different,true>
      $<TARGET_RUNTIME_DLLS:test_api>
      $<$<BOOL:$<TARGET_RUNTIME_DLLS:test_api>>:$<TARGET_FILE_DIR:test_api>>
    COMMAND_EXPAND_LISTS
  )
endif ()

include(GoogleTest)
gtest_discover_tests(test_api DISCOVERY_MODE PRE_TEST)
