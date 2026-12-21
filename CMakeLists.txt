cmake_minimum_required(VERSION 3.25...4.0)

project(SimpleAmqpClient
  VERSION 2.6.0
  DESCRIPTION "C++ wrapper around the rabbitmq-c AMQP client library"
  HOMEPAGE_URL "https://github.com/alanxz/SimpleAmqpClient"
  LANGUAGES CXX
)

include(GNUInstallDirs)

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

set(_sac_version_header "${CMAKE_CURRENT_BINARY_DIR}/include/SimpleAmqpClient/Version.h")
configure_file(
  "${CMAKE_CURRENT_SOURCE_DIR}/cmake/Version.h.in"
  "${_sac_version_header}"
  @ONLY
)

option(BUILD_SHARED_LIBS "Build SimpleAmqpClient as a shared library" ON)

find_package(Boost 1.47.0 REQUIRED COMPONENTS chrono)
set(_sac_boost_private_libs Boost::chrono)
if (Boost_VERSION VERSION_LESS 1.69)
  find_package(Boost 1.47.0 REQUIRED COMPONENTS system)
  list(APPEND _sac_boost_private_libs Boost::system)
endif ()

# Try using the CMake config modules first
set(_sac_rabbitmq_from_config OFF)
find_package(rabbitmq-c CONFIG QUIET)
if (rabbitmq-c_FOUND)
    set(_sac_rabbitmq_from_config ON)
    if (BUILD_SHARED_LIBS AND TARGET rabbitmq::rabbitmq)
        set(_sac_rabbitmq_target rabbitmq::rabbitmq)
    elseif (NOT BUILD_SHARED_LIBS AND TARGET rabbitmq::rabbitmq-static)
        set(_sac_rabbitmq_target rabbitmq::rabbitmq-static)
    elseif (TARGET rabbitmq::rabbitmq)
        set(_sac_rabbitmq_target rabbitmq::rabbitmq)
    elseif (TARGET rabbitmq::rabbitmq-static)
        set(_sac_rabbitmq_target rabbitmq::rabbitmq-static)
    else()
        message(FATAL_ERROR "Found rabbitmq-c package in CONFIG mode, but neither rabbitmq::rabbitmq nor rabbitmq::rabbitmq-static target is defined.")
    endif()

    block(PROPAGATE Rabbitmqc_SSL_ENABLED)
      if (DEFINED RMQ_USES_OPENSSL)
        if (RMQ_USES_OPENSSL)
          set(Rabbitmqc_SSL_ENABLED ON)
        else ()
          set(Rabbitmqc_SSL_ENABLED OFF)
        endif ()
      else ()
        set(Rabbitmqc_SSL_ENABLED OFF)
        get_target_property(_rmqc_imported "${_sac_rabbitmq_target}" IMPORTED)
        if (NOT _rmqc_imported)
          get_target_property(_rmqc_link_libs "${_sac_rabbitmq_target}" LINK_LIBRARIES)
          get_target_property(_rmqc_iface_link_libs "${_sac_rabbitmq_target}" INTERFACE_LINK_LIBRARIES)
          get_target_property(_rmqc_srcs "${_sac_rabbitmq_target}" SOURCES)
          if ((_rmqc_link_libs AND _rmqc_link_libs MATCHES "(^|;)(\\$<LINK_ONLY:)?OpenSSL::SSL(>)?(;|$)")
              OR (_rmqc_iface_link_libs AND _rmqc_iface_link_libs MATCHES "(^|;)(\\$<LINK_ONLY:)?OpenSSL::SSL(>)?(;|$)")
              OR (_rmqc_srcs AND _rmqc_srcs MATCHES "amqp_openssl"))
            set(Rabbitmqc_SSL_ENABLED ON)
          endif ()
        else ()
          get_target_property(_rmqc_inc_dirs "${_sac_rabbitmq_target}" INTERFACE_INCLUDE_DIRECTORIES)
          if (_rmqc_inc_dirs)
            foreach(_rmqc_dir IN LISTS _rmqc_inc_dirs)
              if (_rmqc_dir MATCHES "^\\$<")
                continue()
              endif ()
              if (EXISTS "${_rmqc_dir}/amqp_ssl_socket.h")
                set(Rabbitmqc_SSL_ENABLED ON)
                break()
              endif ()
            endforeach ()
          else ()
            set(_rmqc_checked_prefix OFF)
            if (PACKAGE_PREFIX_DIR AND rabbitmq-c_DIR)
              string(FIND "${rabbitmq-c_DIR}" "${PACKAGE_PREFIX_DIR}/" _rmqc_prefix_pos)
              if (_rmqc_prefix_pos EQUAL 0 AND EXISTS "${PACKAGE_PREFIX_DIR}/include/amqp.h")
                set(_rmqc_checked_prefix ON)
                if (EXISTS "${PACKAGE_PREFIX_DIR}/include/amqp_ssl_socket.h")
                  set(Rabbitmqc_SSL_ENABLED ON)
                endif ()
              endif ()
            endif ()
            if (NOT _rmqc_checked_prefix)
              find_file(_rmqc_ssl_header NAMES amqp_ssl_socket.h NO_CACHE)
              if (_rmqc_ssl_header)
                set(Rabbitmqc_SSL_ENABLED ON)
              endif ()
            endif ()
          endif ()
        endif ()
      endif ()
    endblock()
else()
    if (DEFINED CMAKE_MODULE_PATH)
        set(_sac_saved_module_path "${CMAKE_MODULE_PATH}")
        set(_sac_had_module_path ON)
    else()
        set(_sac_had_module_path OFF)
    endif()
    list(APPEND CMAKE_MODULE_PATH "${CMAKE_CURRENT_SOURCE_DIR}/cmake")
    find_package(Rabbitmqc REQUIRED)
    if (_sac_had_module_path)
        set(CMAKE_MODULE_PATH "${_sac_saved_module_path}")
        unset(_sac_saved_module_path)
    else()
        unset(CMAKE_MODULE_PATH)
    endif()
    unset(_sac_had_module_path)
    set(_sac_rabbitmq_target rabbitmq::rabbitmq)
endif()

option(ENABLE_SSL_SUPPORT "Enable SSL support." ${Rabbitmqc_SSL_ENABLED})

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
    src/SimpleAmqpClient/ConsumerCancelledException.h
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

    ${_sac_version_header}
    )


add_library(SimpleAmqpClient)
add_library(SimpleAmqpClient::SimpleAmqpClient ALIAS SimpleAmqpClient)

target_sources(SimpleAmqpClient PRIVATE ${SAC_LIB_SRCS})

target_compile_features(SimpleAmqpClient PUBLIC cxx_std_11)

target_include_directories(SimpleAmqpClient
  PUBLIC
    $<BUILD_INTERFACE:${CMAKE_CURRENT_SOURCE_DIR}/src>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_BINARY_DIR}/include>
    $<INSTALL_INTERFACE:${CMAKE_INSTALL_INCLUDEDIR}>
)

target_compile_definitions(SimpleAmqpClient
  PRIVATE
    $<$<BOOL:${ENABLE_SSL_SUPPORT}>:SAC_SSL_SUPPORT_ENABLED>
)

if (NOT BUILD_SHARED_LIBS)
  target_compile_definitions(SimpleAmqpClient PUBLIC SimpleAmqpClient_STATIC)
endif ()

if (WIN32 AND TARGET Boost::disable_autolinking)
  target_compile_definitions(SimpleAmqpClient PRIVATE BOOST_ALL_NO_LIB)
endif ()

target_link_libraries(SimpleAmqpClient
  PUBLIC
    Boost::headers
  PRIVATE
    ${_sac_rabbitmq_target}
    ${_sac_boost_private_libs}
    $<$<PLATFORM_ID:Windows>:ws2_32>
)

set_target_properties(SimpleAmqpClient PROPERTIES
  EXPORT_NAME SimpleAmqpClient
  CXX_EXTENSIONS OFF
  VERSION ${SAC_VERSION}
  SOVERSION ${SAC_SOVERSION}
)

if (WIN32)
  if (MSVC AND NOT BUILD_SHARED_LIBS)
    set_target_properties(SimpleAmqpClient PROPERTIES
      OUTPUT_NAME "libSimpleAmqpClient.${SAC_SOVERSION}"
    )
  else ()
    set_target_properties(SimpleAmqpClient PROPERTIES
      OUTPUT_NAME "SimpleAmqpClient.${SAC_SOVERSION}"
    )
  endif ()
endif ()

if (BUILD_SHARED_LIBS)
  set_target_properties(SimpleAmqpClient PROPERTIES
    CXX_VISIBILITY_PRESET hidden
    VISIBILITY_INLINES_HIDDEN ON
  )
endif ()

include(GenerateExportHeader)
set(_sac_export_header "${CMAKE_CURRENT_BINARY_DIR}/include/SimpleAmqpClient/Export.h")
generate_export_header(SimpleAmqpClient
  BASE_NAME SIMPLEAMQPCLIENT
  EXPORT_FILE_NAME "${_sac_export_header}"
  STATIC_DEFINE SimpleAmqpClient_STATIC
)
target_sources(SimpleAmqpClient PRIVATE "${_sac_export_header}")

# Some smoke tests:

option(ENABLE_TESTING "Enable smoke tests" OFF)

if (ENABLE_TESTING)
  enable_testing()
  find_package(GTest REQUIRED)
  add_subdirectory(testing)
endif ()


# Documentation generation
option(BUILD_API_DOCS "Build Doxygen API docs" OFF)

if (BUILD_API_DOCS)
  find_package(Doxygen REQUIRED COMPONENTS dot)
  configure_file(${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in ${CMAKE_CURRENT_BINARY_DIR}/docs/Doxyfile @ONLY)

  add_custom_target(docs
    COMMAND ${DOXYGEN_EXECUTABLE}
    VERBATIM
    WORKING_DIRECTORY ${CMAKE_CURRENT_BINARY_DIR}/docs
    COMMENT "Generating API documentation"
    SOURCES ${CMAKE_CURRENT_SOURCE_DIR}/Doxyfile.in
    )
endif ()

option(
  SIMPLEAMQPCLIENT_INSTALL
  "Generate install rules for SimpleAmqpClient"
  "${PROJECT_IS_TOP_LEVEL}"
)

if (SIMPLEAMQPCLIENT_INSTALL AND NOT CMAKE_SKIP_INSTALL_RULES)
  set(SIMPLEAMQPCLIENT_INSTALL_CMAKEDIR
    "${CMAKE_INSTALL_LIBDIR}/cmake/SimpleAmqpClient"
    CACHE STRING "Install directory for SimpleAmqpClient CMake package files"
  )
  mark_as_advanced(SIMPLEAMQPCLIENT_INSTALL_CMAKEDIR)

  install(TARGETS SimpleAmqpClient
    EXPORT SimpleAmqpClientTargets
    RUNTIME
      DESTINATION "${CMAKE_INSTALL_BINDIR}"
      COMPONENT SimpleAmqpClient_Runtime
    LIBRARY
      DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      COMPONENT SimpleAmqpClient_Runtime
      NAMELINK_COMPONENT SimpleAmqpClient_Development
    ARCHIVE
      DESTINATION "${CMAKE_INSTALL_LIBDIR}"
      COMPONENT SimpleAmqpClient_Development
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
    ${_sac_export_header}
    ${_sac_version_header}
    DESTINATION "${CMAKE_INSTALL_INCLUDEDIR}/SimpleAmqpClient"
    COMPONENT SimpleAmqpClient_Development
  )

  install(EXPORT SimpleAmqpClientTargets
    FILE SimpleAmqpClientTargets.cmake
    NAMESPACE SimpleAmqpClient::
    DESTINATION "${SIMPLEAMQPCLIENT_INSTALL_CMAKEDIR}"
    COMPONENT SimpleAmqpClient_Development
  )

  include(CMakePackageConfigHelpers)

  set(_SAC_STATIC_BUILD OFF)
  get_target_property(_sac_target_type SimpleAmqpClient TYPE)
  if (_sac_target_type STREQUAL "STATIC_LIBRARY")
    set(_SAC_STATIC_BUILD ON)
  endif ()

  set(_SAC_NEEDS_BOOST_SYSTEM OFF)
  if (Boost_VERSION VERSION_LESS 1.69)
    set(_SAC_NEEDS_BOOST_SYSTEM ON)
  endif ()

  set(_SAC_SSL_ENABLED OFF)
  if (ENABLE_SSL_SUPPORT)
    set(_SAC_SSL_ENABLED ON)
  endif ()

  configure_package_config_file(
    "${CMAKE_CURRENT_SOURCE_DIR}/cmake/SimpleAmqpClientConfig.cmake.in"
    "${CMAKE_CURRENT_BINARY_DIR}/SimpleAmqpClientConfig.cmake"
    INSTALL_DESTINATION "${SIMPLEAMQPCLIENT_INSTALL_CMAKEDIR}"
  )

  write_basic_package_version_file(
    "${CMAKE_CURRENT_BINARY_DIR}/SimpleAmqpClientConfigVersion.cmake"
    VERSION "${PROJECT_VERSION}"
    COMPATIBILITY SameMajorVersion
  )

  install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/SimpleAmqpClientConfig.cmake"
    "${CMAKE_CURRENT_BINARY_DIR}/SimpleAmqpClientConfigVersion.cmake"
    DESTINATION "${SIMPLEAMQPCLIENT_INSTALL_CMAKEDIR}"
    COMPONENT SimpleAmqpClient_Development
  )

  if (_SAC_STATIC_BUILD AND NOT _sac_rabbitmq_from_config)
    install(FILES
      "${CMAKE_CURRENT_SOURCE_DIR}/cmake/FindRabbitmqc.cmake"
      DESTINATION "${SIMPLEAMQPCLIENT_INSTALL_CMAKEDIR}"
      COMPONENT SimpleAmqpClient_Development
    )
  endif ()

  block()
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
    if (WIN32)
      get_target_property(SIMPLEAMQPCLIENT_LIB SimpleAmqpClient OUTPUT_NAME)
    else ()
      set(SIMPLEAMQPCLIENT_LIB SimpleAmqpClient)
    endif ()

    # Propagate package dependencies
    set(requires_public "")
    set(requires_private "")
    if (_SAC_STATIC_BUILD)
      set(requires_public "librabbitmq")
    else ()
      set(requires_private "librabbitmq")
    endif ()

    # Propagate non-implicit Boost include dirs and interface compile definitions
    set(_skip_inc_dirs "")
    foreach(_d IN LISTS CMAKE_CXX_IMPLICIT_INCLUDE_DIRECTORIES)
      if (_d)
        get_filename_component(_norm "${_d}" ABSOLUTE)
        list(APPEND _skip_inc_dirs "${_norm}")
      endif ()
    endforeach ()
    if (CMAKE_INSTALL_FULL_INCLUDEDIR)
      get_filename_component(_norm "${CMAKE_INSTALL_FULL_INCLUDEDIR}" ABSOLUTE)
      list(APPEND _skip_inc_dirs "${_norm}")
    endif ()

    set(SIMPLEAMQPCLIENT_CFLAGS "")
    get_target_property(_boost_inc_dirs Boost::headers INTERFACE_INCLUDE_DIRECTORIES)
    if (_boost_inc_dirs)
      foreach(_inc IN LISTS _boost_inc_dirs)
        if (NOT _inc OR _inc MATCHES "^\\$<")
          continue()
        endif ()
        get_filename_component(_inc_norm "${_inc}" ABSOLUTE)
        if (NOT _inc_norm IN_LIST _skip_inc_dirs)
          if (_inc MATCHES "[ \t]")
            string(APPEND SIMPLEAMQPCLIENT_CFLAGS " -I\"${_inc}\"")
          else ()
            string(APPEND SIMPLEAMQPCLIENT_CFLAGS " -I${_inc}")
          endif ()
          list(APPEND _skip_inc_dirs "${_inc_norm}")
        endif ()
      endforeach ()
    endif ()

    get_target_property(_propagated_defs SimpleAmqpClient INTERFACE_COMPILE_DEFINITIONS)
    if (_propagated_defs)
      foreach(_def IN LISTS _propagated_defs)
        if (NOT _def OR _def MATCHES "^\\$<")
          continue()
        endif ()
        string(APPEND SIMPLEAMQPCLIENT_CFLAGS " -D${_def}")
      endforeach ()
    endif ()
    string(STRIP "${SIMPLEAMQPCLIENT_CFLAGS}" SIMPLEAMQPCLIENT_CFLAGS)

    # Propagate library dependencies
    set(libs_private "")
    set(libs_public "")
    set(_extra_static_libs "")
    if (_SAC_STATIC_BUILD)
      set(_populate_libs "libs_public")
      if (WIN32)
        set(_extra_static_libs "ws2_32")
      endif ()
    else ()
      set(_populate_libs "libs_private")
    endif ()

    set(_skip_link_dirs "")
    foreach(_d IN LISTS CMAKE_CXX_IMPLICIT_LINK_DIRECTORIES)
      if (_d)
        get_filename_component(_norm "${_d}" ABSOLUTE)
        list(APPEND _skip_link_dirs "${_norm}")
      endif ()
    endforeach ()
    if (CMAKE_INSTALL_FULL_LIBDIR)
      get_filename_component(_norm "${CMAKE_INSTALL_FULL_LIBDIR}" ABSOLUTE)
      list(APPEND _skip_link_dirs "${_norm}")
    endif ()

    set(_build_type_upper "")
    if (CMAKE_BUILD_TYPE)
      string(TOUPPER "${CMAKE_BUILD_TYPE}" _build_type_upper)
    endif ()

    if (WIN32)
      set(_loc_prefixes IMPORTED_IMPLIB IMPORTED_LOCATION)
    else ()
      set(_loc_prefixes IMPORTED_LOCATION)
    endif ()

    foreach(_lib IN LISTS _sac_boost_private_libs _extra_static_libs)
      if (TARGET "${_lib}")
        get_target_property(_lib_type "${_lib}" TYPE)
        if (_lib_type STREQUAL "INTERFACE_LIBRARY")
          continue()
        endif ()
        set(_lib_candidates "")
        if (_build_type_upper)
          list(APPEND _lib_candidates "${_build_type_upper}")
        endif ()
        list(APPEND _lib_candidates RELEASE RELWITHDEBINFO MINSIZEREL DEBUG)
        get_target_property(_lib_configs "${_lib}" IMPORTED_CONFIGURATIONS)
        if (_lib_configs)
          list(TRANSFORM _lib_configs TOUPPER)
          list(APPEND _lib_candidates ${_lib_configs})
        endif ()
        list(REMOVE_DUPLICATES _lib_candidates)

        set(_lib_loc "")
        foreach(_prop_prefix IN LISTS _loc_prefixes)
          get_target_property(_lib_loc "${_lib}" "${_prop_prefix}")
          if (_lib_loc)
            break()
          endif ()
          foreach(_cfg IN LISTS _lib_candidates)
            get_target_property(_lib_loc "${_lib}" "${_prop_prefix}_${_cfg}")
            if (_lib_loc)
              break()
            endif ()
          endforeach ()
          if (_lib_loc)
            break()
          endif ()
        endforeach ()
        if (NOT _lib_loc)
          message(WARNING "Unable to resolve library location for target '${_lib}'; omitting from libSimpleAmqpClient.pc")
          continue()
        endif ()
        set(_lib "${_lib_loc}")
      endif ()

      get_filename_component(_lib_path "${_lib}" DIRECTORY)
      if (NOT "${_lib_path}" STREQUAL "")
        get_filename_component(_lib_path_norm "${_lib_path}" ABSOLUTE)
        if (NOT _lib_path_norm IN_LIST _skip_link_dirs)
          if (_lib_path MATCHES "[ \t]")
            string(APPEND ${_populate_libs} " -L\"${_lib_path}\"")
          else ()
            string(APPEND ${_populate_libs} " -L${_lib_path}")
          endif ()
          list(APPEND _skip_link_dirs "${_lib_path_norm}")
        endif ()
      endif ()

      get_filename_component(_lib_name "${_lib}" NAME)
      # Strip versioned macOS dylib suffixes without truncating dotted stems like -1.83.dylib
      string(REGEX REPLACE "([A-Za-z_])(\\.[0-9]+)+\\.dylib$" "\\1" _lib_name "${_lib_name}")
      string(REGEX REPLACE "(\\.so(\\.[0-9]+)*|\\.dylib|\\.dll\\.a|\\.dll|\\.a|\\.lib)$" "" _lib_name "${_lib_name}")
      if (NOT WIN32 OR MINGW)
        string(REGEX REPLACE "^lib" "" _lib_name "${_lib_name}")
      endif ()
      string(APPEND ${_populate_libs} " -l${_lib_name}")
    endforeach ()
    string(STRIP "${libs_public}" libs_public)
    string(STRIP "${libs_private}" libs_private)

    configure_file(libSimpleAmqpClient.pc.in "${CMAKE_CURRENT_BINARY_DIR}/libSimpleAmqpClient.pc" @ONLY)
  endblock()

  install(FILES
    "${CMAKE_CURRENT_BINARY_DIR}/libSimpleAmqpClient.pc"
    DESTINATION "${CMAKE_INSTALL_LIBDIR}/pkgconfig"
    COMPONENT SimpleAmqpClient_Development
  )
endif ()
