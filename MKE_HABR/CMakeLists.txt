# CMakeList.txt : CMake project for MKE_HABR, include source and define
# project specific logic here.
#

find_package(Eigen3 CONFIG REQUIRED)

# Add source to this project's executable.
add_executable (MKE_HABR "MKE_HABR.cpp" "MKE_HABR.h")
target_link_libraries(MKE_HABR PRIVATE Eigen3::Eigen)

if (CMAKE_VERSION VERSION_GREATER 3.12)
  set_property(TARGET MKE_HABR PROPERTY CXX_STANDARD 20)
endif()

# TODO: Add tests and install targets if needed.
