include(CheckCXXSourceCompiles)

check_cxx_source_compiles("
	#include <version>
	#if defined(_GLIBCXX_RELEASE) && _GLIBCXX_RELEASE < 16
	#error libstdc++ is too old
	#elif defined(_LIBCPP_VERSION) && _LIBCPP_VERSION < 230000
	#error libc++ is too old
	#elif defined(_MSVC_STL_VERSION) && _MSC_VER < 1943
	#error MSVC is too old
	#endif
	int main() {}
" TAIGA_STANDARD_LIBRARY_SUPPORTED)

if (NOT TAIGA_STANDARD_LIBRARY_SUPPORTED)
	unset(TAIGA_STANDARD_LIBRARY_SUPPORTED CACHE)
	message(FATAL_ERROR
		"The C++ compiler or standard library is too old. Taiga needs "
		"libstdc++ 16 (GCC 16), libc++ 23 (Clang 23) "
		"or MSVC 19.43 (Visual Studio 2022 17.13) or newer. "
		"Compiler: ${CMAKE_CXX_COMPILER_ID} ${CMAKE_CXX_COMPILER_VERSION}")
endif()
