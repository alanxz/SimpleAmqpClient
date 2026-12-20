# Find the rabbitmq-c library (fallback when rabbitmq-c-config.cmake is unavailable)

find_package(PkgConfig QUIET)
if (PkgConfig_FOUND)
  pkg_check_modules(PC_Rabbitmqc QUIET librabbitmq)
endif ()

find_path(Rabbitmqc_INCLUDE_DIR
  NAMES amqp.h
  HINTS ${Rabbitmqc_DIR} ${PC_Rabbitmqc_INCLUDE_DIRS}
  PATH_SUFFIXES include
)

find_library(Rabbitmqc_LIBRARY
  NAMES rabbitmq
  HINTS ${Rabbitmqc_DIR} ${PC_Rabbitmqc_LIBRARY_DIRS}
  PATH_SUFFIXES lib lib64
)

set(Rabbitmqc_VERSION "${PC_Rabbitmqc_VERSION}")

include(FindPackageHandleStandardArgs)
find_package_handle_standard_args(Rabbitmqc
  REQUIRED_VARS Rabbitmqc_LIBRARY Rabbitmqc_INCLUDE_DIR
  VERSION_VAR Rabbitmqc_VERSION
)

if (Rabbitmqc_FOUND)
  set(Rabbitmqc_INCLUDE_DIRS "${Rabbitmqc_INCLUDE_DIR}")
  set(Rabbitmqc_LIBRARIES "${Rabbitmqc_LIBRARY}")

  if (EXISTS "${Rabbitmqc_INCLUDE_DIR}/amqp_ssl_socket.h"
      OR EXISTS "${Rabbitmqc_INCLUDE_DIR}/rabbitmq-c/ssl_socket.h")
    set(Rabbitmqc_SSL_ENABLED ON)
  else ()
    set(Rabbitmqc_SSL_ENABLED OFF)
  endif ()

  if (NOT TARGET rabbitmq::rabbitmq)
    add_library(rabbitmq::rabbitmq UNKNOWN IMPORTED)
    set_target_properties(rabbitmq::rabbitmq PROPERTIES
      IMPORTED_LOCATION "${Rabbitmqc_LIBRARY}"
      INTERFACE_INCLUDE_DIRECTORIES "${Rabbitmqc_INCLUDE_DIR}"
    )
  endif ()
endif ()

mark_as_advanced(Rabbitmqc_INCLUDE_DIR Rabbitmqc_LIBRARY)
