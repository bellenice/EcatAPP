#----------------------------------------------------------------
# Generated CMake target import file.
#----------------------------------------------------------------

# Commands may need to know the format version.
set(CMAKE_IMPORT_FILE_VERSION 1)

# Import target "ads::qtadvanceddocking-qt5" for configuration ""
set_property(TARGET ads::qtadvanceddocking-qt5 APPEND PROPERTY IMPORTED_CONFIGURATIONS NOCONFIG)
set_target_properties(ads::qtadvanceddocking-qt5 PROPERTIES
  IMPORTED_LINK_INTERFACE_LANGUAGES_NOCONFIG "CXX"
  IMPORTED_LOCATION_NOCONFIG "${_IMPORT_PREFIX}/lib/libqtadvanceddocking-qt5_static.a"
  )

list(APPEND _IMPORT_CHECK_TARGETS ads::qtadvanceddocking-qt5 )
list(APPEND _IMPORT_CHECK_FILES_FOR_ads::qtadvanceddocking-qt5 "${_IMPORT_PREFIX}/lib/libqtadvanceddocking-qt5_static.a" )

# Commands beyond this point should not need to know the version.
set(CMAKE_IMPORT_FILE_VERSION)
