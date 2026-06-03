if(CONFIG_MODULE_SYS_MNG_ENABLED)
    target_sources(utilities PRIVATE
        ${CMAKE_CURRENT_LIST_DIR}/sm_power_op.c
        ${CMAKE_CURRENT_LIST_DIR}/sm_power_flow.c
        ${CMAKE_CURRENT_LIST_DIR}/sm_power_uart.c
        ${CMAKE_CURRENT_LIST_DIR}/sm_power_gpio.c
        ${CMAKE_CURRENT_LIST_DIR}/sm_power_timer.c
    )
endif()

target_include_directories(sdk_includes INTERFACE
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/include>
    $<BUILD_INTERFACE:${CMAKE_CURRENT_LIST_DIR}/include>
)