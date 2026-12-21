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
- Windows 10 (MSVC 2019, Win64)
- Windows 7 (MSVC 10, Win64, Win32). Likely to work in others, but has not been tested
- Linux (RHEL 6.0, GCC-4.4.5, 32 and 64 bit). Likely to work on other configurations, but has not been tested
- Mac OS X (10.7, 10.6, gcc-4.2, 32 and 64-bit). Likely to work on older version, but has not been tested

### Pre-requisites
+  [boost-1.47.0](http://www.boost.org/) or newer (uses chrono, system internally in addition to other header based libraries such as sharedptr and noncopyable)
+  [rabbitmq-c](http://github.com/alanxz/rabbitmq-c) you'll need version 0.8.0 or better.
+  [cmake 3.25+](https://cmake.org/) what is needed for the build system
+  [Doxygen](http://www.stack.nl/~dimitri/doxygen/) OPTIONAL only necessary to generate API documentation
+  [GoogleTest](https://github.com/google/googletest) OPTIONAL — required for tests (`BUILD_TESTING=ON`, enabled by default in top-level builds; pass `-DBUILD_TESTING=OFF` to build without GoogleTest)

### Build procedure
This is a typical cmake project, it should work like most typical cmake projects:

In a sibling directory to where you extracted the source code:

    mkdir simpleamqpclient-build
    cd simpleamqpclient-build
    cmake -DCMAKE_BUILD_TYPE=Release ..

Then use your the appropriate build utility to build the library (make, msbuild)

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

Boost libraries are needed, so you can install them using nuget:
```
nuget install boost_chrono-vc142 -Version 1.77.0
nuget install boost_system-vc142 -Version 1.77.0
nuget install boost -Version 1.77.0
```
To build and install successfully, [rabbitmq-c](https://github.com/alanxz/rabbitmq-c) should be built **as shared library**.

Let *boost_chrono* and *boost_system* be in same directory ```C:\boost```, [rabbitmq-c](https://github.com/alanxz/rabbitmq-c) be on ```C:\rabbitmq-c```,
SSL be OFF, and VS2019 is used, than CMake CLI is:
```
cmake -G "Visual Studio 16" -A x64 -DBoost_INCLUDE_DIR="C:/boost.XX.XX.X.X/lib/native/include" -DBOOST_ROOT="C:/boost.X.XX.X.X" -DBOOST_LIBRARYDIR="C:/boost" -DRabbitmqc_INCLUDE_DIR="C:/rabbitmq-c/include" -DRabbitmqc_LIBRARY="C:/rabbitmq-c/lib/rabbitmq.4.lib" -DBoost_USE_STATIC_LIBS=ON -DBUILD_SHARED_LIBS=OFF -DSIMPLEAMQPCLIENT_ENABLE_SSL=OFF -DBUILD_TESTING=OFF ..
```

Using the library
-----------------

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

