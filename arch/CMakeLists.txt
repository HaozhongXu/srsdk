# Install headers
install(DIRECTORY
    ${CMAKE_CURRENT_LIST_DIR}/
    DESTINATION include/arch
    FILES_MATCHING PATTERN "*.h"
)
