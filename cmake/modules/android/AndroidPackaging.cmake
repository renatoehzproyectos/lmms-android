# Android packaging hook (UNTESTED: written without access to an NDK/Qt toolchain).
# Collects every plugin shared library built under plugins/ and asks Qt's
# androiddeployqt to bundle it into the APK's lib/arm64-v8a directory.

set(QT_ANDROID_ABIS "arm64-v8a" CACHE STRING "Android ABIs to build")
# Stage the Gradle/manifest overlay plus the bundled LMMS data (presets, samples, themes, ...)
# as APK assets. The app extracts them on first launch (see android::initializeStorage()).
set(QT_ANDROID_PACKAGE_SOURCE_DIR_DEFAULT "${CMAKE_BINARY_DIR}/android-package")
file(REMOVE_RECURSE "${QT_ANDROID_PACKAGE_SOURCE_DIR_DEFAULT}")
file(COPY "${CMAKE_SOURCE_DIR}/android/package/" DESTINATION "${QT_ANDROID_PACKAGE_SOURCE_DIR_DEFAULT}")
file(COPY "${CMAKE_SOURCE_DIR}/data/"
	DESTINATION "${QT_ANDROID_PACKAGE_SOURCE_DIR_DEFAULT}/assets/lmms-data"
	PATTERN "CMakeLists.txt" EXCLUDE
	PATTERN "locale" EXCLUDE)
# Not a dotfile: aapt ignores assets whose name starts with '.'
string(TIMESTAMP _lmms_data_stamp "%Y%m%d%H%M%S" UTC)
file(WRITE "${QT_ANDROID_PACKAGE_SOURCE_DIR_DEFAULT}/assets/lmms-data/data-stamp.txt" "${VERSION}-${_lmms_data_stamp}")

function(_lmms_collect_targets dir out_var)
	get_property(_t DIRECTORY "${dir}" PROPERTY BUILDSYSTEM_TARGETS)
	get_property(_subs DIRECTORY "${dir}" PROPERTY SUBDIRECTORIES)
	foreach(_s IN LISTS _subs)
		_lmms_collect_targets("${_s}" _sub_targets)
		list(APPEND _t ${_sub_targets})
	endforeach()
	set(${out_var} "${_t}" PARENT_SCOPE)
endfunction()

_lmms_collect_targets("${CMAKE_SOURCE_DIR}/plugins" _plugin_targets)

set(_extra_libs "")
foreach(_t IN LISTS _plugin_targets)
	get_target_property(_type ${_t} TYPE)
	if(_type STREQUAL "MODULE_LIBRARY" OR _type STREQUAL "SHARED_LIBRARY")
		list(APPEND _extra_libs "$<TARGET_FILE:${_t}>")
	endif()
endforeach()

set_target_properties(lmms PROPERTIES
	QT_ANDROID_PACKAGE_SOURCE_DIR "${QT_ANDROID_PACKAGE_SOURCE_DIR_DEFAULT}"
	QT_ANDROID_MIN_SDK_VERSION 28
	QT_ANDROID_TARGET_SDK_VERSION 35
	QT_ANDROID_EXTRA_LIBS "${_extra_libs}"
)
message(STATUS "Android: bundling ${_plugin_targets} plugin targets as extra libs")
