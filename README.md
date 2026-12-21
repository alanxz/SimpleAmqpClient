SimpleAmqpClient
==================

[SimpleAmqpClient](https://github.com/alanxz/SimpleAmqpClient) is an easy-to-use C++
wrapper around the [rabbitmq-c](https://github.com/alanxz/rabbitmq-c) C library.
It derives inspiration from the [puka](https://github.com/majek/puka) AMQP library 
in that it abstracts away the underlying AMQP wire concept of channels and uses them
as an error/consumer scope. This should make writing simple single-threaded AMQP-enabled apps easy.

Installing
----------------

Known to work in the following environments:
- Linux (GCC and Clang, C++11 or newer)
- macOS (AppleClang, C++11 or newer)
- Windows (MSVC / Visual Studio, x64, C++11 or newer)

### Pre-requisites
+  [boost-1.56.0](https://www.boost.org/) or newer (uses `chrono`, plus `system` on Boost < 1.69, and header-only libraries such as `shared_ptr`, `optional`, `variant`, and `noncopyable`)
+  [rabbitmq-c](https://github.com/alanxz/rabbitmq-c) you'll need version 0.8.0 or better.
+  [cmake 3.25+](https://cmake.org/) is needed for the build system
+  [Doxygen](https://www.doxygen.nl/) OPTIONAL only necessary to generate API documentation
+  [GoogleTest](https://github.com/google/googletest) OPTIONAL — required for tests (`BUILD_TESTING=ON`, enabled by default in top-level builds; pass `-DBUILD_TESTING=OFF` to build without GoogleTest)

### Build procedure
This is a typical cmake project, it should work like most typical cmake projects:

In a sibling directory to where you extracted the source code:

    mkdir simpleamqpclient-build
    cd simpleamqpclient-build
    cmake -DCMAKE_BUILD_TYPE=Release ..

Then use the appropriate build utility to build the library (make, ninja, msbuild)

Interesting targets
+  test - will build and run the tests
+  install - will install the library and headers to whatever `CMAKE_INSTALL_PREFIX` is defined to
+  docs - will generate API documentation (requires `-DSIMPLEAMQPCLIENT_BUILD_DOCS=ON` and Doxygen/Graphviz; not part of `ALL`, build explicitly with e.g. `cmake --build . --target docs` or `make docs`)

Notes:
+ For single-config generators (Make, Ninja), pass `-DCMAKE_BUILD_TYPE=Release` (or `Debug`, `RelWithDebInfo`, etc.), as `CMakeLists.txt` intentionally does not force a default build type.
+ `BUILD_SHARED_LIBS` uses CMake's default (`OFF`, static library); pass `-DBUILD_SHARED_LIBS=ON` to build a shared library.
+ `BUILD_TESTING` / `SIMPLEAMQPCLIENT_BUILD_TESTING` control the GoogleTest-based test suite (enabled by default in top-level builds, `OFF` when added as a subproject). Pass `-DBUILD_TESTING=OFF` to disable tests.
+ `SIMPLEAMQPCLIENT_ENABLE_SSL` enables SSL support (defaults to auto-detected `rabbitmq-c` SSL support).
+ `SIMPLEAMQPCLIENT_BUILD_DOCS` enables the `docs` Doxygen target (defaults to `OFF`).
+ `SIMPLEAMQPCLIENT_INSTALL` generates install rules (defaults to `ON` in top-level builds, `OFF` when added as a subproject).

### Using CMake Presets

Preset configurations are provided in `CMakePresets.json` (customize locally via `CMakeUserPresets.json`, which is git-ignored):

```sh
cmake --list-presets
cmake --preset dev-release
cmake --build --preset dev-release
ctest --preset dev-release
```

Or run configure, build, and test in one step with a workflow preset:

```sh
cmake --workflow --preset dev-release
```

On Linux/macOS, use `dev-debug`, `dev-release`, `dev-static`, or `dev-asan`; on Windows, use `dev-windows-debug`, `dev-windows-release`, or `dev-windows-static`.

### Build procedure for Windows

The recommended way to build on Windows is with [vcpkg](https://github.com/microsoft/vcpkg) and the presets in `CMakePresets.json`. SimpleAmqpClient is also available as a `simpleamqpclient` port in vcpkg.

To build from source with vcpkg (from a Visual Studio Developer PowerShell/Command Prompt with `VCPKG_ROOT` set):

```powershell
# Use x64-windows for shared builds, or x64-windows-static-md for static builds
vcpkg install --triplet=x64-windows `
  boost-algorithm boost-array boost-bind boost-chrono boost-cmake boost-config `
  boost-foreach boost-integer boost-lexical-cast boost-optional boost-smart-ptr `
  boost-type-traits boost-utility boost-variant librabbitmq gtest

# Shared build (use dev-windows-static + x64-windows-static-md for static)
cmake --preset dev-windows-release `
  -DCMAKE_TOOLCHAIN_FILE="$env:VCPKG_ROOT/scripts/buildsystems/vcpkg.cmake" `
  -DVCPKG_TARGET_TRIPLET=x64-windows
cmake --build --preset dev-windows-release
```

If you are not using vcpkg, install Boost, `rabbitmq-c`, and (optionally) GoogleTest and point CMake at their install prefixes with `-DCMAKE_PREFIX_PATH=...`.

Using the library
-----------------

### Consuming SimpleAmqpClient

With CMake `find_package` (after installing SimpleAmqpClient):

```cmake
find_package(SimpleAmqpClient 2.6 CONFIG REQUIRED)
target_link_libraries(my_app PRIVATE SimpleAmqpClient::SimpleAmqpClient)
```

With CMake `FetchContent` or `add_subdirectory` (tests and install rules default to `OFF` when used as a subproject):

```cmake
add_subdirectory(SimpleAmqpClient)
target_link_libraries(my_app PRIVATE SimpleAmqpClient::SimpleAmqpClient)
```

With `pkg-config`:

```sh
pkg-config --cflags --libs libSimpleAmqpClient
# For static builds:
pkg-config --cflags --libs --static libSimpleAmqpClient
```

### API overview

    #include <SimpleAmqpClient/SimpleAmqpClient.h>

Will include all the headers necessary to use the library.
The corresponding library is SimpleAmqpClient

The main interface to the library is the AmqpClient::Channel class.  It represents
a connection to an AMQP broker, the connection is established on construction of an
instance of this class.

    AmqpClient::Channel::ptr_t connection = AmqpClient::Channel::Create("localhost");

All classes have a typedef ptr_t which is equivalent to boost::shared_ptr<> of the 
containing class.  All classes also have a Create() method does the job creating a new
ptr_t using boost::make_shared<>(). It is recommended that you use these methods
to construct objects in the library.

Commands dealing with declaring/binding/unbinding/deleting exchanges and queues are
all done with the above AmqpClient::Channel object. If one of these commands
fails to complete a AmqpClient::ChannelException will be thrown, which can be caught
and the AmqpClient::Channel object is still useable.  If a more severe error occurs
a AmqpClient::ConnectionException or AmqpClient::AmqpResponseLibraryException maybe
thrown, in which case the Channel object is no longer in a usable state and further
use will only generate more exceptions.

Consuming messages is done by setting up a consumer using the BasicConsume method.
This method returns a consumer tag that should be used with the BasicConsumeMessage
BasicQos, BasicRecover, and BasicCancel.

    std::string consumer_tag = channel->BasicConsume("my_queue", "");
    Envelope::ptr_t envelope = channel->BasicConsumeMessage(consumer_tag);
    // Alternatively:
    Envelope::ptr_t envelope;
    channel->BasicConsumeMessage(consumer_tag, envelope, 10); // 10 ms timeout
    // To ack:
    channel->BasicAck(envelope);
    // To cancel:
    channel->BasicCancel(consumer_tag);

