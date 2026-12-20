# Most widely used distributions have cmake 3.5 or greater available as of March
# 2019.  A notable exception is RHEL-7 (CentOS7).  You can install a current
# version of CMake by first installing Extra Packages for Enterprise Linux
# (https://fedoraproject.org/wiki/EPEL#Extra_Packages_for_Enterprise_Linux_.28EPEL.29)
# and then issuing `yum install cmake3` on the command line.
cmake_minimum_required(VERSION 3.5)

project(SimpleAmqpClient LANGUAGES CXX)

if(NOT DEFINED CMAKE_CXX_STANDARD)
  set(CMAKE_CXX_STANDARD 98)
endif()
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)

# Follow all steps below in order to calculate new ABI version when updating the library
# NOTE: THIS IS UNRELATED to the actual project version
#
# 1. If the library source code has changed at all since the last update, then increment revision
# 2. If any interfaces have been added, removed, or changed since the last update, increment
#    current and set revision to 0.
# 3. If any interfaces have been added since the last public release, then increment age.
# 4. If any interfaces have been removed since the last public release, then set age to 0.

set(SAC_SOVERSION_CURRENT   7)
set(SAC_SOVERSION_REVISION  1)
set(SAC_SOVERSION_AGE       0)

math(EXPR SAC_SOVERSION_MAJOR "${SAC_SOVERSION_CURRENT} - ${SAC_SOVERSION_AGE}")
math(EXPR SAC_SOVERSION_MINOR "${SAC_SOVERSION_AGE}")
math(EXPR SAC_SOVERSION_PATCH "${SAC_SOVERSION_REVISION}")

set(SAC_VERSION ${SAC_SOVERSION_MAJOR}.${SAC_SOVERSION_MINOR}.${SAC_SOVERSION_PATCH})
set(SAC_SOVERSION ${SAC_SOVERSION_MAJOR})

file(STRINGS src/SimpleAmqpClient/Version.h _API_VERSION_MAJOR REGEX "^#define SIMPLEAMQPCLIENT_VERSION_MAJOR [0-9]+$")
file(STRINGS src/SimpleAmqpClient/Version.h _API_VERSION_MINOR REGEX "^#define SIMPLEAMQPCLIENT_VERSION_MINOR [0-9]+$")
file(STRINGS src/SimpleAmqpClient/Version.h _API_VERSION_PATCH REGEX "^#define SIMPLEAMQPCLIENT_VERSION_PATCH [0-9]+$")

string(REGEX MATCH "[0-9]+" _API_VERSION_MAJOR ${_API_VERSION_MAJOR})
string(REGEX MATCH "[0-9]+" _API_VERSION_MINOR ${_API_VERSION_MINOR})
string(REGEX MATCH "[0-9]+" _API_VERSION_PATCH ${_API_VERSION_PATCH})

set(SAC_APIVERSION ${_API_VERSION_MAJOR}.${_API_VERSION_MINOR}.${_API_VERSION_PATCH})

option(BUILD_SHARED_LIBS "Build SimpleAmqpClient as a shared library" ON)

# Force the use of static boost library for static libraries
include(CMakeDependentOption)

cmake_dependent_option(
    Boost_Dynamic_Linking_ENABLED
    "Enable boost dynamic linking"
    ON
    "BUILD_SHARED_LIBS"
    OFF
    )

if(Boost_Dynamic_Linking_ENABLED)
  set(Boost_USE_STATIC_LIBS OFF)
else()
  set(Boost_USE_STATIC_LIBS ON)
endif()
set(Boost_USE_STATIC_RUNTIME OFF)

find_package(Boost 1.47.0 COMPONENTS chrono REQUIRED)
if(Boost_VERSION VERSION_LESS 1.89)
  find_package(Boost 1.47.0 COMPONENTS chrono system REQUIRED)
endif()
include_directories(SYSTEM ${Boost_INCLUDE_DIRS})
link_directories(${Boost_LIBRARY_DIRS})

# Try using the CMake config modules first
find_package(rabbitmq-c CONFIG QUIET)
if (rabbitmq-c_FOUND)
    if (BUILD_SHARED_LIBS AND TARGET rabbitmq::rabbitmq)
        set(Rabbitmqc_LIBRARY rabbitmq::rabbitmq)
    elseif (NOT BUILD_SHARED_LIBS AND TARGET rabbitmq::rabbitmq-static)
        set(Rabbitmqc_LIBRARY rabbitmq::rabbitmq-static)
    elseif (TARGET rabbitmq::rabbitmq)
        set(Rabbitmqc_LIBRARY rabbitmq::rabbitmq)
    elseif (TARGET rabbitmq::rabbitmq-static)
        set(Rabbitmqc_LIBRARY rabbitmq::rabbitmq-static)
    endif()

    if (DEFINED RMQ_USES_OPENSSL)
        set(Rabbitmqc_SSL_ENABLED "${RMQ_USES_OPENSSL}")
    else()
        get_target_property(_rmqc_inc_dirs ${Rabbitmqc_LIBRARY} INTERFACE_INCLUDE_DIRECTORIES)
        if (_rmqc_inc_dirs)
            find_file(_Rabbitmqc_SSL_HEADER
                NAMES amqp_ssl_socket.h rabbitmq-c/ssl_socket.h
                PATHS ${_rmqc_inc_dirs}
                NO_DEFAULT_PATH
            )
        else()
            find_file(_Rabbitmqc_SSL_HEADER
                NAMES amqp_ssl_socket.h rabbitmq-c/ssl_socket.h
            )
        endif()
        if (_Rabbitmqc_SSL_HEADER)
            set(Rabbitmqc_SSL_ENABLED ON)
        else()
            set(Rabbitmqc_SSL_ENABLED OFF)
        endif()
        mark_as_advanced(_Rabbitmqc_SSL_HEADER)
        unset(_rmqc_inc_dirs)
    endif()
else()
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/Modules")
    find_package(Rabbitmqc REQUIRED)
    INCLUDE_DIRECTORIES(SYSTEM ${Rabbitmqc_INCLUDE_DIRS})
endif()

option(ENABLE_SSL_SUPPORT "Enable SSL support." ${Rabbitmqc_SSL_ENABLED})

if (ENABLE_SSL_SUPPORT)
  add_definitions(-DSAC_SSL_SUPPORT_ENABLED)
endif()

if (CMAKE_GENERATOR MATCHES ".*(Make|Ninja).*"
    AND NOT CMAKE_BUILD_TYPE)
  set(CMAKE_BUILD_TYPE "Release" CACHE STRING "Choose the type of build, options are: Debug Release RelWithDebInfo MinSizeRel" FORCE)
  message(STATUS "CMAKE_BUILD_TYPE not specified. Using ${CMAKE_BUILD_TYPE} build")
endif ()

if (CMAKE_CXX_FLAGS STREQUAL ""
    AND NOT DEFINED SAC_CXX_FLAGS_SET)
  if (CMAKE_COMPILER_IS_GNUCXX
      OR CMAKE_CXX_COMPILER_ID STREQUAL "Clang")
    SET(CMAKE_CXX_FLAGS "-Wall -Wextra" CACHE STRING "Flags used by the compiler during all build types." FORCE)
  endif ()
  set(SAC_CXX_FLAGS_SET TRUE CACHE INTERNAL "Have the SAC default compiler flags been set?")
endif ()

include_directories(BEFORE src
    ${CMAKE_CURRENT_BINARY_DIR})

if (WIN32)
    set(SOCKET_LIBRARY ws2_32)
endif ()

set(SAC_LIB_SRCS
    src/SimpleAmqpClient/SimpleAmqpClient.h

    src/SimpleAmqpClient/AmqpException.h
    src/AmqpException.cpp

    src/SimpleAmqpClient/Bytes.h

    src/SimpleAmqpClient/Channel.h
    src/Channel.cpp

    src/SimpleAmqpClient/ChannelImpl.h
    src/ChannelImpl.cpp

    src/SimpleAmqpClient/BasicMessage.h
    src/BasicMessage.cpp

    src/SimpleAmqpClient/Util.h

    src/SimpleAmqpClient/AmqpLibraryException.h
    src/AmqpLibraryException.cpp

    src/SimpleAmqpClient/AmqpResponseLibraryException.h
    src/AmqpResponseLibraryException.cpp

    src/SimpleAmqpClient/BadUriException.h
    src/SimpleAmqpClient/ConnectionClosedException.h
    src/SimpleAmqpClient/ConsumerTagNotFoundException.h
    src/SimpleAmqpClient/MessageRejectedException.h

    src/SimpleAmqpClient/Envelope.h
    src/Envelope.cpp

    src/SimpleAmqpClient/MessageReturnedException.h
    src/MessageReturnedException.cpp

    src/SimpleAmqpClient/Table.h
    src/Table.cpp

    src/SimpleAmqpClient/TableImpl.h
    src/TableImpl.cpp
    )


add_library(SimpleAmqpClient ${SAC_LIB_SRCS})
target_link_libraries(SimpleAmqpClient ${Rabbitmqc_LIBRARY} ${SOCKET_LIBRARY} ${Boost_LIBRARIES} $<$<BOOL:${Boost_Dynamic_Linking_ENABLED}>:Boost::dynamic_linking>)

if (WIN32)
    if (NOT BUILD_SHARED_LIBS)
        target_compile_definitions(SimpleAmqpClient PUBLIC SimpleAmqpClient_STATIC)
    endif ()

    set_target_properties(SimpleAmqpClient PROPERTIES VERSION ${SAC_VERSION} OUTPUT_NAME SimpleAmqpClient.${SAC_SOVERSION})
else ()
    set_target_properties(SimpleAmqpClient PROPERTIES VERSION ${SAC_VERSION} SOVERSION ${SAC_SOVERSION})
endif ()

# Some smoke tests:

option(ENABLE_TESTING "Enable smoke tests" OFF)

if (ENABLE_TESTING)
    enable_testing()

    set(BUILD_GTEST ON CACHE BOOL "" FORCE)
    set(BUILD_GMOCK OFF CACHE BOOL "" FORCE)
    set(INSTALL_GTEST OFF CACHE BOOL "" FORCE)

    # Build bundled googletest statically without shadowing BUILD_SHARED_LIBS
    # for the rest of the file (e.g. pkg-config generation).
    set(_sac_saved_build_shared_libs "${BUILD_SHARED_LIBS}")
    set(BUILD_SHARED_LIBS OFF)

    mark_as_advanced(BUILD_GMOCK)
    mark_as_advanced(BUILD_GTEST)
    mark_as_advanced(INSTALL_GTEST)
    mark_as_advanced(gmock_build_tests)
    mark_as_advanced(gtest_build_samples)
    mark_as_advanced(gtest_build_tests)
    mark_as_advanced(gtest_disable_pthreads)
    mark_as_advanced(gtest_force_shared_crt)
    mark_as_advanced(gtest_hide_internal_symbols)

    # The bundled googletest declares cmake_minimum_required(VERSION 2.8.8),
    # which CMake >= 4.0 rejects. Let it configure with 3.5-era policies.
    if (NOT DEFINED CMAKE_POLICY_VERSION_MINIMUM)
        set(CMAKE_POLICY_VERSION_MINIMUM 3.5)
        add_subdirectory(third-party/googletest)
        unset(CMAKE_POLICY_VERSION_MINIMUM)
    else ()
        add_subdirectory(third-party/googletest)
    endif ()
    set(BUILD_SHARED_LIBS "${_sac_saved_build_shared_libs}")
    unset(_sac_saved_build_shared_libs)
    add_subdirectory(testing)
endif (ENABLE_TESTING)


# Documentation generation
find_package(Doxygen COMPONENTS dot)
option(BUILD_API_DOCS "Build Doxygen API docs" ${DOXYGEN_FOUND})

if (BUILD_API_DOCS)
  if (NOT DOXYGEN_FOUND)
    message(FATAL_ERROR "Doxygen is required to build the API documentation")
  endif ()
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in ${CMAKE_CURRENT_BINARY_DIR}/docs/Doxyfile @ONLY)

  add_custom_target(docs ALL
    COMMAND ${DOXYGEN_EXECUTABLE}
    VERBATIM
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs
    DEPENDS SimpleAmqpClient
    COMMENT "Generating API documentation"
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in
    )
endif ()

include(GNUInstallDirs)

install(TARGETS SimpleAmqpClient
    RUNTIME DESTINATION ${CMAKE_INSTALL_BINDIR}
    ARCHIVE DESTINATION ${CMAKE_INSTALL_LIBDIR}
    LIBRARY DESTINATION ${CMAKE_INSTALL_LIBDIR}
    )

install(FILES
    src/SimpleAmqpClient/AmqpException.h
    src/SimpleAmqpClient/AmqpLibraryException.h
    src/SimpleAmqpClient/AmqpResponseLibraryException.h
    src/SimpleAmqpClient/BadUriException.h
    src/SimpleAmqpClient/BasicMessage.h
    src/SimpleAmqpClient/Channel.h
    src/SimpleAmqpClient/ConnectionClosedException.h
    src/SimpleAmqpClient/ConsumerCancelledException.h
    src/SimpleAmqpClient/ConsumerTagNotFoundException.h
    src/SimpleAmqpClient/Envelope.h
    src/SimpleAmqpClient/MessageReturnedException.h
    src/SimpleAmqpClient/MessageRejectedException.h
    src/SimpleAmqpClient/SimpleAmqpClient.h
    src/SimpleAmqpClient/Table.h
    src/SimpleAmqpClient/Util.h
    src/SimpleAmqpClient/Version.h
    DESTINATION ${CMAKE_INSTALL_INCLUDEDIR}/SimpleAmqpClient
    )

set(prefix "${CMAKE_INSTALL_PREFIX}")
set(exec_prefix "\${prefix}")
if (IS_ABSOLUTE "${CMAKE_INSTALL_LIBDIR}")
    set(libdir "${CMAKE_INSTALL_LIBDIR}")
else ()
    set(libdir "\${prefix}/${CMAKE_INSTALL_LIBDIR}")
endif ()
if (IS_ABSOLUTE "${CMAKE_INSTALL_INCLUDEDIR}")
    set(includedir "${CMAKE_INSTALL_INCLUDEDIR}")
else ()
    set(includedir "\${prefix}/${CMAKE_INSTALL_INCLUDEDIR}")
endif ()
if(WIN32)
    get_target_property(SIMPLEAMQPCLIENT_LIB SimpleAmqpClient OUTPUT_NAME)
else(WIN32)
    set(SIMPLEAMQPCLIENT_LIB SimpleAmqpClient)
endif(WIN32)

# Propagate package dependencies
set(requires_public "")
set(requires_private "")
if (BUILD_SHARED_LIBS)
    set(requires_private "librabbitmq")
else (BUILD_SHARED_LIBS)
    set(requires_public "librabbitmq")
endif (BUILD_SHARED_LIBS)

# Propagate interface compile definitions
set(SIMPLEAMQPCLIENT_DEFINITIONS "")
get_target_property(propagated_definitions SimpleAmqpClient INTERFACE_COMPILE_DEFINITIONS)
if (propagated_definitions)
    foreach(_def ${propagated_definitions})
        set(SIMPLEAMQPCLIENT_DEFINITIONS "${SIMPLEAMQPCLIENT_DEFINITIONS} -D${_def}")
    endforeach()
endif(propagated_definitions)
string(STRIP "${SIMPLEAMQPCLIENT_DEFINITIONS}" SIMPLEAMQPCLIENT_DEFINITIONS)

# Propagate library dependencies
set(libs_private "")
set(libs_public "")
set(extra_static_libs "")

if (BUILD_SHARED_LIBS)
    set(populate_libs "libs_private")
else (BUILD_SHARED_LIBS)
    set(populate_libs "libs_public")
    set(extra_static_libs "${SOCKET_LIBRARY}")
endif (BUILD_SHARED_LIBS)

set(_LASTLIBPATH "")
foreach(_lib ${Boost_LIBRARIES} ${extra_static_libs})

    # Check if Boost provided actual library paths or imported targets
    if(TARGET "${_lib}")
        get_target_property(_lib_type "${_lib}" TYPE)
        if(_lib_type STREQUAL "INTERFACE_LIBRARY")
            continue()
        endif()
        get_target_property(_lib_loc "${_lib}" IMPORTED_LOCATION)
        if(NOT _lib_loc)
            set(_lib_candidates RELEASE RELWITHDEBINFO MINSIZEREL DEBUG)
            get_target_property(_lib_configs "${_lib}" IMPORTED_CONFIGURATIONS)
            if(_lib_configs)
                list(APPEND _lib_candidates ${_lib_configs})
            endif()
            foreach(_cfg IN LISTS _lib_candidates)
                string(TOUPPER "${_cfg}" _cfg_upper)
                get_target_property(_lib_loc "${_lib}" "IMPORTED_LOCATION_${_cfg_upper}")
                if(_lib_loc)
                    break()
                endif()
            endforeach()
        endif()
        if(NOT _lib_loc)
            continue()
        endif()
        set(_lib "${_lib_loc}")
    endif()

    get_filename_component(_LIBPATH "${_lib}" DIRECTORY)
    if (NOT "${_LIBPATH}" STREQUAL "${_LASTLIBPATH}" AND NOT "${_LIBPATH}" STREQUAL "")
        set(${populate_libs} "${${populate_libs}} -L\"${_LIBPATH}\"")
        set(_LASTLIBPATH "${_LIBPATH}")
    endif()

    get_filename_component(_LIBNAME "${_lib}" NAME_WE)
    if (NOT _LIBNAME STREQUAL "debug" AND NOT _LIBNAME STREQUAL "optimized")
        if (NOT WIN32)
            string(REGEX REPLACE "^lib" "" _LIBNAME "${_LIBNAME}")
        endif()
        set(_LIBNAME "-l${_LIBNAME}")
        set(${populate_libs} "${${populate_libs}} ${_LIBNAME}")
    endif()
endforeach()
string(STRIP "${libs_public}" libs_public)
string(STRIP "${libs_private}" libs_private)

configure_file(libSimpleAmqpClient.pc.in ${CMAKE_CURRENT_BINARY_DIR}/libSimpleAmqpClient.pc @ONLY)

install(FILES
    ${CMAKE_CURRENT_BINARY_DIR}/libSimpleAmqpClient.pc
    DESTINATION ${CMAKE_INSTALL_LIBDIR}/pkgconfig
    )
