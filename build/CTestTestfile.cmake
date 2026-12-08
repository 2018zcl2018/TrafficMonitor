# CMake generated Testfile for 
# Source directory: E:/xd/TrafficMonitor
# Build directory: E:/xd/TrafficMonitor/build
# 
# This file includes the relevant testing commands required for 
# testing this directory and lists subdirectories to be tested as well.
if("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Dd][Ee][Bb][Uu][Gg])$")
  add_test(protocol_tests "E:/xd/TrafficMonitor/build/Debug/protocol_tests.exe")
  set_tests_properties(protocol_tests PROPERTIES  _BACKTRACE_TRIPLES "E:/xd/TrafficMonitor/CMakeLists.txt;52;add_test;E:/xd/TrafficMonitor/CMakeLists.txt;0;")
elseif("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Rr][Ee][Ll][Ee][Aa][Ss][Ee])$")
  add_test(protocol_tests "E:/xd/TrafficMonitor/build/Release/protocol_tests.exe")
  set_tests_properties(protocol_tests PROPERTIES  _BACKTRACE_TRIPLES "E:/xd/TrafficMonitor/CMakeLists.txt;52;add_test;E:/xd/TrafficMonitor/CMakeLists.txt;0;")
elseif("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Mm][Ii][Nn][Ss][Ii][Zz][Ee][Rr][Ee][Ll])$")
  add_test(protocol_tests "E:/xd/TrafficMonitor/build/MinSizeRel/protocol_tests.exe")
  set_tests_properties(protocol_tests PROPERTIES  _BACKTRACE_TRIPLES "E:/xd/TrafficMonitor/CMakeLists.txt;52;add_test;E:/xd/TrafficMonitor/CMakeLists.txt;0;")
elseif("${CTEST_CONFIGURATION_TYPE}" MATCHES "^([Rr][Ee][Ll][Ww][Ii][Tt][Hh][Dd][Ee][Bb][Ii][Nn][Ff][Oo])$")
  add_test(protocol_tests "E:/xd/TrafficMonitor/build/RelWithDebInfo/protocol_tests.exe")
  set_tests_properties(protocol_tests PROPERTIES  _BACKTRACE_TRIPLES "E:/xd/TrafficMonitor/CMakeLists.txt;52;add_test;E:/xd/TrafficMonitor/CMakeLists.txt;0;")
else()
  add_test(protocol_tests NOT_AVAILABLE)
endif()
