# Additional clean files
cmake_minimum_required(VERSION 3.16)

if("${CONFIG}" STREQUAL "" OR "${CONFIG}" STREQUAL "Release")
  file(REMOVE_RECURSE
  "CMakeFiles\\PID_tools_autogen.dir\\AutogenUsed.txt"
  "CMakeFiles\\PID_tools_autogen.dir\\ParseCache.txt"
  "PID_tools_autogen"
  )
endif()
