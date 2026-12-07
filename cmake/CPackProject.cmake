# Read by CPack for each package it makes (CPACK_PROJECT_CONFIG_FILE in cmake/Packaging.cmake): the
# .deb and .rpm get the "system" layout under /usr, the .tar.gz the single folder of the "archive" one.
if(CPACK_GENERATOR MATCHES "^(DEB|RPM)$")
  set(CPACK_COMPONENTS_ALL system)
  set(CPACK_PACKAGING_INSTALL_PREFIX /usr)
elseif(CPACK_GENERATOR STREQUAL "TGZ")
  set(CPACK_COMPONENTS_ALL archive)
  set(CPACK_COMPONENT_INCLUDE_TOPLEVEL_DIRECTORY ON) # unpacks into spanly-linux-x86_64/
endif()
