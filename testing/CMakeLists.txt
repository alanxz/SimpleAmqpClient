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
target_link_libraries(test_api PRIVATE SimpleAmqpClient::SimpleAmqpClient GTest::gtest GTest::gtest_main)

include(GoogleTest)
gtest_discover_tests(test_api DISCOVERY_MODE PRE_TEST)
